# desk_notifier: agent notes

Desk notifier on an ESP32-S3 (ESP32-S3-WROOM-1-N8R2, notifier-v1 board): one GC9A01 round display, a BME688 (I2C), SNTP clock, web API. Split from esp_eyes (history kept). GitHub: https://github.com/tobiwan88/desk_notifier (remote `origin`).

## Tooling
- ESP-IDF v6.1 in `~/esp/esp-idf`. Activate with `source scripts/idf-env.sh` (never `export.sh`). Python via `uv run`. `ls` is aliased here: use `command ls`.
- `scripts/check.sh [--quick]`: core-include check, host doctest (ASan/UBSan, -Werror), pytest, `idf.py build`. If the host cmake fails to link ("tapi error"), configure `build/host` with `-DCMAKE_OSX_SYSROOT=<CommandLineTools MacOSX26.5.sdk>`.
- Firmware: `cd firmware && idf.py build`; flash `idf.py -p PORT flash monitor`.
- One image per mascot (squirrel bunny stag cat penguin): `scripts/build-variants.sh [variant ...]`; USB `scripts/flash-variant.sh <variant> PORT` (keeps NVS); OTA `curl --data-binary @<bin> http://<host>/api/ota`. Boards announce `_desk._tcp` (host `<mascot>-<mac suffix>.local`; `tools/iaq_log.py --discover` lists them). The mascot is compile-time (`DESK_MASCOT_*`): never OTA the local `firmware/build` to a board without checking the ignored `sdkconfig`'s mascot.
- Preview pages on the host: build host tests, then `uv run python tools/preview_pages.py [out_dir] [mascots|visit|matrix]` (GIFs + sheet.png in build/preview; scenes in `firmware/test/host/preview.cpp`). Props: `tools/prop_sheet.py`. VOC offline: `tools/iaq_{log,fit}.py`, `build/host/iaq_replay`.

## Layout
`firmware/components/<name>/{core,idf}`; `core/` is pure C++ (no `esp_*`/`freertos/` includes) and host-tested.
- `sensor` (airq score, BME688 driver, vendored Bosch API in `third_party/`, VOC index via Sensirion Gas Index in `third_party/`, keep its LICENSE; bump `VocConfig::version` when `k_ah`/`ticks_per_ln` change, it drops NVS `vocidx`; research in `docs/research/iaq-without-bsec.md`), `screen` (font, AA rasterizer `draw.hpp`, pages, render task), `weather`, `clock`, `display`, `gfx`, `net`, `web`, `settings`, `storage` + `clip` (pictures, not yet shown), `engine` (errors/types), `ble` (NimBLE setup service behind a passkey; wire format in `setup/README.md`; needs `CONFIG_BT_*` from `sdkconfig.defaults`, an existing ignored `sdkconfig` must be switched by hand: `CONFIG_BT_ENABLED=y` plus the `BT_NIMBLE` lines).
- `android/` companion app (`build.sh`). `setup/` phone setup page.
- Kconfig prefix `DESK_*`. NVS namespace is still `eyes` (keeps Wi-Fi credentials from the old firmware). Kconfig bools set to `n` are undefined macros: use `#ifdef`, there is no `IS_ENABLED`.

## Hardware (hardware/, see hardware/PLAN.md)
- notifier-v1 PCB is generated, not hand-drawn: edit `hardware/gen/notifier_v1.py` (PARTS/NETS) and `layout_v1.py` (placement), then `hardware/tools/pipeline_v1.sh [--bom]`. Gate: `scripts/hw-check.sh` (in `check.sh`). Order: `hardware/notifier-v1/ORDER.md`.
- Skills `hw-base` (read first), `kicad-schematic`, `kicad-layout`, `hw-parts`; board facts in `hardware/notifier-v1/`; numbers come from `hardware/calc/`.
- `source scripts/kicad-env.sh` for kicad-cli and `$KICAD_PYTHON`. Router in `hardware/.tools/` (gitignored). KiCad's IPC API runs in KiCad.app, not the standalone PCB Editor.
- Firmware target is S3 only (`DESK_BOARD_NOTIFIER_V1`). Flash map (8 MB): nvs 24K, 2 x 3 MB OTA (image about 1.9 MB), `storage` LittleFS 1.8 MB (clip API only), coredump 64K; changing the table needs one USB flash (NVS survives, `storage` is reformatted).
- Housing: `hardware/mechanics/` (display dimensions are assumptions until checked with `display_dummy.stl`).

## Board
Device identifiers (MAC, host name, LAN IP, serial port) live in `CLAUDE.local.md` (gitignored). The native USB-Serial/JTAG port is console and flash port (`/dev/cu.usbmodem*`); from a script open it with DTR/RTS off or the board resets. Check state over HTTP (`/api/status`). BME688 at 0x77. Display is mirrored-X by default (`DESK_LCD_MIRROR_X`; unconfirmed).

## Features
Details in `docs/features.md` (pages, outfits, fun, bond/shop, mascots, visits), `docs/mascots.md`, `docs/pages.md`. Rules worth knowing:
- Squirrel board: clock / air / day pages rotate with a fade (default 10 FPS); poor air pins the air page until ack; button = ack during an alert, else next page. Other mascots show Clock + Day only, plus a visit screen while a reaction runs.
- Visits (phone/web/Android/BLE `V1:`): the reaction plays in the animal's own scene (`visit_view.cpp`, `visit_<animal>.cpp`), an alarm holds it (`"later":1`), no squirrel fur colours (tested). The squirrel keeps `friend_view.cpp`.
- `MascotLook` pose fields all zero = idle look: keep idle output byte-identical.
- API: `/api/{status,sensor,pet,shop,visit,weather,page,ack,ota}`, clips CRUD; `/pet` and `/api/pet` need `DESK_ADDON_PET_PAGE`, `/api/visit` and `/api/shop` need `DESK_ADDON_SHOP`. Console: `page`, `weather`, `bench`, `lcd init <hz>`.

## Rendering cost
Per-pixel work stays integer (see `draw::fill`), floats only per span/row; `/`, `sqrtf`, `floorf`, `ceilf` are library calls on the S3 (use `floor_i`/`ceil_i`). Two PSRAM frame buffers, SPI DMA sends one while the screen task (core 1) draws the other, so frame time = render time (`blit_ms_avg` is only queueing). SPI 80 MHz (S3 IOMUX pins only). Budget 100 ms/frame; console `bench` logs clock ~25, air ~47, day ~59 ms. After a render change compare `page_preview` output byte for byte with the old build.

## Next
Clock-page squirrel with the activity prop, real sunrise/sunset for the window light, pushed pictures until ack, BSEC2, add-ons on idle mascot pages, a seat offset so visit animals stand on the hill.

## Private data (this repo is public)
Never commit: Wi-Fi names/passwords, tokens, MAC addresses, host names, LAN IPs, serial ports, home paths, real birthdays/anniversaries/names, photos of people or the home, order/account data, Fusion/KiCad files with user metadata. Kconfig defaults for personal values stay 0 / "" (real values go in the ignored `firmware/sdkconfig`); device notes go in `CLAUDE.local.md`.
- Before every pushed commit and before a push: `scripts/privacy-check.sh` (extra patterns in gitignored `.privacy-patterns`). Fix findings, do not suppress them.
- Check new binary/CAD exports (`.f3d`, `.3mf`, gerbers, images) for embedded names and paths.
- History rewrites for private data need the user's explicit OK; GitHub keeps old commits reachable through PR refs.
