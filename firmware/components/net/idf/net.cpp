#include "net/idf/net.hpp"

#include <algorithm>
#include <cstdio>
#include <cstring>

#include "esp_event.h"
#include "esp_log.h"
#include "esp_mac.h"
#include "esp_netif.h"
#include "esp_random.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/timers.h"
#include "mdns.h"
#include "sdkconfig.h"
#include "settings/idf/settings.hpp"

namespace net {
namespace {

const char* const kTag = "net";
bool g_connected = false;
std::string g_ip;
esp_netif_t* g_netif = nullptr;
TimerHandle_t g_retry = nullptr;
std::uint32_t g_backoff_ms = 1000;

void retry_cb(TimerHandle_t) { esp_wifi_connect(); }

// Name prefix for the default hostname: the mascot Kconfig choice (see mascot.hpp).
const char* mascot_prefix() noexcept {
#if defined(CONFIG_DESK_MASCOT_BUNNY)
    return "bunny";
#elif defined(CONFIG_DESK_MASCOT_STAG)
    return "stag";
#elif defined(CONFIG_DESK_MASCOT_CAT)
    return "cat";
#elif defined(CONFIG_DESK_MASCOT_PENGUIN)
    return "penguin";
#else
    return "squirrel";
#endif
}

wifi_config_t sta_config(const std::string& ssid, const std::string& pass) {
    wifi_config_t wc{};
    std::memcpy(wc.sta.ssid, ssid.data(), std::min(ssid.size(), sizeof wc.sta.ssid));
    std::strncpy(reinterpret_cast<char*>(wc.sta.password), pass.c_str(), sizeof wc.sta.password - 1);
    wc.sta.threshold.authmode = pass.empty() ? WIFI_AUTH_OPEN : WIFI_AUTH_WPA2_PSK;
    return wc;
}

void on_event(void*, esp_event_base_t base, std::int32_t id, void* data) {
    if (base == WIFI_EVENT && id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    } else if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
        g_connected = false;
        g_ip.clear();
        xTimerChangePeriod(g_retry, pdMS_TO_TICKS(g_backoff_ms), 0);
        g_backoff_ms = std::min<std::uint32_t>(g_backoff_ms * 2, 30000);
    } else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        auto* e = static_cast<ip_event_got_ip_t*>(data);
        char b[16];
        esp_ip4addr_ntoa(&e->ip_info.ip, b, sizeof b);
        g_ip = b;
        g_connected = true;
        g_backoff_ms = 1000;
        ESP_LOGI(kTag, "connected, ip=%s", b);
    }
}

}  // namespace

std::string hostname() noexcept {
    if (auto h = settings::get("hostname")) return *h;
    if (CONFIG_DESK_HOSTNAME[0]) return CONFIG_DESK_HOSTNAME;
    // Empty Kconfig: one name per board, the mascot plus the last 3 bytes of the Wi-Fi MAC
    std::uint8_t mac[6] = {};
    esp_read_mac(mac, ESP_MAC_WIFI_STA);
    char name[32];
    std::snprintf(name, sizeof name, "%s-%02x%02x%02x", mascot_prefix(), mac[3], mac[4], mac[5]);
    return name;
}

bool open_access() noexcept {
    if (auto o = settings::get("open")) return *o == "1";
    return CONFIG_DESK_OPEN_ACCESS;
}

std::string token() noexcept {
    if (auto t = settings::get("token"); t && !t->empty()) return *t;
    char b[33];
    for (int i = 0; i < 4; ++i) std::snprintf(b + i * 8, 9, "%08lx", static_cast<unsigned long>(esp_random()));
    settings::set("token", b);
    ESP_LOGW(kTag, "generated API token: %s", b);
    return b;
}

std::expected<void, engine::Err> init() noexcept {
    if (esp_netif_init() != ESP_OK || esp_event_loop_create_default() != ESP_OK) return std::unexpected(engine::Err::Io);
    g_netif = esp_netif_create_default_wifi_sta();
    esp_netif_set_hostname(g_netif, hostname().c_str());
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    if (esp_wifi_init(&cfg) != ESP_OK) return std::unexpected(engine::Err::Io);
    g_retry = xTimerCreate("wifi_retry", pdMS_TO_TICKS(1000), pdFALSE, nullptr, retry_cb);
    esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, on_event, nullptr);
    esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, on_event, nullptr);
    esp_wifi_set_storage(WIFI_STORAGE_RAM);
    esp_wifi_set_mode(WIFI_MODE_STA);
    esp_wifi_set_ps(WIFI_PS_MIN_MODEM);  // the radio sleeps between beacons: less heat next to the sensors

    std::string ssid = settings::get("ssid").value_or(CONFIG_DESK_WIFI_SSID);
    std::string pass = settings::get("pass").value_or(CONFIG_DESK_WIFI_PASSWORD);
    if (ssid.empty()) {
        ESP_LOGW(kTag, "no Wi-Fi credentials: use the console command `wifi <ssid> <password>`");
        esp_wifi_start();  // started without config: STA_START triggers connect which fails quietly
        return {};
    }
    wifi_config_t wc = sta_config(ssid, pass);
    esp_wifi_set_config(WIFI_IF_STA, &wc);
    esp_wifi_start();
    return {};
}

std::expected<void, engine::Err> start_mdns() noexcept {
    if (mdns_init() != ESP_OK) return std::unexpected(engine::Err::Io);
    const std::string h = hostname();
    mdns_hostname_set(h.c_str());
    mdns_instance_name_set("desk");
    mdns_service_add(nullptr, "_desk", "_tcp", 80, nullptr, 0);
    mdns_service_add(nullptr, "_http", "_tcp", 80, nullptr, 0);
    ESP_LOGI(kTag, "mDNS: %s.local", h.c_str());
    return {};
}

bool apply_wifi(std::string_view ssid, std::string_view pass) noexcept {
    const std::string s(ssid), p(pass);
    wifi_config_t wc = sta_config(s, p);
    // A pending join to the previous network makes set_config fail with ESP_ERR_WIFI_STATE.
    xTimerStop(g_retry, 0);
    esp_wifi_disconnect();
    if (esp_wifi_set_config(WIFI_IF_STA, &wc) != ESP_OK) {
        xTimerChangePeriod(g_retry, pdMS_TO_TICKS(1000), 0);
        return false;
    }
    settings::set("ssid", s);
    settings::set("pass", p);
    g_backoff_ms = 1000;
    xTimerChangePeriod(g_retry, pdMS_TO_TICKS(200), 0);
    return true;
}

std::string wifi_ssid() noexcept { return settings::get("ssid").value_or(CONFIG_DESK_WIFI_SSID); }

bool connected() noexcept { return g_connected; }
bool has_credentials() noexcept { return !settings::get("ssid").value_or(CONFIG_DESK_WIFI_SSID).empty(); }
std::int8_t rssi() noexcept {
    wifi_ap_record_t ap{};
    return esp_wifi_sta_get_ap_info(&ap) == ESP_OK ? ap.rssi : 0;
}
std::string ip() noexcept { return g_ip; }

}  // namespace net
