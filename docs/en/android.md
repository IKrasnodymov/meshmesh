# MeshMesh for Android

> Translated from the Russian original [docs/android.md](../android.md); when they differ, the original is current.

The app shows the device's own web interface (`web/index.html` — the same page the firmware serves;
`tools/pio_web.py` compresses it at build time) and connects to the board in three ways:
Wi-Fi, Bluetooth LE and USB. All sections of the page — chats, nodes, map, navigation, connections,
radar and motion sensor, modules, settings, Klondike solitaire and chess — work over any of them.

The page and the app speak the 15 languages of the screens (`i18n/web/<lang>.json`, rules in `i18n/README.md`).
The language is chosen on the login screen and in Settings, by default the phone's; connection messages,
USB firmware-update errors and the app's notifications (`I18n.kt`) follow the page's language.

Sources — `android/`, package `org.meshmesh.app`, Android 10 and newer (minSdk 29, targetSdk 35).

## Build and install

```sh
cd android
export JAVA_HOME="/Applications/Android Studio.app/Contents/jbr/Contents/Home"
./gradlew testDebugUnitTest assembleRelease
adb install -r app/build/outputs/apk/release/app-release.apk
```

The build copies `web/index.html` into the app's resources, so the app's interface always
matches the firmware web page of the same revision. Android's public version is independent of
firmware and lives in `versions.properties`. Release 0.4.0 is named `0.4.0+<versionCode>`, with CI
code `1000000 + run_number * 100 + run_attempt`, passed to Gradle as `MM_VERSION_CODE`.
Local builds use `0.4.0+local`, code 1000000. See [versions and publishing](releases.md).
Without the project key, the local `release` package is signed with the debug
key and installs directly. The APK on the website is built by GitHub Actions and signed with the
project key (`MM_KEYSTORE`, `MM_KEYSTORE_PASSWORD` from the secrets), so that new versions install over old ones. In the debug build
WebView debugging is enabled (`chrome://inspect`).

## How it works

- `MainActivity` — a WebView with the page and `assets/host.js`, `assets/host.css`: a connection
  screen instead of the password form, and interception of `fetch('/api/…')`. Other requests (OpenStreetMap
  when preparing a map) go to the phone's internet as usual. Uploading a map picks the file
  with the system dialog; “download” saves a file through the Android dialog.
- `MeshService` — a foreground service: keeps the connection in the background; with the app minimized
  it reads `status` every 8 s and, when RX grows, the history; new incoming messages become
  notifications (tapping opens the chat); one notification per chess game (the opponent's move, a
  challenge, a draw, the result; tapping opens the board), chess is checked right after the board
  receives something and at least every 32 s.
- Notifications are set on the “Chats → Notifications” page (since 0.11.0; the same on the device web page):
  direct — all or off; channels and Public — all, mentions only or off (Public defaults to mentions only);
  any chat can have its own setting (there, or in the channel or contact card). A mention is
  `@[board name]`, as MeshCore apps reply, or a keyword, case-insensitive; a muted chat stays silent even
  when mentioned. Also: chess, new nodes, connection lost, sound and vibration, quiet hours by the phone's
  clock (notifications go to the silent “Messages without sound” channel). The “Feed” tab lists the
  messages notifications report, with a filter (mentions, direct, channels, chess, nodes) and an order:
  newest, oldest, by chat. The page keeps the settings (`localStorage`) and passes a copy to the service
  with `MeshNative.setAlerts`; the service's rules are `Alerts.kt`, matching the page's `alertFor()`. Muted
  chats do not count towards the unread badge; a “mentions only” chat counts only its mentions.
- The time in a chat is when the board received the message (sent, for your own), with the date
  for earlier days. If the board clock is unset (Heltec and other boards without an RTC after a
  restart), the app sets the phone's time once on connecting with the `clock` command; messages
  received before that stay without a time.
- Reply to a message by swiping its bubble from right to left, as in Telegram (double-click on a
  computer). MeshCore has no reply field, so a reply is plain text: in a channel, a reply to someone
  else starts with the `@[Name] ` mention; otherwise with a quote line `> start of the message` up to
  40 bytes. The page shows the quote as a block and highlights the mention; board screens show the text as is.
- `Updater` — updates of the app itself from the website. The site publishes `app/version.json`
  (number, name, size and SHA-256 of the APK; `tools/app_release.py`) and a copy `app/meshmesh-<number>.apk`.
  On start the app reads the description; if the number is higher than its own, an «Update» card
  appears on the connection screen and in «Connections» (also «Check for updates» there); while a
  device is connected, the «Link» tile and the «Connections» row carry a dot, and the first entry into
  a device per app run shows one notice. The APK is
  downloaded to the cache, checked by size and SHA-256 and handed to the Android installer, which asks
  once to allow installs from MeshMesh and checks the signature itself. Updates are enabled only in a
  build signed with the project key.
- `flash/` — firmware of an ESP32 board over USB from the website: «Connections → Board firmware» while
  connected over USB (or through the bridge on a computer). `FirmwareUpdate` takes `firmware/boards.json`
  and the board's `manifest.json` — the same four files and offsets the browser installer writes
  (without a language mark) — and checks them (DIO bootloader, partition table, application).
  `EspLoader` speaks to the ROM loader as esptool 5.4 does without its stub: entry by DTR/RTS (the USB
  Serial/JTAG sequence on Heltec), a chip check, RTC watchdogs off over USB Serial/JTAG, 460800 baud on
  USB-UART, compressed writes in 1 KB blocks, an MD5 of every region, exit by the watchdog (Heltec) or EN.
  NVS (key, settings, contacts), LittleFS (history) and the language stay. The app then connects again.
  A break in the middle of a write leaves the board in the ROM loader: «Retry» writes it again. Heltec V4
  and V4 R8 report the same board — the PSRAM size picks the revision. GAT562 (nRF52): `NrfDfu` — a
  1200-baud touch, the bootloader appears as a separate USB device (Android asks for access to it during
  the update), then the serial DFU as `site/nrf52dfu.js` does (the packets match byte for byte,
  `NrfDfuTest`): only the application is written — the image with the screen language the board already
  has (`langs` in the status, the site's `lang_images`) — the board's storage and the `--` language mark stay.
  While the update runs, the app does not connect by itself to devices that appear.
- `api/HttpApi` — Wi-Fi: the device's HTTP server (`src/Portal.cpp`) with Basic authentication.
- `api/CommandApi` — USB and BLE: every page request becomes the command that
  the device's HTTP handler executes (`executeCommand`), with the same response codes.
- `link/` — channels: `UsbLink` (usb-serial-for-android), `BleLink` (GATT), `TcpLink` (a bridge
  on a computer); `LineTransport` — one command at a time, one response line.

### Wi-Fi

The device's access point (`MM-XXXXXX`, WPA2, 192.168.4.1) is joined from the app through
`WifiNetworkSpecifier`: Android shows its own prompt, the network is used only by the app,
and mobile internet remains for everything else. The password is on the device screen; if you previously
connected over USB or BLE while the access point was on, the app already knows the password of this boot
(it changes at every device start). “Other address” — a device or a bridge on a network
the phone is already connected to.

### Bluetooth LE

Finding the board: since firmware 0.9.0 it is named `MeshCore-<name> XXXX` (XXXX: 4 hex digits of the node key) and advertises the stock MeshCore
service; the app finds it by the `MM` mark in the manufacturer data (company 0xFFFF), and boards with
firmware before 0.9.0 by the `7a9e0001-…` service ([companion.md](companion.md)).
Service `7a9e0001-…`: a command is written to RX with acknowledgement (up to 255 bytes), the response arrives
as TX notifications and ends with a newline. Both characteristics require
authenticated pairing: on the first connection Android asks for the PIN from the device
screen. The PIN is made once and kept in the board settings. BLE is on by default in the normal mode (off in
repeater and room modes, so the board can sleep), and the user's choice survives a restart (except a
restart after a crash). If the phone remembers a pairing that the board no longer has (its flash was replaced),
the app removes the old bond and asks for the PIN again. BLE is slower than the other channels, so
lists (history, nodes, chess, settings) are re-read only when `status` changes or
every 20 s, and the page refreshes every 4 s.

Since 0.25.0 (no firmware change needed):

- in the background the connection uses a 120 ms interval instead of 15 (`BleLink.relax`), and the fast one again while the history is read; the
  hidden page no longer polls the board along with the service or marks the open chat's messages as read with nobody looking;
- one notification per chat with its last messages (`Threads.kt`), with "Reply" and "Mark as read"; it goes when the chat is open on the
  page. The page takes what was read in the shade when it is shown (`MeshNative.takeReads`);
- the app waits for the board without a time limit until the user presses "Disconnect": after Bluetooth was off, a phone restart or an app
  update (`BootReceiver`), or Android ending the service. If the pairing is lost, no PIN is asked in the background: a notification comes;
- if the board does not answer a connection within 20 s, the screen shows an error (it used to stay at "Connecting over Bluetooth…").

Phones with an "Autostart" setting (ZTE/Nubia, Xiaomi, Huawei, Oppo, Vivo and others) forbid the start after a restart, an update or the end of the
service themselves: allow autostart for MeshMesh in the phone's settings. Without it the link returns when you open the app.

Since 0.24.0 (firmware 0.35.0):

- a failed connection (code 133 or 62: the first packet of the connection was lost) is tried up to five times;
- when the link drops, the app waits for the board (up to 15 minutes in 0.24) and reconnects by itself, keeping the open chat; the
  "link lost" notification comes only if the link has not returned within 30 s;
- the history is read again when `history_rev` in `status` changes, not after every packet of other nodes; while a direct message in
  an open chat waits for its acknowledgement, the page refreshes every second;
- replies over BLE fill whole notifications: reading the history took 1.1 s instead of 3.8 s.

### USB

M9 (CH340 bridge, 1A86:7522) and Heltec V4 (built-in ESP32-S3 USB, 303A:1001) over OTG.
Control lines as in `tools/device.py`: on the M9 DTR and RTS are off, on the Heltec DTR is on —
connecting does not restart the board. The M9 is switched to 921600 baud (like `tools/maps.py`); every
3 s of idle time the app sends `\r` so that the board does not fall back to 115200; on a baud-rate failure it falls back
to 115200 and repeats the command. When a board is plugged in with a cable, Android offers to open the app,
and it connects by itself.

## Firmware commands for the app

Added to `executeCommand`, so they are available over USB, BLE and `/api/command`:

| Command | Response | Purpose |
|---|---|---|
| `connections` | JSON: SSID, Wi-Fi password, BLE PIN | previously USB only; now also over paired BLE |
| `radar web` | JSON `/api/radar?open=1` | opens and holds the radar (10 s), with network names, like the web page |
| `radar do {JSON}` | `OK …` / `ERR …` | `/api/radar` actions: track, untrack, peak, csi, calibrate, close |
| `map tile Z X Y OFFSET [LEN]` | `OK tile SIZE OFFSET BASE64` | a tile file from the SD card in parts of up to 6144 bytes |
| `sendjson {"to":…,"text":…}` | same as `send` | text with a newline that does not fit on the command line |
| `channels` | JSON `/api/channels` | MeshCore channels; for a paired client, with the links of private channels |
| `channel do {JSON}` | `OK …` / `ERR …`, JSON for `probe` | `/api/channels` actions: add, remove, invite, probe |
| `pet` | JSON `/api/pet` | the pet: its state and 16×16 picture (the "Pet" section, [pet.md](pet.md)); actions `pet adopt`, `release`, `cuddle`, `feed`, `heal`, `name`, `mortal` through `/api/command` |
| `dice` | JSON `/api/dice` | dice: mode, characters, pool, saved rolls, counters, results and the grid (the "Кости" section, [dice.md](dice.md)); actions `dice roll`, `pool`, `saved`, `grid`, `counter`, `char` through `/api/command` |

The diagnostic command `radar` still does not print network and device names; `radar web`
prints them, like the page over Wi-Fi. The BLE response is now sent in notifications the size of
the negotiated MTU (up to 244 bytes instead of 20) and only when NimBLE buffers are free
(`os_msys_num_free`); otherwise the notification is deferred: a lost fragment would corrupt the response.

Map tiles that have been read are cached on the phone (up to 200 MB); the copy is used as long as
the tile header on the SD card (size and CRC) has not changed, so viewing again over BLE is fast.

## Maps on the phone (0.16.0)

Map areas are kept by the app itself (`api/MapStore.kt`): in internal storage or on the phone's SD
card when there is one (the app's own folders, removed with the app). They are the same MMT1 tiles as
on a board's SD ([maps-format.md](maps-format.md)), so the map works with any board, including those
without an SD card (Heltec, T114, GAT562), and with no board at all: «Maps without a device» on the
connection screen. «Download a new area» and «Load a map file» ask where to save: the phone (storage
or SD card), the device SD or a `.mmmap` file. The page takes a tile from the phone first
(`/phone-maps/tile`, served by the WebView), then from the board's SD. In «Maps» a phone area can be
shown, deleted or copied to the device SD (over BLE above 300 KB with a warning). The page's bridge is
`window.phoneMaps` in `host.js` with the `MeshNative.map*` methods; errors come back as `ERR text`.
The 200 MB cache of SD tiles is separate and may be trimmed; saved areas are not.

## MeshCore contacts

Open **Nodes → Add contact** and paste a link or scan a QR code. Opening a
`meshcore://contact/add?name=…&public_key=…&type=1` link in a messenger also launches the app.
Check the name, type and public key with the sender before tapping **Add**. A link alone
cannot verify identity or radio reachability. **My contact** shows your QR code and lets you
copy or share the link. It includes your name, public key and node type. Your location and
private key stay on the device.

Under **Add contacts automatically**, select the node types and choose whether to
replace old entries. Tap **Save** to store the settings on the board running firmware
0.34.0 or later. See [commands and details](companion.md).

## MeshCore channels: QR codes and links

Over BLE the channel list is cached like the nodes and reread after any action or when the number
of channels in `status` changes. A channel invitation is a link
`meshcore://channel/add?name=…&secret=…`; the app takes it in two ways:

- `MeshNative.scanQr()` — the page opens a QR scanner (zxing-android-embedded, no Google
  services). The camera permission is requested at the first scan.
- A link from the phone's camera or a messenger opens the app (intent filter `meshcore://channel`).

Both lead to `MeshHost.channelLink(text)` (`assets/host.js`): other text is rejected
(“Invalid MeshCore link”), a link is passed to the page's
`openChannelLink(link)`, which asks for confirmation. While no board is connected, the link waits
for the connection; a link that launched the app is not repeated when Android recreates the screen.

## Testing on a computer

```sh
.venv/bin/python tools/usb_tcp_bridge.py --port /dev/cu.wchusbserial110   # USB protocol on :8771
.venv/bin/python tools/web_usb_bridge.py --port /dev/cu.usbmodem101 --http 8093  # HTTP API
```

In the emulator the computer is visible as 10.0.2.2: “USB → USB via computer” tests the command
layer (the same code as for USB and BLE on the phone) with a real board, “Wi-Fi → Other address”
tests the HTTP client. The USB bridge stays at 115200 baud and refuses to change the baud rate. For
firmware the client starts with the line `MMRAW1`: the bridge passes bytes as they are, drives DTR/RTS
and the baud rate, and reopens the port when a native USB board leaves the bus after its restart; for
nRF52 it makes the 1200-baud touch itself and moves to the bootloader's port, and back after the update.

Unit tests (`./gradlew testDebugUnitTest`) cover what breaks silently:
UTF-8 split across notifications, log lines among responses, a JSON response broken by a
Wi-Fi driver log line, a late command response after a timeout, the 255-byte BLE limit when
uploading a map, a newline in a message, response codes, tile assembly, the BLE list cache and the
channel commands (the page's JSON on one line, the `probe` answer, older firmware).

## The phone's position for wardriving (0.13.0)

In the "Wardrive" section the "Send the phone's position" switch asks for precise location and, while the board
is connected, sends it the phone's GPS fix every 5 s when it is 50 m or better (`wardrive do {"action":"fix"}`).
The app's service then also runs as a location service, so the position keeps coming with the screen off.
Details: [wardrive.md](wardrive.md).

## Limitations

- An nRF52 board (GAT562) that the phone was paired with under the previous firmware comes with
  a stale Android service cache; the app clears it and discovers the services again
  (`docs/gat562.md`).

- Packet detection, compatibility and radio parameters — as in the firmware (`docs/verification.md`).
- Uploading a map over BLE runs at about 2 KB/s (180 bytes per write); for a large package the app
  suggests uploading over USB or Wi-Fi.
- The ESP32 driver line `wifi:timeout when WiFi un-init` sometimes ends up inside a USB response
  (after closing the radar); the app detects the truncated JSON and repeats the command.
- One board at a time; to switch — “Connections → Disconnect”.
- Firmware over USB was checked from the emulator through the bridge on Heltec V4 (USB Serial/JTAG; a
  break in the middle of a write and «Retry») and M9 (USB-UART CH340, 460800 baud): write, MD5, restart,
  reconnection; key, settings, history, NVS, SD and the map kept. GAT562 (nRF52) is not checked on the
  board. USB OTG on a phone (including the access question for a device that appears after a restart)
  and classic ESP32 are not checked.
- The QR scanner and `meshcore://` links were checked in the emulator (camera prompt, refusal, the
  scanner opening, a link before and after the page loads); reading a real QR code with a phone
  camera has not been checked.

## Firmware 0.19.0 / Android 0.12.0 settings

[Notifications, quick replies, channel priority and retention, periodic time and counting](notifications.md).

## Ticks and opening a chat (0.21.0 / Android 0.14.0)

An outgoing message shows what happened to its packet, as in messengers: one grey ✓ — in the air; one red ✓ —
the board heard no repeat for 30 s; two teal ✓✓ — a repeater repeated it; two lilac ✓✓ — only ordinary nodes with
relaying did (a mesh without repeaters: every repeat hash matches a contact of the chat type); two green ✓✓ — a
direct message was confirmed (ACK). An unknown hash counts as a repeater. The legend is on «Радио», the exact
state and the number of repeats on the packet path page. The node itself hears the repeat: no repeat does not
prove the message was lost.

A chat opens at the first unread message (the «Новые сообщения» mark), else where it was left (the message at the
top of the screen is kept per chat in `localStorage` `mm-chatpos`), else at the end. A round button returns to the
end and counts the messages that came while the chat was scrolled up.

Since Android 0.13.3 any whole JSON line answers a command: Quick Send, the quick counter, wardrive, tournaments
and page commands (`server`, `remote …`) answer JSON, but the app took only `OK…`, waited 45 s and held every other
request. An answer that outlasts its timeout is awaited while bytes keep arriving (up to 60 s), so the next command
does not take it for its own.
