# Bluetooth setup page

The [Android app](../android/README.md) also supports direct display controls over BLE.

`index.html` is a single static page (no build, no dependencies) that configures the notifier over Bluetooth LE
with Web Bluetooth: Wi-Fi, time zone, hostname, and it shows the IP address once the board is online.

## Hosting
Any static HTTPS host works (GitHub Pages, your own server): Web Bluetooth refuses non-HTTPS pages, `localhost` excepted.
For a quick test: `python3 -m http.server -d setup 8000` and open `http://localhost:8000` in Chrome on the same machine.

## Browsers
Chrome and Edge on Android, Windows, macOS, Linux and ChromeOS. **Not iOS Safari or Chrome** (no Web Bluetooth there):
on an iPhone use the Bluefy browser. Firefox has no Web Bluetooth.

## Pairing and safety
The firmware advertises while no phone is connected. Every characteristic needs an authenticated, encrypted link
(LE Secure Connections, passkey): on the first connection the board draws a fresh 6-digit code over whatever page
is showing and the phone asks for it. The bond is kept in NVS (3 phones), later connections need no code. After 5
failed pairings the board stops advertising for 5 minutes. The code is never written to the log.

## GATT layout
Service `6e2b0001-3b7c-4f1e-9a52-5d0a6c1e7b30`; all characteristics are authenticated.

| UUID suffix | Properties | Content |
|---|---|---|
| `6e2b0002-…` status | read, notify | JSON `{"v","wifi":"none\|connecting\|connected","ssid","ip","host","tz","result","time","rssi","control":true}`. A notification only means "changed": read it again (it can be longer than the MTU). `result` is the outcome of the last write: `ready`, `ok`, `restarting`, or the reason (`bad ssid`, `bad password`, `bad timezone`, `bad hostname`, `bad json`, `nothing to set`, `wifi failed`). |
| `6e2b0003-…` config | write | JSON, every key optional: `{"ssid","pass","tz","hostname","reboot"}`. `pass` needs `ssid`; empty `pass` = open network; `tz` is a POSIX TZ string; a bad value fails the write with ATT error 0x13 and the reason shows in `result`. When status includes `"control":true`, standalone writes `{"action":"next"}` and `{"action":"ack"}` advance the display or snooze the alert for 15 minutes over the same paired connection, including when offline. Up to 512 bytes (long writes work). Wi-Fi and `tz` apply at once, `hostname` after a restart. |
| `6e2b0004-…` scan | read, write, notify | Write one byte to start a Wi-Fi scan (about 2 s); a notification follows, then read `[{"ssid","rssi","sec"}]`, strongest first, at most 480 bytes. |

Code: `firmware/components/ble/` (`core/provision.*` is host-tested, `idf/ble.cpp` is the NimBLE glue). The passkey overlay is
`screen/core/pair_view.*`.

## Visits

When status advertises `"visit":1`, characteristic 0004 also accepts authenticated UTF-8 commands of 2–40 bytes. Write once, then read the whole JSON response (it can span multiple ATT packets). The snapshot remains stable until a new write or disconnect. A single-byte write switches back to scanning. The app can also POST the same command to `/api/visit` on a trusted LAN. As with `/api/pet`, this LAN route is open.

- `V1:get` reads without adding a visit. `V1:name:NAME` sets 0–11 ASCII letters, digits, spaces or hyphens.
- `V1:feed:acorn`, `V1:gift:flower`, `V1:pet`, `V1:coffee`, `V1:party`, `V1:play`, `V1:water`, `V1:goodnight` use the existing friendship rules.
- `V1:buy:tophat` checks today's shop and coin balance. Never auto-retry a mutation after a lost response. Read again instead.

The done, gifts, owned and wear bit sets use the firmware action, gift and persisted shop item order. Offers are [item index, price, seasonal flag]. A valid local clock is needed to earn points or buy items.
