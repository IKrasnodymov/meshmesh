# MeshMesh verification

> **0.37.3 / Android 0.26.2: the full transmit power of the Heltec V4** (30 December 2026, issue #15 and a report by a V4 owner). The SX1262's current protection stayed at 60 mA on the V4
> (RadioLib's default), so settings above 14 added no power; now it is 140 mA. On the V4 and T096 the page says what the setting means at the antenna. **Checked** on a V4.3 with a trace
> T114 → V4 → a distant repeater → back (the SNR at which the distant node hears the V4), alternating 60/140 mA on one build, 5–10 readings each: 14 dBm gave −9.2/−9.4 dB, 18 gave −9.6/−8.4,
> 22 gave −10.6/−8.4. The clean image `493d0a1` (boot 777, a repeater): −10.5 at 10 dBm, −7.8 at 22; the power is back at 10, with the same settings, key and history. The V4 and V4 R8 builds,
> `tools/mesh_sim`, the screen preview and the app's tests pass. **Not checked:** the V4.2 (GC1109) and R8 on hardware, the power with an instrument, heating in long transmissions at 22 dBm, the new caption by eye.

> **0.37.2: presses of the single button are kept while the board is busy** (29 December 2026, a report in issue #12: quick counting threw the user into the menu). A received advert stopped the main
> loop of the T114 for 0.8–1.9 s (its signature is checked) and the button was not read meanwhile. **Checked** with a temporary build that presses the button's pin itself:
> T114 with the loop busy for 1.9 s: 0.37.1 counted 0 of 8 presses, 0.37.2 counted 8 of 8 and 12 of 12, and 11 of 12 while signing an advert (40 ms pauses); a hold is recognised. V4: 8 of 8, 12 of 12.
> The clean image `6cc116b` runs on the T114 (boot 39) and V4 (774), and `2acb2f2` on the GAT562 (boot 82, a repeater), with the same settings, keys and history; the M9 has a keyboard and stays on 0.37.1. The Chinese T114 image is 709036 bytes. **Not checked:** presses
> by a finger, the other one-button boards (built only), light sleep with the new button sampling.

> **0.37.1 / Android 0.26.1: a GPS that is switched off is not a module fault** (29 December 2026). The page, the app and the M9/T-Deck screen counted a GPS switched off in
> the settings as a fault ("Modules: 1 fault"); now they say "off", and a GPS that is on but silent is still a fault. The T-Deck no longer counts the clock, compass and IMU it does not have.
> **Checked:** the page's code in eight GPS states and on the answers of three boards, 0 faults; the M9 screen in `tools/ui_preview`; the M9 (boot 406), V4 (772) and T114 (33)
> updated to `c4a0942`, with the same settings, keys and history. **Not checked:** the T-Deck on hardware, the GAT562 (not connected, still 0.37.0).

> **0.37.0 / Android 0.26.0: MCMP compression, channel data, receive gain** (29 December 2026, `docs/en/channels.md`, `docs/en/companion.md`,
> `docs/en/boards.md`). **Checked:** the app's codec gives the same bytes as the examples of the MCMP v3 description; builds of 13 boards, the Chinese
> T114 image fits; `tools/mesh_sim` with a compressed message through a repeater and damaged data. T114 (boot 32) and GAT562 (79) run
> `ec02dcc` with the same settings and keys. Between them on the air (`tools/companion_check.py --data`): channel data both ways, the `mcmp3:…` entry
> in the history, a signature, direct messages with ACK. The app in the emulator with T114 over USB: a message of 101 → 36 bytes received by GAT562, an
> incoming one opened in the chat and in a notification, cyr2lat delivered with ACK, the gain switched off and on from the page, by command and from
> the repeater console. M9 (boot 405) and V4 (771; it is a V4.3 with the KCT8103L) run `a71dec9` with the same settings, keys and
> history. M9 ↔ T114: channel data both ways, a signature, ACK. V4 without the LNA: a distant node −80 → −105 dBm, the T114 on the desk −40 dBm instead of an
> overload, and the T114 hears V4 as before. **Not checked:** MeshCore Open Advanced on a phone, the LNA on V4 R8 and T096, the benefit in a noisy
> band, cyr2lat in the app on a phone; the full `finish_on_hardware.py` run was not done.
> **The app on a phone** (NX729J, Android 15, the published APK 0.26.0+1013101, a T114 over Bluetooth): updating over 0.25.1 kept the data and the link came
> back by itself; in a temporary channel with the M9 a message left compressed (36 bytes instead of 57) and reached the M9 as `mcmp3:…`; the M9's answer was opened in the chat and in the notification of the app in the background.

> **0.36.2: the logo on the boot screen** (26 December 2026). While a board starts, every board with a display shows the logo and the name (M9 and T-Deck
> also the version) instead of a line of text (`include/Splash.h`; pictures of four sizes in `include/Logo.h`, written by `tools/logo.py`). **Checked:**
> renders in `tools/ui_preview` for M9, T114, 160×80 and OLED, builds; the Chinese T114 image fits.
> Image `834ed2e` runs on M9 (boot 382), T114 (30) and GAT562 (76): the same settings, keys, channels and history, adverts of M9 and T114 heard by the
> others, M9 ready 5.6 s after reset. **Not checked:** the logo on the boards' screens by eye, V4 and the community boards.

> **0.36.1 / Android 0.25.1: one logo** (26 December 2026). A chat bubble with the letter M replaces the two earlier marks (nodes on the site, an antenna
> in the app): the site, the social image, the board page's sign-in and tab, the app and notification icons, the READMEs. There is one drawing,
> `tools/logo.py`, and Pages checks every copy against it. The boards' own screens have no logo; radio and settings are unchanged. **Checked:** M9, Heltec V4
> and T114 builds, app tests and build, the page and the site in a browser, the icon and the sign-in screen in an Android 16 emulator. **Not checked:** the
> page with the new logo served by a board over Wi-Fi.

> **Android 0.25.0: background, notifications, the link coming back** (26 December 2026, `docs/en/android.md`). **Checked** with a separate copy on an NX729J phone and
> the T114 over Bluetooth: the interval goes from 15 to 120 ms in the background; private messages of the M9 were notified in 6–9 s, three in a row in one
> notification; a reply from the shade reached the M9 once, "Mark as read" cleared the page's counter, opening the chat removed the notification. The link came
> back after a board restart (4 s), the phone's Bluetooth being off (6 s) and the board's Bluetooth being off (2 s). M9: connected in 2.5 s, the same 120 ms, notified in 7–8 s.
> After the process is killed or the app updated this phone does not start it: its "Autostart" setting forbids that; in an Android 16 emulator the service came
> back after a kill, an update and a reboot. **Not checked:** a reboot of the phone itself, battery use (not measured), waiting for the board for hours,
> a pairing lost in the background.

> **0.36.0: the path of a node's last advert for MeshCore apps** (26 December 2026). On companion command 42 the board answers when, and through which
> repeaters, it heard the last advert of a node (`docs/en/companion.md`; the idea and request are PR #7). The last 16 nodes are kept until a restart.
> **Checked** with the third-party `meshcore` Python library over USB: on the T114 "not found" before an advert and a path without repeaters after an advert of the M9 nearby;
> an advert of an outside node reached the T114 through one repeater and the M9 through two, and the path each board returned matched the first copy of the packet on air.
> The time of an app's messages is still kept (6 of 6). `tools/mesh_sim` passed; M9, V4, T114, GAT562 and T-LoRa V2.1 were built; the Chinese T114 image is 705032 of 712704 bytes.
> The M9, T114, V4 and GAT562 run 0.36.0; the V4 and GAT562 (repeaters) kept their settings, key and history, and each relayed the other's advert. M9 ↔ T114 through the GAT562 and directly:
> private messages 10 of 10 and 8 of 8 with ACK, a temporary channel 3 of 3 both ways, one copy each. The first three M9 messages took the old path through the V4, which was off, and arrived on the second try. **Not checked:** how the MeshCore phone app shows the path; the new `advert_path` check
> in `tools/companion_check.py` was not run because it posts to Public.

> **0.35.2: the repeat counter of the MeshCore app** (26 December 2026). With 0.35.1 the app on a phone showed repeats for only 3 of 8 messages of the T114,
> although the board heard them for all: a channel message of the app went out with the board's time instead of the app's, and the app did not know its own packet.
> **Checked** on the M9 (`9b04ca2`): over USB the time was kept in the copies of 6 of 6 messages (0 of 6 in 0.35.1); the MeshCore app 1.52.0
> on an NX729J phone over Bluetooth showed repeats for 9 of 9. After two failed connections the app counted every copy twice;
> once restarted, its number matched the board's (5, 5, 6). An old pairing, made before the MeshCore service existed, gave "Failed to find BLE Service"; "Forget"
> in the phone's Bluetooth settings helped. `tools/mesh_sim` passed. The M9, V4, GAT562 and T114 run 0.35.2; on the T114 over USB
> the time was kept for 6 of 6 too, with settings, key and history in place. The new `channel_time_kept` check of `tools/companion_check.py` was not run: it posts to Public.

> **0.35.1 / Android 0.24.1: repeats in MeshCore apps, the name of a private channel** (26 December 2026). The board did not send the app
> copies of received packets (`PUSH_CODE_LOG_RX_DATA` 0x88), so MeshCore apps always said that no repeat was heard (issue #10).
> A private channel can be renamed on the page, in the MeshMesh app, with `channel do` and from a MeshCore app (`docs/en/channels.md`).
> **Checked:** the T114 and the M9 over USB with the third-party `meshcore` library for Python, a Heltec V4 as a repeater: 6 messages each to a private
> channel, for all of them the library got copies of the repeats (from the V4 and other repeaters on air); the contact list (24 and 41) was complete every time;
> renaming by command and over companion, refusal for Public and an empty name, the temporary channel removed. The page in Chromium with
> `tools/web_demo.py`: renaming, the error, the typed text kept. `tools/mesh_sim`, 12 scenarios. All three boards run 0.35.1 (`0ab300d`) with their roles, links and history kept; the full run was not repeated.
> The GAT562 was updated from 0.26.0 to 0.35.1 over USB (`72a0ce6`): key, history and repeater role kept, the games moved into a folder once; the V4 and the
> GAT562 as repeaters passed on 8 of 8 unscoped messages of the M9, the GAT562 waited for a free channel 13 times. Neither passed on the M9's messages with its
> region until that region was set on them (`docs/en/regions.md`); after `region put` and a restart both passed on 8 of 8.

> **0.35.0 / Android 0.24.0: channel repeat, "Send again", search, countries, battery** (26 December 2026). A channel message whose repeat was not
> heard goes out once more as the same packet; an undelivered one is sent by hand (`resend SESSION ID`, page, screens); search in
> chats on the page; 902–928 MHz, SF5–6 and a country list; screen turned over (`docs/en/channels.md`, `docs/en/networks.md`, `docs/en/boards.md`).
> **Checked:** `tools/mesh_sim`, 11 scenarios: the repeater missed a message, and the second packet is byte for byte the same with one
> copy at the recipients; the sender does not hear the repeat, and no second copy is shown; no repeat without repeaters; `resend` of
> a direct and a channel message; exchange at SF5 and SF6. `tools/ui_preview` scenarios of five interfaces, with sending again on M9, Heltec and
> T114. The page in Chromium with `tools/web_demo.py` and substituted answers: search and the jump to a message, the button, the
> fallback for older firmware, choosing a country and saving. All 18 boards build. Chinese images: T114 703880 bytes of 712704, GAT562 684924, T096 689232, fakeTec 682532;
> without switching off the unused USB classes of the nRF52 (video, MIDI, HID, disk, WebUSB) the Chinese T114 did not fit (713720). The simulator also
> passes on Linux with ASan and UBSan, as in CI. Android tests and the release build pass.
> **Battery and links** (26 December, `docs/en/power.md`, `docs/en/android.md`): Bluetooth radio sleep on the ESP32-S3, 80 MHz with Bluetooth and light
> sleep without it on compact boards, history written in batches, connection retries and automatic reconnection in the app. A second
> copy of a sent message that appeared on the page for a moment is fixed. The T096 and Wireless Tracker fill the 160×80 screen.
> Found and fixed on the way: on the nRF52 with 24 contacts the node list was cut off (not enough memory) and the app did not open the
> chats; a relay now repeats a packet at a random moment, as stock MeshCore does, not at one of five: the recipient's ACK (200 ms) used to
> meet the second of them (183 ms). In `tools/mesh_sim` (scenario `beside`) the old code lost up to half of the ACKs beside a relay, the new
> one none in 12 runs.
> A restart of the ESP32 during start-up was found and fixed (by the V4's crash trace, the stack of the SDK's `ipc1` task overflowed; 1012 of its
> 1024 bytes were in use even without a crash): 2–3 % of the starts when a program sends USB commands in the first seconds with Bluetooth
> on. The stack is raised to 2 KB at link time (`src/Power.cpp`); 95 starts after that passed, with 1036 bytes free.
> **Checked on hardware** (M9, Heltec V4, T114, an NX729J phone, 26 December):
> the steps of the full `finish_on_hardware.py` run on the M9 and V4 (images of `9dd64c7`) passed: exchange with stock MeshCore both ways, direct
> messages and channels, Bluetooth, Wi-Fi, maps, screens, chess, radar and CSI, a restart that keeps history, keys and settings; the last four checks (Wi-Fi and Bluetooth both
> ways) were made by the same tools separately, after the run stopped at a Bluetooth connection that was not established;
> USB, the 1200-baud touch and an update of the T114 without the extra USB classes, with history, contacts and key kept; M9 ↔ T114
> 6 of 6 direct messages with ACK; after the history change T114 → M9 6 of 6 at the first attempt (a 1–2 s write used to lose
> acknowledgements); a temporary channel on three boards, one copy each; an unheard message repeated once after 20 s; `resend` for a channel
> and a direct message; SF6 between M9 and V4; 915 MHz accepted, 800 refused; an idle V4 with Bluetooth: 80 MHz, `ble_sleep` 99 %, chip 31 °C instead of
> 43–44; light sleep of the V4 in a temporary build that ignores USB: 172 of 180 s asleep, 8 of 8 messages at the first attempt. The app (a separate
> test copy) over BLE: connections to three boards, one bubble per message, the delivery mark in 4–5 s instead of 13–25, the link
> back 10 s after a board restart, a background notification; all 33 sections open without errors, and search with a jump to the message,
> typing on the on-screen keyboard and the country choice work by touch; a message T114 → M9 is delivered in 3.6 s, "Send again" delivers, one copy at the receiver (a message of the
> board's previous start goes out as a new one, and its old "not confirmed" record stays).
> A Bluetooth connection between the boards fails at the first attempt in about a quarter of the cases, with the radio's sleep (5 of 23) and
> without it (6 of 24); the app makes up to five attempts, the check now three.
> The run stopped several times on the checks themselves: unlocking the M9 opened an unanswered chess invitation instead of the chat, and
> stock MeshCore written over MeshMesh without a power cycle started in the year 2043 or 2071. The SDK keeps its time counter in RTC memory
> without a checksum, and in the stock image it lies where MeshMesh keeps the clock's source. When going back to stock firmware,
> power the board off once. MeshMesh checks its own mark and does not take a foreign time.
> Found by the run and fixed: when Wi-Fi was turned off, the ESP32 driver printed its own line to the USB port and broke the reply (19 of 56 on the V4). It
> could also break replies to the app and companion frames over a cable. After start-up the driver log no longer goes to the port: 146 replies, none broken.
> The air log showed a board nearby, by its signal level the GAT562 with firmware 0.26.0 and relay on, starting its repeat over the M9's answer, which lost the ACK;
> the V4 with this version waits in that case. Losses beside old boards remain until they are updated.
> After publishing (`02e8195`) the app 0.9.1 on the phone found 0.24.0 on the site by itself and updated; the last device was kept and the T114 connected.
> The first try was refused by Android's own check (`INSTALL_FAILED_VERIFICATION_FAILURE`): the app had been opened over the installer.
> **Not checked:** current and battery hours; the T096 and Wireless Tracker on the boards themselves; 902–928 MHz on air; the other
> community boards; the GAT562 with this version. Native speakers have not read the translations.

> **0.34.1: more reliable radio** (25 December 2026). The busy-channel check before sending never worked on the SX1262
> before this version: RadioLib leaves only the enabled flags in the register, the preamble flag was not enabled, and a board
> could start sending over a packet it was receiving. The flag is now enabled, and a preamble and a header have deadlines
> derived from SF/BW/CR (`include/ChannelSense.h`): a false preamble holds a message back for at most ~0.2 s at SF8/62.5 kHz
> (on the LR1110 of the M9 it could hold it for up to 4 s). Packets whose header says they carry no CRC are dropped. Heltec V4 and T096 get
> MeshCore's receiver setting (bit 0 of register 0x8B5). The core and the server roles take over fixes from MeshCore 1.18–1.19
> (`lib/MeshCore/PATCHES.md`): a new login no longer evicts an administrator, a repeater does not answer the echo of its own
> reply, and minimal loop detection is on for new installations. `status` has `tx_waits` (a send put off because a packet was
> arriving) and `rx_stale` (false preambles dropped).
> **Checked:** `tools/mesh_sim`, several copies of the real `MeshRadio.cpp` and MeshCore core over an SX1262 model in virtual
> time: delivery, sending during another node's packet, false preambles, a third of packets lost, a silent recipient, a route
> through a repeater, a channel, a packet without CRC. All 8 scenarios pass; the 0.34.0 code on the same model sends over the
> packet being received. The simulator and `tests/protocol_test.cpp` run in CI with ASan/UBSan. **Not checked:** nothing on
> hardware, no boards were on USB; the model says nothing about sensitivity, the effect of register 0x8B5, real interrupts or timing.

> **0.34.0 / Android 0.23.0**. MeshCore contacts and automatic additions. Local builds passed for M9,
> Heltec V4, V4 R8 and T114 (Chinese image 710,680 bytes), along with Android unit tests and release APK build.
> Chromium with a mock API checked the preview, invalid and self links, adding a contact and setting the repeater mask.
> ZXing decoded the page QR code. Parser test is `node tools/contact_check.cjs`.
> No USB boards were available. Contact migration, radio adverts, settings across reboot and the phone
> camera remain unverified on hardware for this release.

> **0.32.1 / Android 0.21.2: sending without waiting** (13 November 2026). From an app user's report: after «Send» the
> field cleared, but the message showed in the chat late, sometimes much later. The cause was the page, not BLE: it waited for
> the `/api/send` answer (over BLE queued behind the running poll's requests) and for a full poll (`refresh`: status, history,
> nodes, settings, chess, pet, dice — seconds each over BLE); if a poll was already running none started, and the message
> waited for the next timer round. Now (`send`, `outbox` in `web/index.html`) the message shows at once with a clock
> («Sending to the device»), after the board's answer with one faint tick («The device took it, waiting for the air»; the
> board's status 1 is now shown so too instead of a clock), and the board's copy replaces it at the first history read
> started after the answer; the poll after sending starts at once or when the current one ends. Sends keep their order; on a
> refusal the bubble goes and the text and reply return to the field. Checked in a browser on `tools/web_demo.py` with 1.2 s
> per request and one request queue (BLE-like): bubble after 3 ms, tick after the answer, replacement without duplicates,
> refusal with the text back. Not checked on a phone over BLE or on the boards.

> **0.32.0: emoji on the screens, T114 backlight** (13 November 2026). At a T114 user's request. Emoji: about 300
> common emoji (faces, hands, hearts, weather, animals, food, things, travel, signs) as 12x12 pictures after Twemoji 15.1
> (CC-BY 4.0), `tools/emoji.py` → `include/EmojiData.h` (~10 KB). In colour on the M9/T-Deck (12 px), T114 (16 px), T096
> and Wireless Tracker (palette `ColEmoji0…`), as silhouettes on monochrome OLEDs and e-ink. Skin tones, FE0F and ZWJ are
> not drawn (the base emoji shows), a flag shows its country letters, an emoji without a picture a frame. Before, the M9
> drew a frame and the compact boards and the T114 skipped emoji. For the Chinese T114 to fit, the T114 leaves out the
> 8 px CJK fonts (its small text uses the 12–13 px ones). T114 (and T096) backlight: after `analogWrite` the LEDA pin
> stayed with the PWM module and `digitalWrite(HIGH)` did not switch it off, so the dark (and powered-off) screen glowed
> black at any brightness below the maximum; now the pin leaves the PWM first, and power-off pulls the panel's lines low.
> Checked: all 18 boards build, nRF52 packages with every language (Chinese T114 710872 bytes, 1.8 KB free; GAT562 zh
> 688660), the `tools/ui_preview` scenarios for M9, T-Deck, Heltec, GAT562 and T114 in ru/en/zh/ar, the emoji on the
> screenshots. **Not checked:** on hardware — neither the emoji nor the T114 backlight in the dark (no boards on USB); the
> T096 and Wireless Tracker build only.

> **0.31.0: double click — back** (13 November 2026). At a user's request: on the single-button boards (Heltec V4/V3,
> Wireless Tracker, T114, T096, E213 and others, not the GAT562 with its joystick) a double click steps back, as in stock
> MeshCore: it closes a popup, the menu, the radio editor, a game, an open app, otherwise goes to the previous screen. It
> is a separate switch, off by default: “Settings” menu → “Double click”, “Settings → Screen” on the page and in the app,
> `set {"double_back":true}` (NVS `dbl_back`). When on, a single click acts 0.4 s later (it waits for a second one); the
> quick counter and counting with the button in dice keep their clicks immediate. Checked: all boards build (Chinese
> T114: 710696 bytes, 1 KB free; T114 without modules), the `tools/ui_preview` scenario for Heltec and T114 (a single
> click after the wait, back from recipients, an app and to the previous screen, a hold after a click, the counter, the
> menu item in ru/en/zh/ar). **Not checked:** the physical button on boards (no boards on USB) and the switch on the
> page in a browser (no Chromium on the machine).

> **0.30.3: battery voltage** (10 November 2026). A Heltec V3 owner compared the screen with a voltmeter on the battery
> connector: the board read 160–200 mV low while discharging (3.20 → 3.40 V, 3.55 → 3.71 V) and 80–100 mV low while
> charging (3.48 → 3.58 V, 3.73 → 3.83 V), that is 3–6 %. We read the 390k/100k divider right after switching it on, at
> 11 dB attenuation with a 4.9 multiplier; Meshtastic waits 10 ms and uses 2.5 dB and 4.9 × 1.045, MeshCore waits 10 ms
> on the T114/T096. Now the same: V3, Wireless Tracker, E213 — a 10 ms pause without stopping the loop
> (`src/HardwareCompact.cpp`), 2.5 dB, V3 and Tracker × 1.045; V4 (divider always on) — 2.5 dB instead of 0 dB and
> × 1.045; T114/T096 — 10 ms instead of 2 ms. The other boards match MeshCore and were not changed. The 14 affected targets (Chinese T114: 709912 bytes)
> were built. **Not checked on hardware:** no boards were on USB; how close it now is to the voltmeter will show from the
> V3 owner's new readings.

> **0.30.2: storage after Meshtastic is created by itself** (10 November 2026). A second report from the same user: two
> T114s, installed from the site after "erasing the system", still do not save settings. The cause from our T114's original
> flash copy: the factory Meshtastic 2.7.15 runs its code over 0xD4000–0xDDA00, with no file system; its erase clears only
> InternalFS. `mountStorage` (`src/nrf52/Platform.cpp`) now creates the storage when the first two blocks hold neither
> `littlefs` nor a littlefs v1 block header. The rule was checked on the copies (Python, the same condition): Meshtastic
> T114 — create; MeshCore GAT562, 7 of our T114/GAT562 storages (including the one torn on 7 October) — leave alone; 2 blank
> areas. 4 nRF52 targets built; the Chinese T114 is 709864 bytes (2 KB free). **Not checked on hardware:** no T114
> connected; boot over Meshtastic and the storage creation were not observed.

> **0.30.1 / Android 0.21.1: storage and backup after feedback** (10 November 2026). A T114 user reported after installing
> that settings were saved neither from the phone nor on the board. From the code: after Meshtastic/MeshCore the area at
> 0xD4000 holds foreign data, MeshMesh does not erase it without asking, the storage is not mounted and `set` answers
> `ERR settings storage`; only the screen said so («No storage: menu»). Now the page/app show a «Storage not created»
> card with a button (`fsformat` + `restart`), the site an nRF52 install step. Backup: the file holds one public key
> (`node.public_key`), only the private key is applied; the file name uses local time. Checked: the page with
> `tools/web_demo.py --no-storage` in a browser (card ru/de, `set` refused, two presses, gone after creation), the file name
> (09-23 at UTC 06:23), the key preview from `node.public_key`, dictionaries; M9 and T114 builds. **Not checked:** the
> user's actual cause (their board was not seen), the card on a T114 over BLE in the app.

> **0.30.0 / Android 0.21.0: backup** (9 November 2026, `docs/en/backup.md`). All 18 targets built; the Chinese T114
> image is 709672 bytes (about 3 KB free: the MeshCore receive delay uses `powf`, the double `pow` is no longer linked).
> The page with `tools/web_demo.py` in a browser (390×844): saving the file (sections, node key), the restore preview
> (changed settings, unticked ones for another board's copy, unknown settings, new channels, contacts, templates,
> counters, sheets, node key), the order and content of the commands sent, the 14 dictionaries, the Android tests and
> the release APK 0.21.0+local with the page. **Not checked:** no boards were connected — the `identity`, `identity set`
> and `contact add` commands and the access-point-only key on hardware, moving a copy to another board, a restore over
> BLE from the app and on nRF52.

> **0.23.2: T114/GAT562 restarted after a foreign littlefs** (14 October 2026). User report: a T114 V2 without GPS
> after WhisperOS 1.2.5 (based on MeshCore) restarted endlessly with 0.23.0 from the site and by UF2. Its bootloader is
> ours (0.9.0-2-g836c8dc, S140 6.1.1). Cause: a foreign filesystem mounted and ended, then still called by the modules
> (`docs/en/t114.md`). Checked on our T114: the site's 0.23.0, with `MMLANG:ru`, normal role with BLE — stable on our
> storage; after WhisperOS on a blank area 0.23.0 resets after `BOOT ui`, 0.23.2 runs without storage for 2+ min,
> the screen says «No storage: menu», creating storage with the button (USB events) brings storage and radio back.
> Our T114's storage was saved (`backups/t114/…-before-whisper.bin`) and written back byte for byte; result — 0.23.2
> `build_sha256=3724843FA496…`, same key, settings identical, history 64. Built heltec_t114, gat562_30s, heltec_v4,
> Chinese T114/GAT562 images 702928/671404 bytes. **Not checked:** the GAT562 and the user's board on 0.23.2.

> **0.23.0 / Android 0.16.0: maps on the phone, relief, a node map for every board** (14 October 2026, `eef8590`).
> Checked: Android unit tests (including `MapStoreTest`: MMT1 format, CRC, a newer area over an older one, bad tiles
> refused), APK; page (1467 keys) and chess dictionaries; the map codec on the Kazan packages; builds m9, heltec_v4,
> tbeam (T-Beam at 95.0% of its 3 MB slot). Demo page in Chromium: the node map with a base map and without an SD
> (fitting nodes, tapping a node, the filter, dragging), Zermatt prepared with relief "to the phone" (a stand-in
> storage), copied to the demo board's SD, deleted; 17 pages in ru/en. Android 16 emulator without a board: Zermatt
> with relief saved to phone storage (20 tiles, 1.24 MB, 6 s), shown after restarting the app, zoom to z17 from z15,
> «Maps without a device», BACK from the map list. Emulator with the M9 through `usb_tcp_bridge.py`: 24 nodes, 7 with
> positions on the map; `local.mmmap` imported to the phone (218 tiles in 0.4 s), tiles of that area taken from the
> phone in 0.2 s while the SD over USB is slow. M9 flashed with `flash.py`: `build_sha256=B2745654FBBC…`, boot 283 (before it an interim `44b7590-dirty` build, boot 282),
> settings identical, history 64, the active area «Казань» unchanged.
> **Not checked:** the app on a phone and over BLE, copying a phone area to a real board's SD, the firmware serving
> the page over Wi-Fi, relief of a flat area (Overpass answered 504 on every mirror during the check), Heltec V4 (not
> connected), T114/GAT562 not flashed (no nRF52 code changed); the full suite was not run.

> **0.22.0 / Android 0.15.0: the device page and the app in 15 languages** (14 October 2026, `d5c53b8`). The Russian text of
> the page, `host.js` and Kotlin is the key of `i18n/web/<lang>.json` (1431 keys, 14 languages, `tools/web_i18n.cjs check`);
> ESP32 serves the page and the dictionaries gzip-compressed (`tools/pio_web.py`). Checked: all 15 targets build (T-Beam
> at 94.2% of its 3 MB slot, M9 2.9 MB); Android unit tests and APK; Node checks of the chess page; the demo page
> (`tools/web_demo.py`) in headless Chromium in all 15 languages, 17 pages each, en, ru, de, ja, ar looked at (Arabic text
> right to left inside the left-to-right layout). Android emulator with the V4 through `usb_tcp_bridge.py`: the
> connection screen and all pages in English from the phone's language, the native notification "MeshMesh connected";
> changing the language in Settings reloads the page and reconnects by itself (a login race after the reload was found
> and fixed). V4 flashed with `flash.py`: 0.22.0, `build_sha256=BF702D950C8C…`, boot 269, settings and history (64) kept.
> **Not checked:** the firmware serving the page and dictionaries over Wi-Fi on hardware (no board was reached over
> HTTP), M9, T114, GAT562 and community boards not flashed, the app on a phone, translations by native speakers; the
> full suite was not run.

> **0.21.1: M9 screens, BACK, GPS and unlocking** (14 October 2026; the checks below ran on the local build `b22a094-dirty`). (1) The faint "clock" over other
> pages is LCD image retention: with the screen dark the M9 only turned the backlight off, and the panel kept driving
> the last frame for hours, most often the lock screen. Now the panel sleeps (DISPOFF, SLPIN) and wakes with the
> backlight, as on the T114; the same for the T-Deck (no board). A ghost that already formed should fade with time.
> (2) BACK from Navigation, Module health, Help, Radio, Screen, Connections and the map list returns where the page was
> opened (the menu, the settings, the map, a hotkey), with that tile or row selected; Navigation opened from the menu
> used to return to the settings. (3) Navigation has a GPS switch as its first item (hold ADV and Screen still work);
> the Satellites row shows "used of in view" from GSV. (4) Unlocking the M9: besides holding OK (its time is set by
> the keyboard controller, not the firmware), two OK presses within 1 s. The button hold on one-button boards (Heltec,
> T114, community boards) is 0.8 s instead of 1.2 s, as on the GAT562 joystick. (5) M9 GPS: a 2048-byte UART buffer instead of 256 (22 ms at
> 115200 baud, less than a map frame); `clock` reports `gps_in_view`, `gps_systems`, `gps_failed`.
> Checked: previews m9, tdeck, heltec, gat562, t114 with new back, switch and double-OK checks (the T-Deck check now
> expects Module health to return to Nodes, where @ was pressed); builds m9, heltec_v4, heltec_v3, tdeck, heltec_t114,
> gat562_30s, the Chinese T114 image at 702496 bytes. M9 flashed with `flash.py` (`build_sha256=535E70E72DDF…`, boot 280,
> then with double OK `406E3D6517AA…`, boot 281; one OK and two OKs 1.5 s apart do not unlock, two in a row and the
> hold do): settings kept; with USB
> keys Navigation from the menu → back to tile 3, from the settings → back to row 2, Module health via @ → back to the
> settings; a screenshot of Navigation with the switch. M9 GPS indoors: the receiver tracks GPS, GLONASS, Galileo and
> BeiDou, 2→12 satellites in view within 2 min, 0 used, 1 failed checksum. GPS turned off again afterwards, as it was.
> **Not checked:** the panel sleeping and waking by eye, the ghost fading, a fix under open sky, double OK with the
> physical keys, 0.8 s on the Heltec/T114 (not flashed), the T-Deck; no full run.

> **0.20.3 / Android 0.13.3 and 0.21.0 / Android 0.14.0: community feedback** (12 October 2026). (1) The app took
> only `OK…` as an answer, while `quick`, `people`, `wardrive`, `tour`, `server`, `remote …`, `internet info` answer
> JSON: each request waited 45 s with the rest queued behind it ("Загрузка…", "--:--"). Now any whole JSON line
> answers (also in `tools/device.py`); a late answer is awaited while bytes arrive (up to 60 s) — otherwise the radar
> got the history ("reading 'filter'", points vanished). (2) ESP32 over BLE built the history as one string and
> copied it ("ERR history response memory" on the Heltec V3 without PSRAM): BLE and HTTP now stream it from a
> `HistoryReply` snapshot; `status` adds `heap_max_block`. (3) The radar skips an answer without `targets` and has a
> colour legend; `refresh` rejects mixed-up answers. (4) The site's buttons give `meshmesh-<version>.apk`. (5) 0.21.0:
> ticks of outgoing messages (grey / red after 30 s / teal — repeater / lilac — only relaying nodes / green — ACK),
> legend on «Радио»; a chat opens at the first unread message or where it was left, a down button with a counter.
> Checked: Android unit tests (17 in `ProtocolTest`; new: JSON answers of the pages, an Arduino log line, a 3 s late
> answer); the Android emulator with V4 through `usb_tcp_bridge.py` (USB, not BLE): Quick Send, counter and wardrive
> open in 0.25–0.5 s, radar 40 targets, real history ticks teal; the page with a mock in a browser — a wrong radar
> answer dropped, legend, every tick, opening at «Новые сообщения», returning to the place, the button with its
> counter; builds m9, heltec_v4, heltec_v3, tdeck, heltec_t114, gat562_30s, Chinese T114 image 702000 bytes.
> V4: 0.20.3 (`7ec30c2`, `B6BC63EFAB17…`, boot 264), then 0.21.0 (`92f0de3`, `6C33B324763D…`, boot 265), settings and
> history (64) kept, `heap_max_block` 114676. **Not checked:** the history over BLE (macOS keeps an old pairing with
> the V4) and over HTTP on a board, the Heltec V3 itself, the app on a phone; M9 and T114 stay on 0.20.2.

> **0.20.2 / Android 0.13.2: Heltec V3 user feedback** (11 October 2026). (1) App: the "App · Bluetooth", "Board
> firmware" and "MeshMesh app" cards on "Connections" piled up every 3–4 s — a 0.20.1 regression: the page skips an
> unchanged list (`setHtml`) while `host.js` kept adding its cards to it; they now have their own box. The app's home
> shows the link with a "Disconnect" button (BACK on home only puts the app in the background). (2) One-button screens
> and the T114 estimated the charge linearly, the page, app and M9 with a Li-ion curve: 47% against 41% at 3.73 V; all
> now share `batteryPercent()` (`include/Hardware.h`), checked equal to the JS over 3.0–4.3 V. (3) "Our relay limit" is
> now "Relay hop limit" with an explanation (like `flood.max`), "Always connected" is "Keep Wi-Fi connected" with a
> description. 0% on the Heltec V3 matches the 3.08 V the board measured (below 3.3 V is empty); whether the measurement
> itself is right (divider 4.9, 11 dB attenuation) is not established without the board and a multimeter.
> Checked: builds m9, heltec_v4, heltec_v3, heltec_t114, gat562_30s, Chinese T114/GAT562 images 701984/670524 bytes;
> APK `0.13.2+local` with unit tests; the page with `host.js` and a mock `MeshNative` in a browser — after ~10 refresh
> cycles and ticking the sync, one link card, the SSID field keeps focus and text. V4 runs 0.20.2 (`48350b5`,
> `build_sha256=85610942C6D2…`, boot 262): settings, key and history (64) kept, status bar drawn. The T114 runs 0.20.2
> (`de138f9`, same code, `build_sha256=1D15028EE1BA…`, boot 19): repeater role, settings and history (64) kept. The M9 runs 0.20.2
> (`0140195`, same code, `build_sha256=56E9B1412633…`, boot 263): 14 dBm, relay off and history (64) kept, screen drawn. The app on a phone and the Heltec V3 are unchecked, no full run.

> **0.20.1: fixes from community reports** (11 October 2026). (1) One-button boards: while paging, the Quick Send,
> manual counter and dice pages stay closed — a click moves on, a hold opens them (`app_open` in `ui`); exits are
> marked "< Exit". (2) Device page and app: "Connections" re-rendered every 3 s and closed the keyboard while typing
> the Wi-Fi SSID/password; now it does not re-render while a field has focus and keeps what was typed; the Wi-Fi
> client state is shown in Russian. `esp_core_dump_flash: No core dump partition found!` at boot comes from the
> prebuilt Arduino core (our layout has no coredump partition) and is harmless. Checked: screen emulator for
> Heltec/T114/GAT562/M9/T-Deck (ru); builds m9, heltec_v4, heltec_v3, heltec_t114, gat562_30s; Chinese T114/GAT562
> images 701952/670444 bytes; T114 flashed with 0.20.1 (`build_sha256=3AC3F556FAAB…`, boot 16) — USB keys: a click
> passes the pages without counting/rolling, a hold opens them, the menu exits; the Wi-Fi form in a browser with stub
> data. M9 and V4 were not connected: 0.20.1 not installed there, no full run; physical buttons, Heltec V3 and
> Android on a phone unchecked.

> **0.20.0 (0.19.1 + wardriving): final full run on M9 and V4** (10 October 2026). `finish_on_hardware.py` on the
> packages of commit `9e83c2a` finished: `artifacts/release-check.json` — `passed_hardware_suite`. Installed: M9 —
> `build_sha256=C6253E1CB252…`, boot 251; V4 — `8598F9967516…`, boot 258. The run went with `--resume`: the
> `meshcore-stock` step failed twice — adverts gave no contacts within 12 s, then "stock clock far ahead" (the V4
> GPS now receives spoofed dates: 4 September 2025, 1 October 2026) — and passed on the third try; `heltec-ui`
> stopped on the new "Wardrive" screen the check did not know (now hidden there); `heltec-ble` failed to connect
> once and passed on the retry. Afterwards interfaces were restored (M9 Wi-Fi/BLE off, V4 Wi-Fi off, BLE on), power
> and relay unchanged. ESP32 classic builds (`tbeam`, `tlora_v2_1_6`, including the published 0.19.0) abort at
> start in QEMU allocating the history (`new[]` in `MeshRadio`); not checked on hardware, unrelated to wardriving.

> **0.20.0: wardriving, targeted check on M9 and V4** (10 October 2026, intermediate build). Packages 0.20.0 installed with `tools/flash.py`: M9 — `build_sha256=3394D5422378…`, boot 245;
> V4 — `41C5A7944B0D…`, boot 252; revision `1321ce0-dirty` (worktree sources before the commit). Settings,
> history (64) and keys kept, no restarts during the check. The full run is the entry above.
>
> On air: M9, pinging every 50 m, sent 6 pings to `#wardrive`, all with echoes — V4 (`C99339`, SNR +16 dB) and
> eight third-party repeaters of the mesh (AB, 77, D0, D5, D3, DA, C2, D2). Pings stayed out of the chat
> history. The passive log of M9 recorded V4's advert directly (key `C99339`) and its copies via DA, D3, D0;
> V4 logged 16 points and 411 Wi-Fi/BLE radar records. M9's position came from the `fix` command over USB (the
> app's path), not from a phone; V4 used its own GPS: the fix date, 10 October 2026, matched the clock with 9
> satellites, so it was accepted. The web page (USB bridge, browser) showed the section, the points on the map
> and the CSV, GeoJSON, KML and WiGLE exports. The M9's own screen was captured over USB. Afterwards
> wardriving was switched off, the test log of M9 deleted; M9 stays in `#wardrive`; interfaces as before
> (M9 Wi-Fi/BLE off, V4 Wi-Fi off, BLE on). Not checked: T114, GAT562 and community boards on hardware (only
> builds, all language packages and the preview), the position from the app on a phone, a drive with a real
> GPS fix, physical buttons.
> **0.19.1: Quick Send recipient on all boards** (10 October 2026, builds and native UI).
> The shared compact interface now starts with a pinned recipient card too:
> OLED uses an outline, inversion and an arrow; T114 uses a colour card with a caption and name.
> Opening and confirming a recipient do not send a preset. Cancel returns to the card;
> confirmation saves the ID and selects the first preset. Exit remains after the ten presets.
> All 15 targets build. Native M9, T-Deck, Heltec, GAT562 and T114 scenarios pass in ru/en/zh/ar:
> open/cancel/confirm, first/last preset text and destination, navigation and scrolling;
> T-Deck also checks taps on the pinned card and presets. Screen captures were reviewed.
> Full Chinese GAT562 image: 671032 bytes (41672 free); T114: 702124 (10580 free).
> Both boards also build and package without chess/pet/dice, including Chinese.
> USB was not used in this check: the Wardrive session owns the devices. These images were not installed,
> and their physical buttons/touch and radio exchange were not checked. The earlier M9 hardware check below
> applies only to package 50B447386207…; its result was not transferred to new builds sharing the version.
> Report: `artifacts/quick-recipient-all-check.json`; captures: `artifacts/quick-recipient-all-ui/`.

> **0.19.1: M9/T-Deck Quick Send recipient** (10 October 2026, targeted check).
> Recipient selection moves from the end of the list to a separate top card. The current channel/contact
> is highlighted, and the card stays visible while scrolling all ten presets. Enter opens recipients without
> sending; confirming saves the target ID and selects the first preset. M9/T-Deck builds pass; native M9
> scenarios pass in ru/en/zh/ar, T-Deck in ru with touch checks. Initial and scrolled screenshots were reviewed.
> M9 runs the separate `artifacts/quick-recipient-release/meshmesh-m9-0.19.1` package,
> `build_sha256=50B447386207…`, boot 244, revision `1321ce0-dirty`.
> Production USB key events tested opening/cancelling recipient selection, choosing Public, switching to V4,
> and sending the first and last UTF-8 presets: physical LoRa, delivery ACK and one received copy on V4.
> V4 remains on 0.19.0 (`BC6A4D591373…`, boot 251). Keys, identities, preferences, templates and the original
> recipient are preserved; M9 Wi-Fi/BLE off, V4 Wi-Fi off/BLE on. No full 0.19.1 suite was run;
> full 0.19.0 reports below retain their original image scope. Physical M9 keys and T-Deck hardware are untested.
> An initial 25-second ACK window on the first local build timed out; ACK was observed later on the same boot.
> This attempt is retained separately and is not counted as a pass. Final report: `artifacts/quick-recipient-check.json` (0600).

> **0.19.0: final M9 and V4 installation** (10 October 2026). The full `finish_on_hardware.py`
> suite passed: `artifacts/hardware-finish.json` reports `passed`, `artifacts/release-check.json`
> reports `passed_hardware_suite`, with 16 check reports. Installed images match their packages exactly:
> M9 — `build_sha256=189E200C9C56…`, boot 242; V4 — `BC6A4D591373…`, boot 251,
> revision `19fead4-dirty`. Matching version numbers were not used to carry evidence across images.
>
> Confirmed physical bidirectional LoRa with ACK and one received copy; final M9 interoperability with
> official MeshCore companion v1.17.1 (adverts, direct messages/ACK and Public both ways); a chess game;
> M9/OLED interfaces; radio during a UART screenshot; radar and bidirectional CSI;
> Wi-Fi/HTTP/API and exact map-tile readback on both boards; authenticated BLE with PIN,
> complete history reads and BLE → LoRa with ACK in both directions. GPS validation only establishes
> fresh UART bytes and NMEA sentences; the original disabled preference was restored, without proving
> a fresh fix. CSI establishes changing data and a working stream; no human motion test was performed.
>
> Additional production-UI checks on these same images and boots sent UTF-8 Quick Send messages on
> both boards with radio ACK and one received copy, and passed manual counting +1/−1.
> Actual M9 screenshots of the new screens were visually reviewed. Keys were injected over USB;
> physical buttons were not tested. Private reports: `artifacts/wishlist/m9-extra.json`,
> `v4-final-extra.json`, `final-restoration.json` (0600). Network keys, MeshCore identities,
> existing preferences, maps and calibration are preserved. Original interfaces are restored:
> M9 Wi-Fi/BLE off; V4 Wi-Fi off, BLE on. Test messages occupy the bounded history window;
> original histories remain in backups.
>
> M9 debugging fixed two `loopTask` stack overflows by moving UI draft and HTTP command JSON buffers
> to checked dynamic allocations. All 13 ESP32 targets were rebuilt and repackaged after the last
> source change; the two nRF52 builds from the preceding phase are unchanged. The interrupted M9 USB
> write was recovered after reconnection, using verified 128-KiB application chunks and complete flash
> verification before boot; the update did not erase NVS/LittleFS. Temporary official V4 firmware was
> restored byte-for-byte from a full 16-MB backup before installing the final MeshMesh image.
> The suite resumed after test navigation/setup fixes without changing the final images. The first
> M9 BLE connection attempt failed; a retry on the same boot passed. Failed attempts remain in private
> logs and were not counted as successful checks.
>
> Android 0.12.0 APK is built but not installed on a phone. Physical buttons, visible LED colours/blinks,
> successful NTP on an available network, fresh GPS, outdoor range and third-node relay remain unverified.
> Earlier targeted V4/T114 evidence below retains its own image-hash scope.

> **0.19.0 / Android 0.12.0: first targeted V4/T114 phase** (10 October 2026; the full
> `finish_on_hardware.py` run was not performed during this phase). Independent LED/wake/message-popup modes and channel overrides,
> mentions, missing-ACK/repeat warnings, toast settings; Quick Send with ten templates, stable recipient IDs and GPS
> validation; channel priority/history limits and a separate Android archive; periodic NTP on ESP32; repeated rolls
> in the single-button interface; independent manual and BLE/Wi-Fi counters — [notifications.md](notifications.md).
> Single LEDs use different blink patterns; no heard repeat does not prove non-delivery, and device observations
> are not a count of people.
>
> All 15 targets build. Native M9, Heltec, GAT562 and T114 scenarios pass in ru/en/zh/ar, including the notification
> queue, mentions, bounded channels in full history, failed writes/renames and recovery, immutable history snapshots
> sent in small chunks, Quick Send and button controls. Chinese nRF52 packages: T114 — 701452 bytes, 11252 free;
> GAT562 — 670424 bytes, 42280 free. Builds without chess/dice/pet pass and retain the counter. Android
> `testDebugUnitTest` and `assembleRelease` pass, including four archive tests. JavaScript checks (64-message chats,
> compressed maps/corruption, 2632 chess-translation checks), version and web-header checks pass; firmware
> translations: 1438 strings, zero errors and 82 length warnings. Packages and original ESP32 backups pass
> `finish_on_hardware.py --check`; the local `0.12.0+local` APK was built and was not installed on a phone.
>
> Hardware debugging fixed a V4 double exception when saving a large template (drafts/JSON moved to heap),
> starvation of a new low-priority channel in full history, and contiguous-allocation failures exporting 64 T114
> messages: USB/BLE now stream an immutable snapshot one JSON record at a time. Five T114 settings under BLE
> scanning now use one atomic commit: 1.50 s to save, 2.02 s to restore, replacing an initial timeout at 11.4 s.
> On this phase's images, physical authenticated BLE with PIN from V4 to T114 passed selftest, status/config,
> the complete 17705-byte history and a T114 → V4 LoRa send with delivery ACK, while the T114 BLE counter was
> scanning; there were no reboots or USB packet injections.
>
> During this phase Heltec V4 was installed with `build_sha256=4F071425B1BF…`, T114 with `E798B587599A…`; both match their local
> packages exactly, revision `19fead4-dirty`. Targeted checks passed in two stages on these same images: physical
> LoRa both ways with ACK/one received copy, notifications off/mentions/channel override, 18 private-channel
> messages and limits 16/8; then Quick Send, manual counting, four repeated rolls per board (including screen-off
> and incoming RF), history/settings across reboot and an explicit error for a removed recipient without Public
> fallback. These are production UI events over USB, not physical button presses.
> V4 observed four Wi-Fi devices with BLE enabled; LoRa/ACK worked both with the counter and during an NTP attempt.
> Fresh phone time defers NTP; an unavailable test network ends the attempt within 45 seconds and schedules a
> retry in ten minutes. Final V4/T114 boot counts are 239/15: only two/one planned restarts; radio remains healthy,
> USB injection counters did not change. The checker was corrected for slow flash commits and a retained Quick
> Send selection; results were not transferred from a different image hash.
>
> The browser connected to this V4 through a USB bridge (412×915) passed template saving and counter +1/−1,
> with no horizontal overflow. Five complete T114 USB replies: 64 records, 19247 bytes each, 0.46–0.47 seconds;
> heap 51720 → 51720. Keys and existing settings are preserved, the original menu order is retained with
> quick/people added; the temporary channel and Wi-Fi network were removed, templates/recipient/GPS, manual
> count, dice mode and test settings restored. The USB bridge was stopped. Full image hashes are in local
> `artifacts/wishlist/verification.json`, `hardware.json`, `ble-counter.json`, `usb-memory.json`, `restoration.json`
> (0600); histories/secrets remain in ignored backups, outside Git.
>
> During this phase M9, GAT562 and community boards were not connected: installation and hardware operation of these new features
> are not confirmed on them. Physical buttons, LED colour/visible blink patterns, Android on a phone and a
> successful NTP sync on an available network were not tested. The earlier full hardware report is not treated
> as validation of these images; the known Arabic OLED font limitation remains, and native-speaker review is absent.

> **0.18.0: count with the button** (9 October 2026, no full run). One-button boards and the T114 get "Count with
> button" in the counters menu: click +1, hold −1, holding on to 5 s leaves and takes that hold's −1 back (new button
> event 0xa4 in the Heltec V4, compact and T114 drivers). Package 7ee1118 is installed on the Heltec V4 (`E9687E8D…`,
> boot 225, history 64 kept) and the T114 (`473A25E0…`, boot 7, history 45). On both, through USB key events (`uikey
> 13/0xa3/0xa4`): entering from the menu, three clicks +3, a hold −1, a hold through 5 s restored the value and closed the
> mode, the next click changes the screen again; the hint shows on OLED and TFT screenshots. The physical button (real
> 1.2 and 5 s) and counting with the screen off were not checked; radio exchange with this build was not checked
> separately (the network layer did not change). Built: V4, T114 (Chinese image 40 KB free, T114 without dice), GAT562,
> Heltec V3.

> **0.16.0: packet path** (9 October 2026, no full run). The history keeps the path hashes, SNR/RSSI and repeats of a
> message; the "Packet path" page in the web and the app. All 15 targets build (T-Beam and T-LoRa after the history
> moved to the heap; booting these images was not checked, QEMU is not installed); the Chinese T114 image has 41 KB
> free. Heltec V4 (`tools/flash.py`, boots 218–221, finally revision `b586612`) and T114 (`tools/nrf52.py`, boot 3,
> revision `640a05c` — the same firmware without the page fix); the T114 came back after a RESET by its owner, the
> radio settings of both boards are kept. On the real network: a V4 message to a private channel was repeated 6 times
> by 4 repeaters (kept after a restart); a T114 message to a shared private channel reached the V4 directly (0 hops,
> SNR 12.25) and 3 more copies came from repeaters, the T114 heard 6 repeats, one of them by the V4. The V4 missed the
> first T114 message (air). An incoming path with repeaters listed was not seen on hardware (no other messages during
> the check). The page was checked in Chromium on mock data and on the JSON of these messages; RSSI 0 from the V4 on a
> strong signal is hidden. M9 not connected; no phone check.

> **0.15.0: MeshCore regions** (9 October 2026, no full run). A default region and per-channel regions, a search of the
> regions nearby repeaters serve, companion commands 54/55/63/64, `region_scope` in channel links (`docs/en/regions.md`).
> All 15 targets build (T-Beam and T-LoRa after the search buffers moved to the heap; the T-LoRa image boots in QEMU); the
> Chinese T114 image has 42 KB free, GAT562 72 KB. The `tools/ui_preview` scenarios (M9, T-Deck, Heltec, GAT562, T114)
> pass. Heltec V4: `tools/flash.py`, boots 211–215, settings, radio profile and history of 64 kept. `tools/region_check.py`
> passes in full: the region codes of the `txframe` frames match an independent HMAC-SHA256. Search on a real network: a
> third-party MeshCore repeater sent `ru`, `ru-ta`, `ru-ta-kazan` three times, about half of ~12 searches got no answer
> (the stock repeater's limits and the air). The web page through the USB bridge checked through the DOM, no screenshot.
> The M9 was not connected; the T114 hung before the install and stays on its earlier firmware. A repeater forwarding a
> scoped packet and the MeshCore app's region menu were not checked.

> **0.14.1: the Heltec V3 cause found** (9 October 2026). The V3 owner on 0.14.0: `driver gd dio`, `flashprobe`
> `ok` and `rom ok` at every address, `FS OK` after an install with a full erase; writes were lost by builds with the
> QIO driver libraries under a DIO header (fixed in 0.5.1). An NVS broken by earlier writes made Bluetooth abort
> (`NimBLEDevice::init`). In 0.14.1 such an NVS is erased at boot, `fsformat` needs no NVS without a move, and the
> other community ESP32-S3 boards with a DIO header use the DIO libraries. All 15 targets build; in QEMU (T-LoRa) a
> healthy NVS keeps the key and the boot counter, random bytes in NVS are repaired by the Arduino init already — the
> `NOT_ENOUGH_SPACE` erase path was not reproduced. No boards were connected; not verified on the V3.

> **0.14.0: order and hiding of the screen's apps** (8 October 2026, no full run). The `apps` setting (`set {JSON}`, the
> web page, the app through `/api/config`). The M9, Heltec V4, T114, GAT562 and T-Deck build; the Chinese T114 image has
> 49 KB free, GAT562 78 KB. The `tools/ui_preview` scenarios (M9, T-Deck, Heltec, T114, GAT562 with the joystick) check the
> tiles and the page cycle with hidden apps. Heltec V4 (`tools/flash.py`, boot 204) and T114 (`tools/nrf52.py`, boot 27),
> revision `543b2a6` (the same code before the version bump, the board reports 0.13.1), radio settings and name kept. On each board over USB: an unknown ID, a repeated one and a bare "-" are
> rejected; "-settings" does not hide the settings; clicks (`uikey`, the physical button unchecked) go from home to
> Settings, then the rest, never to the hidden Chats and Nodes; an empty string restores the default; no restarts. On the
> Heltec the choice survived a restart (boot 205). The web page through `web_usb_bridge.py` to the Heltec in headless
> Chromium: moving, hiding, saving and "default order" reach the board, no JavaScript errors. A T114 screenshot over USB
> shows the hint "click Settings". The M9 (`tools/flash.py`, package
> 0.14.0 `3627529`, boot 221, history of 64 and settings kept): the same USB checks, keys over USB — first tile Settings,
> second Navigation; a screenshot shows no tiles for the hidden Chats, Map, Radar, Solitaire and the arrows move over the
> shown ones. The APK with the new page is
> unchecked on a phone. All three boards are back on the default order.

> **0.13.1: a status request asked again, checked on the M9** (8 October 2026, no full run). The M9 went from 0.6.0 via
> `tools/flash.py` (boot 219, history of 64 kept), then to 0.13.1 (boot 220). The Heltec V4 served as a room, then a
> repeater. From the M9 over USB `remote`: a wrong password (no answer), admin login, CLI `ver`, a post from the screen
> with ACK (stored by the room), the room's post in the history with its author; the repeater — login, status, CLI,
> trace (SNR 13 › you 15.75). A room's status right after a login sometimes did not come (the room is then pushing posts
> to the new member): 0.13.0 showed "no answer", 0.13.1 asks once more; 4 of 4 "login → status" passed, one answer came
> from the second request (16.6 s). The M9 screen (keys over USB, screenshot): node card → "Server" → the page with the
> admin login, status, trace and a command reply. The Heltec is back in the normal mode (0.13.1, boot 203, history
> 64); `tools/companion_check.py` M9 ↔ Heltec passes. The T114 and GAT562 did not get 0.13.1 (not connected).

> **0.13.0: other repeaters and rooms from the screen** (8 October 2026, branch `feature/remote`, no full run). 15 boards
> build; on the nRF52 the web API, chess, pet, channels and server modules are built with `-Os` — the Chinese T114 image
> has 50 KB free (0 before). Heltec V4 (boot 199) and T114: over USB `remote` from the Heltec to the T114 as a room —
> a wrong password (no answer), admin login, status (the first run lost the answer, a retry took 1.6 s), CLI `ver`, a
> post from the screen with ACK (stored by the room), the room's post arrived in the history with its author; the T114
> as a repeater — login, status, CLI, trace (SNR 13.75 › you 12.5). The web page through `web_usb_bridge.py` to the
> Heltec in headless Chromium: the repeater card with status, replies and trace, no JavaScript errors. The M9, T-Deck,
> Heltec and T114 screens: `tools/ui_preview` only; physical buttons and the M9 screen not checked. The first build hung
> on `remote`: an endless recursion after a search-and-replace in `src/Remote.inc` (fixed before the checks above). The
> T114 is in the normal mode afterwards (boot 26), `tools/companion_check.py` passes.

> **0.12.0: radio settings on the Heltec, GAT562, T114 and community board screens** (8 October 2026, no full run).
> “Settings → Radio...” in the compact interface: frequency digit by digit, bandwidth, SF, CR, power, relay limit,
> relaying, path hash size; the draft is applied by the “Save” row. 15 boards build; the Chinese T114 image has 2 KB
> free (6 before), GAT562 32 KB. The `tools/ui_preview` scenarios (Heltec one button, GAT562 joystick, T114) pass and
> check the state after every step; the screens were viewed (ru, en, de, fr, pt, ar, zh, ja, tr; Arabic on the OLED still
> overlaps rows). Heltec V4 (`tools/flash.py`, boot 187, `004722ED…`) and T114 (`tools/nrf52.py`, boot 21, `1BC0DCCD…`),
> revision `1622561-dirty`, history kept. On each board by USB key events (`uikey`; the physical button was not
> checked): path hash 1 → 2 and save; frequency 868.731 → 868.732 by the last digit, saved, radio restarted (`radio`
> true), then back to 868.731 (digit 2 → 1 in 9 clicks); “Cancel” after changing SF saved nothing. Then T114 → V4 with
> the 2-byte path set on the screen: ACK, one copy, `path_length=64`; no restarts. USB screenshots match the preview.
> Both boards were set back to 1 byte afterwards. The GAT562 joystick was checked in the preview only (board not connected).

> **0.11.0: path hash size in the settings** (8 October 2026, no full run). The `path_hash` setting (1–3 bytes,
> 1 by default): the M9/T-Deck “Radio” screen, the web page, `set {JSON}`, the MeshCore app command
> `CMD_SET_PATH_HASH_MODE` (61) and the field in `DEVICE_INFO`. 15 boards build; the Chinese T114 image has 6 KB free;
> the M9 screen was viewed in `tools/ui_preview` (ru, en, de, fr, ar, zh, ja, ko). Heltec V4 (`tools/flash.py`, boot 185)
> and T114 (`tools/nrf52.py`, boot 19) with 0.11.0 images (revision `47a0a7d-dirty`; V4 `01466A2A…`, T114 `7600BE99…`):
> settings and history kept, default 1; 0 and 4 rejected; the value survives a restart. A V4 → T114 message with
> 2 bytes (after `resetpath`): ACK, one copy, the V4 got the path return with `path_length=64` (2-byte mode, 0 hops).
> T114 → V4 with 3 bytes (set by command 61): ACK, one copy, `path_length=128`. Command 61: mode 3 → `ILLEGAL_ARG`,
> mode 2 → OK and `DEVICE_INFO` reports 2, another sub-code → unsupported. Both boards were set back to 1 byte
> afterwards. Relaying of 2–3-byte packets by third-party repeaters and the screen on a real M9 (not connected) are
> unchecked; not checked from a phone.

> **0.10.0: repeaters, rooms and trace in the MeshCore app** (8 October 2026, no full run). 15 boards build; the
> Chinese T114 image has 6 KB free. Heltec V4 (`tools/flash.py`) and T114 (`tools/nrf52.py`) with a local build; the
> `meshcore` 2.3.15 Python library on the Heltec over USB, the T114 as a room, then a repeater: admin login, status,
> CLI (`ver` → `v1.17.1-meshmesh`, `get name`), room and repeater telemetry (voltage, temperature), a room post with
> ACK, the room's post with its author, own telemetry, trace through the T114 6 of 6 (SNR 12–14 dB per hop), path
> discovery to the repeater (one of three runs got no answer). A wrong password: the repeater stays silent, as stock
> does. The first requests after the app's post were refused by the room: neither board's clock was set and the post
> carried the Mac's time (replay protection); after `set_time` everything passed. The T114 went back to the normal
> mode afterwards (boot 17), `tools/companion_check.py` passes. Not checked from a phone.

> **0.9.0: MeshCore apps (companion protocol)** (8 October 2026, branch `feature/companion`; no boards were connected — not
> checked on hardware or with a phone, no full run). All 15 boards build; the `tools/ui_preview` scenarios (M9, Heltec,
> T-Deck, T114) pass; there is no switch — the advert is always the stock one (`MeshCore-<name>`, Nordic UART) with the
> `MM` mark for the MeshMesh app 0.9.0 (its tests and APK build pass; finding by the mark on a phone not checked).
> The Chinese T114 image has 11 KB free: `MeshRadio.cpp` is now
> built with `-Os` on the nRF52 (−10 KB), so LoRa exchange on the T114 and GAT562 must be checked again. QEMU emulator
> (`tlora_v2_1_6` with `MM_EMULATOR`, no radio): the third-party `meshcore` 2.3.15 Python library gets device and node
> information, contacts, channels, time, battery, the contact card and statistics; adds, finds and removes a contact,
> joins a channel; an unsupported command answers with an error; text commands work after frames.
> **On hardware (8 October):** Heltec V4 (`tools/flash.py`, boot 179, history of 64 kept) and T114 (`tools/nrf52.py`,
> boot 9, then switched from repeater to the normal mode — boot 10) with images of revision `7d7bc4c-dirty` (the sources
> of commit `f61c3b0`; Heltec `BCB8B92E…`, T114 `DB47EAC2…`). From a Mac over Bluetooth `MeshCore-T114` is seen with
> the Nordic UART service and the `MM` mark of company 0xFFFF. `tools/companion_check.py` over USB frames both ways
> (the app on the T114, the Heltec as the peer, and the reverse): device and node info, the peer in the contacts, a
> direct message with its ACK (`PUSH_SEND_CONFIRMED`, 1.0–1.3 s; one copy on the peer), the peer's reply and a Public
> message received by the app, the peer got its ACK, text commands work after frames; no restarts. The first run lost
> the Public message: the check sent it right after the direct one while the T114 was sending its ACK; now it waits
> for the ACK. The Bluetooth name with 4 hex digits of the key (commit `f86f755`, Heltec boot 180, T114 boot 12, revision
> `f86f755`): a Mac sees `MeshCore-Heltec V4 C993` and `MeshCore-T114 FAE7` with the `MM` mark; after `set {"name":…}`
> on the T114 the advert shows the new name at once, no restart. A name change on the T114 answers in ~1 s without
> Bluetooth and ~2 s with it (nRF52 flash write), on the Heltec in 0.05 s; the first answer after installing missed the
> 8 s wait of `device.py`, though the name was saved. Not checked from a phone (MeshCore and MeshMesh apps over
> Bluetooth, pairing).

> **0.8.0: power off** (7 October 2026, branch `power-off`, no full run). All 15 boards build; the `tools/ui_preview`
> scenarios pass (the menu, two OKs, the "Turning off..." and "Device is off" frames). **Heltec V4** (`f0caee3`, image
> `CE80DADF…`): `poweroff` switches it off after ~4.5 s, USB goes and does not come back (watched for 20 s); the owner
> turned it on by holding PRG twice — `reset_reason` 8 (deep sleep wake), history (64) and contacts kept. The farewell
> frame on the screen and the current while off were not checked. **T114:** the first variant with System OFF switched
> off, but after holding USER the board did not start: its bootloader takes USER held at reset for the Bluetooth OTA
> update mode (seen as `HT-n5262-OTA`, no USB). After a RESET in one such case LittleFS did not mount: two 4 KB pages
> (0xD4000 with the superblock and 0xDC000) were erased and not written back — the trace of an interrupted write; the
> exact moment is not established. A copy of the region is in `backups/t114/` (0600); at the owner's choice the storage
> was created again (`fsformat`): the T114 has a new node key, history, contacts and the pet are lost, the radio
> profile matches the network. The nRF52 now has a soft off (the CPU waits for the button in System ON; after a ~1 s
> hold the LED lights, the restart follows the release): on the T114 (image `D3425988…`) the owner turned it on by
> holding USER — `reset_reason` 3, storage and radio fine, BLE back. The GAT562, M9, T-Deck and community boards were
> not checked on hardware; the T114 Chinese image has 2 KB left.

> **nRF52 modules** (7 October 2026, branch `feature/dice`; the T114 and GAT562 were not connected — not checked on
> hardware). Chess, the pet and the dice are left out with `MM_NO_CHESS|PET|DICE` (`include/Modules.h`); a custom package
> is built by `tools/nrf52.py package ENV --without … [--lang CODE]`. The T114 and GAT562 were built without each module,
> without chess and dice, without all three (T114: 686 → 581, 629, 641, 566, 567 KB); a T114 package without chess and the
> pet with the Chinese image was made, `manifest.modules` = `dice`. Full set: the 15 boards build, the preview scenarios
> pass. The web page in headless Chromium hides tiles by `status.modules`.

> **Dice on the M9** (7 October 2026): the `feature/dice` build (before the commit, revision `21405ff-dirty`, image
> `CA4D4883…`) installed with `tools/flash.py`, boot 218, history (64) and settings kept, `dice` answers; the owner checked
> the screen with the keys — "everything works".

> **Dice (the DIC3R roller)** (7 October 2026, branch `feature/dice`; no board was connected — not checked on
> hardware, no full run). RPG, Warhammer and counter modes, characters, the `dice` command, the web page and app section
> ([dice.md](dice.md)). The `tools/ui_preview` scenario (`dice checks passed`) checks formula parsing (`2d6+1`, `4к6-2`,
> d%, d66 and bad ones), the range of 400 rolls of 3d6+2, the ends of d%, the digits of d66, subtraction, the grid's
> order, the success count, the commands and the JSON size; the M9, T-Deck (taps on a tab, a grid die, the roll card and a
> counter's +5), Heltec, GAT562 (joystick) and T114 screens were rendered in Russian and English. The web section was
> checked in headless Chromium (1100 and 390 px wide) with a mock API that runs the same `Dice.cpp`: pool, formulas,
> saved rolls, grid, threshold, counters, adding/renaming/deleting a character; no page errors. Found and fixed: quick
> taps on the modifier's "+" used a stale state (commands are now built in turn); `prompt()` became a field on the page
> (WebView has none). The Android unit tests passed (new test `diceAreReadFreshAndTheirActionsGoAsCommands`). Size: on
> the nRF52 the dice and the compact boards' interface (`UiHeltec.cpp`) are built with `-Os` — without it the T114
> Chinese image overflowed by 4.7 KB; now T114 Chinese has 4 KB free, Japanese 7 KB, GAT562 Chinese 34 KB.

> **0.5.1: the Heltec V3 flash driver mode** (7 October 2026). The V3 owner's reply on 0.4.3: flash `c84017`,
> the write is lost at every address from `0x310000` to `0x7ff000`, the storage move failed; other firmware on
> the same board writes. The `heltec_v3` target moved from the `qio_qspi` driver libraries to `dio_qspi`
> (confirmed in the build's map file); `flashstatus` shows the driver and mode, `flashprobe` also writes through
> the ROM functions. Checked only in QEMU (ESP32 T-LoRa, 8 MB): `driver gd dio`, `rom ok`, 85 s without restarts
> after the probe; in the release the ROM test is on ESP32-S3 only (the T-Beam has no IRAM to spare) (watchdog resets in the emulator also happen without commands). The Heltec V4 was not
> connected and we have no V3; not verified on a board.

> **0.5.0: mesh pet** (7 October 2026; firmware 0.5.0, Android 0.5.0). The pet (15 species, optional, every
> board's screen, the web page and the app) and nRF52 language images without the Russian strings (translation
> keys at compile time): T114 Chinese 12 KB free (it would be 3), GAT562 Chinese 39 KB. 15 boards built; the
> screen emulator (m9, tdeck, heltec, gat562, t114) and the Android unit tests passed; Chinese translations
> are found by the new keys. On hardware (7 October): packages `0c31aa7` installed on the M9 (`tools/flash.py`, ELF
> `43D98FA1…`, boot 217) and the T114 (`tools/nrf52.py`, ELF `2C7A2937…`, boot 63, repeater role kept); settings
> and history (64 and 44 records) kept, the pets stayed (their species number is now a new drawing: Lora is Boo,
> Mote Octomesh). The M9's advert was received and relayed by the T114 (`rx` 1, `relayed` 1), its pet's packets
> and relays grew. The app in the Android emulator through `tools/usb_tcp_bridge.py` to the M9 showed the "Pet"
> section and ran "Pet" (the answer "Мурр"). A repeater's pet gets no "friends": in the server role the MeshCore
> server keeps the contacts, not the normal role's node list. Bluetooth, the Wi-Fi page, a phone, physical
> buttons and the GAT562 on 0.5.0 unchecked.

> **Optional pet, web page and app** (7 October 2026, branch `feature/pet`; the full run was not done, no
> boards were plugged in). The app (debug build, unit tests passed, a test for `pet` added) in the Android
> emulator was connected "USB through a computer" to the T-LoRa firmware in QEMU (no radio): without a pet,
> the tile "No pet" and "Start a pet"; an egg with spots of the species' colour; a hatched Buzz with bars,
> experience, "Pet" (Purr, joy +10 %) and "Feed" (Yum, snacks 2 → 1); the name in a field on the page; "Let it
> go" with a second press; the grave with the memory after 7 days without food (died after 2 d 8 h of hunger).
> Found and fixed: the app did not take the `pet` JSON answer (the JSON command list in `Lines.kt`); the
> standard `confirm()`/`prompt()` in the WebView were replaced by a second press and a field on the page; the
> owner's decisions are written to flash at once (QEMU restarts by its watchdog and lost an action saved
> 5 s later). The section was not checked over Wi-Fi or BLE with a real board or on a phone.

> **Mesh pet, branch `feature/pet`** (6 October 2026, commit `9ffbbbf`, version number unchanged — 0.4.3;
> the full run was not done). All 15 boards build; the nRF52 language images fit (the largest, Chinese:
> GAT562 35 KB free, T114 8 KB). Screen emulator (m9, tdeck, heltec, gat562, t114): shots of the egg, a happy,
> a hungry and an ill pet and the grave; death at zero health, a new egg with the old pet remembered, hatching
> after 15 min, no death with death off. This commit was installed with `tools/flash.py` on the M9 (boot 216,
> ELF `002F361C…`) and the Heltec V4 (boot 165, ELF `BCD57A4F…`): settings and 64 history records kept. Over
> LoRa, direct messages M9 → Heltec and Heltec → M9 were delivered with ACK: the sender's `acks` and snacks
> grow, the receiver's `messages`, both `packets`; "friends" are the two nodes each heard (the other board and
> a third-party repeater nearby), not counted again after a restart and an advert. The pet's name and progress
> survived a Heltec restart and reflashing both boards. The pet screen and "Pet" were checked with USB keys and
> screenshots (M9 page with a speech bubble, Heltec hold menu); physical buttons, the T114, the GAT562 and the
> community boards were not checked on hardware; growing up to adult and death only with time skipped
> (`pet skip`), not real days.
> T114 (7 October, repeater): package `3d367a3` (the same code, ELF `1A2D10CA…`) installed with `tools/nrf52.py`
> over 0.4.2, boot 58; the repeater role and 44 history records kept. The colour pet screen, the hold menu
> and "Pet" were checked with USB keys and a screenshot. Radio reception after the install was not checked:
> the M9 and the Heltec were unplugged at the time, `rx` stayed 0.

> **0.4.3: storage in the free OTA slot** (6 October 2026). A user's Heltec V3 erases the LittleFS partition
> (`0x610000`) but does not keep a write, status register `0000`. `fsformat` now puts LittleFS into the free
> OTA slot in that case and keeps the place in NVS; `flashstatus` (JEDEC ID, size, SR1–SR3, storage place)
> and `flashprobe` were added. Checked: the diagnostic build on the Heltec V4 (boot 159) — ID `684018`,
> 16 MB, every slot address `ok`, settings and 64 history records kept; in QEMU (ESP32 T-LoRa with the 8 MB
> layout, a build that fakes the lost write, `MM_TEST_STORAGE_MOVE`) the storage was created at `0x310000`
> (1984 KB) and mounted from there after a restart, `flashprobe` skips the occupied slot. In QEMU an image
> without these changes also restarts by watchdog ~33 s after the second boot — an emulator limit, not
> the move. Not verified on the V3; the full run was not done.

> **0.4.2: message times and a clock without a source** (6 October 2026, local Heltec V4 image `B33C9817…` built before the version bump,
> boot 157; the full run was not done). The app shows the reception time in bubbles and the chat list,
> but some V4 stamps were false: the V4's GPS module reports a fix of 10 satellites dated 8 July 2026
> (spoofed signals; the M9 saw the same) and set the clock from it, and the ESP32 time survived a
> restart marked "not set". Now a GPS or RTC time before the firmware's build date is rejected (the
> position of such a receiver is not used either), GPS does not overwrite a phone or NTP time by more
> than 5 minutes and needs at least 3 satellites; a time kept over a restart stays only with a known
> source. A message recorded before the clock is set keeps 0 and its uptime, and gets the exact time
> when the clock is set (checked: 0 s off, kept after a restart; the M9 confirmed delivery). On the V4
> the spoofed fix was rejected (`gps_conflict`) and the phone time kept. Stamps already recorded
> wrong are not corrected. An incoming message before the clock is set and the unread count on the
> board's screen were not checked (the T114 was a repeater). Built m9, heltec_v4, heltec_v3, tdeck,
> gat562_30s, heltec_t114; Android unit tests and build passed, checked in the emulator with the V4
> over the bridge. Then the published 0.4.2 package was installed on the V4 (`119869e`, ELF
> `E883862A…`, boot 158): settings and 64 history records kept, the phone time survived the restart,
> a direct message to the M9 was delivered with an ACK, one copy, with the right time. The published
> 0.4.2 was installed on the M9 over 0.3.9 (ELF `6E1A4585…`, boot 213): settings and 64 history records
> kept, clock from the RTC. Two pairs of direct messages M9 ↔ V4 were delivered with ACKs, one copy
> each, RX/TX growing, the M9 without restarts. V4 boot 159 before these exchanges was the install of a flash
> diagnostic build from a parallel session (`flashstatus`/`flashprobe`), not a fault. The M9's RTC was 11 s fast; both clocks
> were set from the computer. An old history-restore bug was found: an `id` above 2³¹ reads back as 0
> after a restart (`d["id"]|0`); text, time and status are kept. Fixed in `MeshRadio::restoreHistory` (not released yet):
> a local build on the V4 (`D3ED79D3…`, boot 160) restored all 64 records with no id 0 (14 ids above
> 2³¹), other fields unchanged. The published 0.4.2 package (build
> `e11cfaf`, same code; `9A32B2E4…`, boot 57) was installed on the T114 with `tools/nrf52.py`: repeater
> role, settings and 44 history records kept; the T114 receives the V4's packets (RX grows), the V4 hears
> the T114's advert, no restarts.

> **0.4.1: bounded history-export memory** (6 October 2026).
> On published 0.4.0, switching T114 from repeater to normal mode reproduced an empty history
> response after sender ACK. A potential silent-failure path was removed: the additional 32 KB
> JSON pool. Records are now serialized individually, output length measured first, and memory
> or incomplete-output failures reported explicitly; `status.history_count` checks completeness.
> The role-change test now waits for a CHAT advert, not merely a cached repeater contact.
> **Local images**: T114 `BFD1E2A4…`, boot 46; V4 `AF2E53BD…`, boot 150. The first run passed
> six idle-reception messages with ACK and one copy, BLE enabled, complete history matching
> `history_count`, no resets/injection (`artifacts/power-041-pair.json`). Settings and roles were
> restored (T114 repeater). All 64 V4 history entries were checked. Three further T114 role-change
> cycles returned all 38 records each (`artifacts/history-041-role-cycles.json`), then restored
> the repeater role. All 15 targets built; Android
> unit tests and build passed. Independent versions: firmware 0.4.1, Android 0.4.0 with a new CI code.
> Current, phone, physical-button and other-board limitations remain. These hashes identify local
> images, not subsequent CI images.

> **0.4.0: event waits on every board and a consistent release** (6 October 2026).
> All 15 targets built and packaged, including every language variant for both nRF52 boards.
> Android `0.4.0+local` and the site built; Android unit tests, version/package checks and translation
> checks passed; 975 UI frames generated. Versions come from `versions.properties`; see `docs/en/releases.md`.
> **Local images on hardware**: T114 `2A555B2E…` (boot 36), Heltec V4 `33823E84…` (boot 148),
> BLE enabled on both. `tools/power_pair_check.py` passed six messages: three each way after
> screen-off, with no receiver USB polling until ACK; one copy, ACK, increasing RX/TX and LoRa
> notifications, no resets or USB injection. Report: `artifacts/power-040-pair.json`. Original
> settings and identities preserved; existing T114 history records compared. The original
> T114 repeater (boot 37) and V4 normal roles were restored. Repeater `power_check.py` passed:
> advert reception from V4 during idle, USB and simulated UI wake-up
> (`artifacts/power-040-t114-repeater.json`).
> **Preliminary runs did not pass**: the first returned empty T114 history despite sender ACK;
> records became readable again after a restart. In the second, a packet arrived but the sender
> received no ACK within 100 seconds. Neither cause is established. Separate reports:
> `power-040-pair-first-attempt.json` and `power-040-pair-second-attempt.json`. The subsequent full
> run on the same images passed without those failures; this does not establish long-term stability.
> CI images have their own hashes and revision: these local results do not verify future published
> files. Current, battery life, phone BLE connections and physical buttons were not measured/tested
> for this release. M9, GAT562 and community boards are build-verified, without new hardware tests.
> The full hardware suite was not run.

> Translated from the Russian original [docs/verification.md](../verification.md); when they differ, the original is current.

> **T114: event waits in the nRF52 application loop** (6 October 2026, package `EE52F8C1…`).
> Installed with `tools/nrf52.py flash` after two matching reads of flash 0x1000–0x100000;
> settings, role and node identity matched afterwards. With the screen off, the task waits for
> a LoRa IRQ for up to 20 ms instead of polling every 2 ms, in every role; reception is continuous.
> **Repeater, boot 26**: `tools/nrf52_power_check.py` confirmed idle waits, USB responses and UI wake
> through a simulated USB key. Once Heltec V4 (`D60369E2…`, boot 145) was connected, its adverts
> and LoRa notifications during idle were checked (`artifacts/nrf52-power-peer-check.json`).
> **Normal mode, boot 31**: T114 → V4 delivered with ACK, followed by three consecutive V4 → T114
> messages received from idle, each with a LoRa notification, one copy and ACK. Until ACK, only
> the sender was polled; no USB commands reached T114. RX/TX increased, with no unexpected resets
> or USB injection. T114 was restored to repeater mode (boot 32); settings, node identities, roles
> and BLE states of both boards matched their original snapshots.
> Final report: `artifacts/nrf52-power-pair-check.json`. Two preliminary runs were not accepted:
> a 30 s timeout and requiring a lit screen after it could have timed out. Their reports remain as
> `nrf52-power-pair-first-attempt.json` and `nrf52-power-pair-second-attempt.json`.
> BLE was enabled during testing. Host BLE scanning was cancelled because CoreBluetooth did not
> become ready; a phone BLE connection is not confirmed on this package. M9, Heltec V4, GAT562
> and T114 built; both nRF52 packages include all language variants. Heltec V4 served as the peer
> and was not reflashed: the idle-loop change applies to nRF52.
> **Not checked**: the physical button on this package, current, battery life or long-term stability.
> Task-wait counters do not measure CPU sleep/current. RXPS and scheduled GPS power cycling are
> not implemented yet. The full hardware suite was not run.

> **Heltec T114: the M9-style interface** (5–6 October 2026, build `606703b`, package `EDBC33C5…` through
> `tools/nrf52.py flash`, settings kept). The compact interface's one-button logic is drawn on the T114 by its own
> layer, `src/UiHires.inc`, at 240×135: M9 colours and icons (`include/UiIcons.h`, code shared with the M9), cards,
> avatars, a status bar with clock and battery, key chips, a full-screen chess board; CJK and Arabic at their own
> size. **On hardware**: every page captured over USB (`device.py --screenshot`), ~78 KB RAM free, no restarts; the
> owner looked at the screen and confirmed it. The largest image (Chinese) is 674 KB of 712. **On the computer**:
> the one-button scenario with chess in `tools/ui_preview` (t114) passed; M9, Heltec and GAT562 frames match the
> previous ones except clock digits; M9, Heltec V4, Tracker, GAT562 and T114 build. Not checked: one-button chess on
> the T114 screen in a radio game, phone pairing.

> **0.3.8 — MeshCore channels, contacts in LittleFS** (3 October 2026; `docs/channels.md`). **On hardware**
> (`flash.py`): M9 0.3.8 — boots 137–139, ELF hash `A75EEFEC…`; Heltec 0.3.8 — `E92F48CE…`, boot 92. Both
> boards' settings matched the snapshots taken before, 64 messages kept. Radio check MeshMesh ↔ MeshMesh
> (M9 ↔ Heltec): a hashtag channel with the same ID on both, messages both ways, one copy each; a private
> channel created on the M9 joined by the Heltec from a link inside a text; an invitation as a direct
> message with an ACK, joined and answered; a channel the M9 had not joined counted by its hash, its hashtag
> opened the stored packet, messages arrive after joining; 5 channels kept after an M9 restart; leaving
> keeps the history, joining again gives the same ID, Public cannot be removed. Compatibility with the
> official MeshCore companion v1.17.1 (temporarily on the Heltec, full flash copy verified before and after,
> `tools/channel_check.py`, `artifacts/channel-check.json`): hashtag channel joined by name on both sides,
> a private channel with the key from the MeshMesh link — messages both ways; the invitation received with
> its key, ACK; an unknown channel counted and opened by its hashtag; leave and rejoin. The first install
> showed the M9 NVS (20 KB) nearly full: 482 of 504 entries, the contact list (3.5 KB) and the channel block
> could no longer be rewritten. Fixed: channels are stored compactly (joined ones only), contacts in
> `/meshmesh/contacts.bin`, M9 read marks in `/meshmesh/read.bin` (LittleFS, written through a temporary
> file); the old contact block is moved out of NVS at the first boot and removed. Afterwards the M9 NVS has
> 280 used entries (350 free), the Heltec 228 (402); `status` reports `nvs_used`, `nvs_free`, `contacts_saved`.
> The contacts matched one by one after an M9 restart. On the computer: 14 boards build (GAT562 692 of
> 713 KB, 97%), the QR encoder matches python-qrcode and its JavaScript copy bit for bit, zxing reads the
> codes from screenshots, host rendering and T-Deck touch checks, the page in headless Chrome with a mock
> API, Android `testDebugUnitTest` and `assembleRelease`, 67 new strings in 13 languages. **Not checked**:
> GAT562 and the community boards on hardware (moving the contacts on nRF52 is only built), the page and
> the app with a real board, the QR scanner on a phone. The full `finish_on_hardware.py` run was not done.

> **15 interface languages — 0.3.7** (2 October 2026; `i18n/README.md`). The M9/T-Deck screens and the OLED
> boards (Heltec, GAT562, one-button boards) in English, Russian, Ukrainian, Spanish, Portuguese, French, German,
> Italian, Polish, Turkish, Chinese, Japanese, Korean, Arabic and Indonesian: 861 strings in `i18n/firmware`,
> `tools/i18n.py check` without errors. Glyphs are subsets of Fusion Pixel 8/12 px (Chinese, Japanese, Korean),
> ClearlyU 12 (Arabic: joined letters, right-to-left order within a line while the screen layout stays
> left-to-right) and misc-fixed (Polish and Turkish letters). Checked on the computer: all 14 boards build
> (GAT562 — 683 of 713 KB flash, about 96%); the screens rendered on the host in 15 languages
> (`tools/site_shots.py`), the M9 in Arabic, Chinese, German, Japanese and Korean and the OLED in Chinese looked
> through; the Russian and English M9 screens match 0.3.6 pixel for pixel. In QEMU (T-Beam, ESP32): the language
> from `partitions-de.bin` applies on the first start, a partition table without the mark does not change it, a new
> mark (`ja`) applies once; changing the language with `set` was not checked in QEMU (without a LoRa chip `set`
> hangs on the radio setup). The site is in 15 languages and asks for the device language before installing; for
> nRF52 the page writes the language into the image and recomputes the DFU packet CRC (Node, GAT562 package: 2 bytes
> change, the UF2 matches the image); the German and the Arabic (right-to-left) versions were looked through in
> Chrome with a local build. **On hardware** (3 October, `flash.py`): M9 0.3.6 → 0.3.7, boot 127 (build hash
> `F70A0D6E…`); Heltec 0.3.3 → 0.3.7, boot 84 (`E058B815…`, with the OLED hint clipped by width). Settings and
> key matched the snapshots taken before, the old `russian` became `lang` (M9 `ru`, Heltec `en`), 64 messages,
> 24 nodes and the chess games are in place. `set {"lang":…}` works; on the M9 the home screen and settings were
> looked through via `screenshot` and `uikey` in de, zh, ja, ko, ar, uk, pl, on the Heltec the home screen in zh,
> ja, ko, ar, de, uk; the language survives a restart (M9, boot 128). A message M9 → Heltec was delivered with ACK
> as one copy. GAT562 (`nrf52.py flash`, serial DFU): 0.3.6 → 0.3.7, then the final build — boot 52, hash
> `E1ADA783…`, repeater mode, settings, key, 12 messages and 2 games in place; the OLED looked through in zh, ja, ko,
> ar, pl, tr; after the Turkish title fix (“Röle” instead of the long “Tekrarlayıcı”) the final build is on the
> Heltec too (boot 85, `49AE43CC…`), adverts GAT562 ↔ Heltec received both ways. The M9 runs the previous 0.3.7
> build (`F70A0D6E…`), which differs only in that Turkish string. All boards are back on their languages.
> Installing from the site in Chrome and native-speaker review are not checked, the full
> `finish_on_hardware.py` run was not performed. Limits: 12 px Arabic on the OLED (and in the M9's small rows)
> overlaps the next rows, 8 px CJK on the OLED is dense; incoming messages in these scripts show only the glyphs
> of the subset; the device web page and the Android app are in Russian.

> **Chess with a stock MeshCore companion — the site page `chess/`** (2 October 2026; `docs/chess.md`).
> On the computer: `node tools/chess/companion_check.cjs` — 174 checks, including 300 random games
> (44,692 plies) that matched `src/Chess.cpp` ply by ply. Over the radio: the GAT562 temporarily ran the stock
> USB companion v1.17.1 (build `GAT562_30S_Mesh_Kit_companion_radio_usb` from `upstream/meshcore-stock`,
> serial DFU) against the M9 on MeshMesh 0.3.3 (boot 125 before and after). `chess_companion_check.py`: the page
> code in Node via `usb_tcp_bridge.py --raw` — a challenge from the page and mate in 7 plies, a repeated and an
> illegal move sent as text were ignored, a challenge from the M9 and a draw by agreement, an ACK for every command,
> the positions match, an ordinary message arrived as one copy in “Other messages”, no commands in the M9 chat. In Chrome
> over Web Serial (port chosen by the owner): a challenge, moves by clicking the board with ACK, a draw offer by button; after
> the window was closed, the page itself reopened the permitted port, restored the game and picked up from the companion queue
> the M9's acceptance of the draw. Then MeshMesh 0.3.6 was put back on the GAT562 (build hash matched, boot 50); the key,
> mode, games and history were preserved: the GAT562 USB companion does not use the 0xD4000 region. Bluetooth
> (Web Bluetooth with a BLE companion), Chrome on Android and two pages playing each other were not checked.
> After the check the M9 was updated from 0.3.3 to 0.3.6 via `flash.py` (a build from `main` with this page, hash
> `99282E58…`, boot 126): the settings matched the pre-install snapshot, history, contacts and the game are in place,
> the advert went out and LoRa packets are received. The full `finish_on_hardware.py` run was not performed.

> **Device modes: MeshCore repeater and room server** (1 October 2026; details in `docs/repeater.md`).
> Final installs via `flash.py`: M9 — ELF `A6C14E7DEB5225B1751DF1BC7AE7E4B26F1732781928031EC9CF012E382FE78F`,
> boot 118; Heltec — ELF `429B6B51C8C0C8D67F14589368FD721FA1A39D3E7F160B56AAC5BC6BD7925606`, boot 78 (targeted checks were on `2A9CDCA2…`, boot 77; the new build differs by a check for the presence of a display, which is always true on the V4);
> both in normal mode. The full `finish_on_hardware.py` run was not performed.
> From the side of the official MeshCore companion v1.17.1 (temporarily on the Heltec, then the full flash copy
> written back and verified) against M9 ELF `73F44F7F…`: repeater — 13 of 13 (`repeater-check.json`:
> login, status, telemetry, neighbours, ACL, remote CLI), room server — 9 of 9 (`room-check.json`: login
> with the room password, posts with ACK in both directions, admin login, read-only). The final M9
> differs from it only by a caption in the post window. Forwarding between the boards in both directions, return to
> normal mode without data loss, M9 ↔ Heltec messages with ACK, one copy each.

> **Android app and the commands for it** (1 October 2026): `android/`, `docs/android.md`.
> Firmware: `radar web`, `radar do`, `map tile`, `sendjson`, `connections` in `executeCommand`
> (and therefore over BLE too); BLE replies as MTU-sized notifications (up to 244 bytes) waiting for free
> NimBLE buffers. `bleprobe`, `radio_check.py` and `release_check.py` compare between boards
> only the radio profile (frequency, BW, SF, CR): power and hops are each node's own choice (currently M9 —
> 14 dBm, hops 3, relay off; Heltec — 10 dBm, hops 3). `persistence_check.py` and
> `release_check.py` compare the M9 settings with the snapshot taken before installation
> (`artifacts/m9-config-before-finish.json`), not with the pre-migration snapshot.
> Full `finish_on_hardware.py` run on the final package: M9 — #97, ELF
> `C731B7E9431E4C29BE6DB788D00D3F51A3443A4697F94D9F7E3AA27C4382A30D`; Heltec — #64, ELF
> `D4F0434B402EC580661113BCCB41F7F0DFD11D50ECB5C3429E3BD733861A1585`. All 16 hardware
> stages passed (clock, preservation of history/key/maps/calibration, map, LoRa with ACK in both directions,
> one copy each, chess, UI, parallel load, radar, CSI, Wi-Fi on both boards, BLE on both boards:
> authenticated pairing, history of 14.4 and 14.2 KB as MTU notifications without loss, a command over
> BLE delivered over LoRa). `release_check.py` did not pass: it requires the compatibility check against
> stock MeshCore (`meshcore_stock_check.py`) for this M9 ELF, which was last run
> for 0.3.0 and requires official MeshCore firmware on a second device — not performed.
> Separately, before the run: `bleprobe` M9 → Heltec 4 of 5 complete (one failure — the known “BLE connection
> failed” at the connection stage); `map tile` over USB — a 72 KB tile in parts, CRC correct; `radar web`
> over USB — 31–37 signals with names, actions are executed. After the radar is closed, the driver line
> `wifi:timeout when WiFi un-init` ends up inside the JSON reply over USB (this happened before too) —
> the app recognises the truncated reply and repeats the command.
> Then both boards were updated from the current tree (app changes + `e4eeda6` + community board support
> from another session; before that they ran other sessions' builds, M9 `B551C1…` #99 and Heltec `F99DFD…`
> #70): M9 — #100, ELF `410FE09BCEEAE64CA22340E30874A6224E11F3FEB2583F0B538ED5677461CB94`; Heltec —
> #71, ELF `044F4D49DF82689C12DDF77B079412153B294762473D79C1D64B540F178B6DE6`. Targeted: settings,
> history 64, 24 nodes, 5 games, the “Kazan” map with 1022 tiles and calibration preserved; the app
> commands respond; `radio_check.py` — delivery with ACK in both directions. A full run on this
> tree was not performed. The packages verified at 14:31 are kept as `artifacts/*-0.3.2-verified-1431`.
> On a phone (Nubia NX729J, Android 15) the app connected to the M9 over BLE with a PIN (MTU 255),
> the home screen and data were received; this was on build `B551C1…` without the app commands.
> The app (APK `0.3.2-app1`) was checked in an Android 16 emulator with real boards through
> the computer: the command layer (the same as for USB and BLE) with the M9 via `usb_tcp_bridge.py` — all
> sections with data, the map from SD tiles, radar, chess, saving settings, a direct message
> with a line break M9 → Heltec delivered (✓✓, one copy, text intact); the HTTP client with the Heltec
> via `web_usb_bridge.py`; a notification of a new message in the background and opening the chat from it;
> loss of connection returns to the connection screen. **Not checked on a phone:** USB OTG (CH340
> and CDC drivers, 921600 baud and holding the rate), Android BLE pairing with a PIN and joining the access
> point via `WifiNetworkSpecifier` — the emulator cannot do this. Visual checking on a
> real phone screen was not performed.

> **Direct message route** (1 October 2026): only the first attempt goes over the known
> path, the second and third go by flood; the “direct” path is used only if the node was
> heard within the last 30 min without repeaters and with an SNR margin of 5 dB over the SF threshold
> (otherwise flood straight away); after three failures the path is reset, as before. Each message
> stores the route, the number of repeaters and the attempt number (`route`, `hops`, `tries` in
> `messages` and history); they are shown in the M9 chat, on the Heltec OLED and in the web chat.
> Installed with targeted checks: M9 — #91, ELF `43ACA724AB2E1FECF4ED87B588ADEB9DD085D74732AF066315514FFB2118C050`;
> Heltec — #62, ELF `B8770D97EE56E0F58579BCA84F6E257F972A80F75AF341A2723A0A783FB29512`;
> a full run was not performed. Over the radio: (1) M9 → Heltec — direct, on the first attempt;
> (2) Heltec temporarily on 869.1 MHz — exactly three transmissions: direct, flood, flood, then
> “not confirmed”, path reset (255); (3) after returning to 868.731 — flood, the first reply
> did not reach the M9 (the Heltec transmitted it), delivered on the 2nd attempt, the “direct” path learned
> again; (4) Heltec → M9 and the next M9 → Heltec — direct, on the first attempt. The M9 chat screen
> and the Heltec OLED were reviewed in screenshots; on the web the captions were checked via the DOM in headless Chromium,
> no visual screenshot was obtained. Multi-hop delivery through a repeater was not checked.

> **Fallback flood for direct messages** (1 October 2026): with a known path the first
> two attempts go over it, the third by flood; if that one also gets no ACK, the path is reset
> and the next message goes by flood, and the reply brings a new route. Applies to chat
> and chess. Installed with targeted checks: M9 — #89, ELF `DF8E2DE52F4E4F9E41A578AA5ECF0073C52F15E672A7C41719A7E661E7B7B2A7`;
> Heltec — #60, ELF `5EF0D4B10D48EC14E9CA506FDF979BCA98E5003E3CD1C3628539D521A89E9FC5`.
> Checked (Heltec temporarily on 869.1 MHz): challenge frames — direct, direct, flood; the path
> M9 → Heltec reset (255); after returning, the automatic retry went by flood, the challenge was delivered, the path
> is “direct” again; `chess_check.py` on #89/#60 passed. Multi-hop delivery through a
> repeater (GAT) was not checked: the boards hear each other directly. Both contact
> tables are full (24 of 24, mostly repeaters): new nodes are not added.
> During the checks the M9 USB disappeared twice on the computer side without the board restarting.

> **0.3.2 + automatic retry of chess commands** (1 October 2026): an undelivered move
> is retried by itself — after 2, 5, 10, then every 15 min, immediately on receiving a packet
> from the opponent (no more often than once per 2 min), for 24 h; the move is tracked separately from the last
> command; the flag is saved (format `MMC1` v2, v1 is readable — checked on game 1AC0).
> Installed with targeted checks: M9 — ELF `553D59A02FD77A9B7DB13E4F6E16091E5216669A2A1F54FBD120CA74236BCC71`,
> Heltec — ELF `C2ED97FA6113EBCE71559B983FB9B1B058E89439DB5F6260332D6C1548BF28E0`; a full
> run was not performed. Over the radio (Heltec temporarily on 869.1 MHz, then returned to
> 868.731): (1) a move and a draw offer without ACK — the move was delivered on schedule
> 121 s after the frequency was restored, the offer 2 s after it (the first check
> found and confirmed a bug: the move retry overwrote the draw offer; fixed);
> (2) a Heltec advert — the move was delivered after 2 s instead of 92 s on schedule;
> (3) M9 reset (#87 → #88) with an undelivered move — delivered 67 s after the reset;
> (4) the Heltec was unplugged from USB and plugged in again (#56) — the pending M9 move got through by itself.
> The positions matched. `chess_check.py` on #88/#56 passed. One M9 flashing was interrupted
> by a USB disconnect (3 of 4 components written); after reconnecting the package was written
> completely and verified, settings, keys and games preserved. The text “retry in N min”
> on the web was not checked visually.

> **0.3.2 + chess in the web interface and notifications** (1 October 2026): a
> “Chess” section on the web page of both boards (list, challenging a contact, board by touch,
> promotion, draw, resignation, rematch, retry, deletion), `GET /api/chess`; notifications of
> the opponent's move: M9 — “…: Nf3, your move”, Heltec — a window on the OLED and the LED, web —
> a message, a counter in the tab and on the tile, optional sound, vibration. Installed
> with targeted checks: M9 — boot #85, ELF `658E6A23169616CF81D0F7CFD8F133283DFFFBEE1BC51079B022ECC38DF4A869`;
> Heltec — #53, ELF `5AECD5C7A586DA8B06276B8F3510A8D198A93B314DE1BD9205198E16029A4396`;
> a full run was not performed. Checked: the page in headless Chromium (390 and 1100 px)
> via `tools/web_usb_bridge.py` to the Heltec — over the radio with the M9, a challenge as white, notifications
> “MeshMesh M9 accepted the challenge — your move” and “MeshMesh M9: e5 — your move”, move e2–e4
> by touch, promotion bxa8=Q through the choice window, the M9's draw offer and acceptance
> by button, deletion by double press (on build #84/#52; afterwards only the CSS of
> the promotion window and the colour circle was fixed, captured from disk). The toast on the M9 and the window on the Heltec OLED
> were captured from the devices. `wifi_probe.py` (Heltec — access point, M9 — client, #84/#52):
> the page, refusal without a password and all APIs, including `/api/chess`. `chess_check.py` on
> #85/#53 passed. Game 1AC0 (a challenge from the M9 to the Heltec, created by the user) was preserved
> across reflashes. Not checked: the page on a phone over the device's Wi-Fi, vibration
> and sound on a phone.

> **0.3.2 + chess with contacts** (1 October 2026, after the CSI check commit):
> `src/Chess.cpp` (rules), `src/ChessNet.cpp` (games, `♟…` commands in MeshCore direct
> messages, LittleFS `/meshmesh/chess.bin`), `src/UiChess.inc` (M9 screen),
> USB `chess ...` on both boards; protocol — `docs/chess.md`. Installed with targeted checks via
> `flash.py`, a full run was not performed: M9 — boot #83, ELF
> `B4CA2A937B03CFF0B84848ECBF2D5C91C8586440D6B8B3AB8B84C38AFE9B8271`; Heltec — boot
> #51, ELF `620727E6092083D15065E2866C978CEA4EEEE0AFEA36A8469335DE3683FBE2A4`
> (radio settings and NVS preserved). Host: perft of six reference positions matched
> (up to 674,624 nodes), move notation, mate, stalemate, repetition, insufficient material;
> screens in `tools/ui_preview`. Over the radio M9 ↔ Heltec: (1) the Heltec on the previous firmware
> as a “text” client — the challenge from the M9 was delivered with ACK and shown as text, replies
> typed as ordinary messages: acceptance, moves; an illegal move and a wrong ply
> number were rejected, a repeated move ignored; the move Ng1–f3 was made with the M9 keys;
> (2) both boards on the new firmware — a challenge from the Heltec accepted on the M9 screen (board
> rotated to black), a game to mate (Qxf7#) with the same position on both boards;
> after an M9 reset (#82) the games were restored unchanged; a challenge from the M9 screen
> (choosing a contact and colour), a draw on the Heltec's offer, accepted with the D key;
> a rematch with the N key; a move while the Heltec was on another frequency — 3 attempts without ACK,
> “not delivered” after ~90 s, after the frequency was restored R delivered the move; resignation X×2;
> deleting finished games with DEL×2 on the board and in the list. Chess commands did not end up in the M9
> chat history. `tools/chess_check.py` (boots #83/#51): challenge, acceptance on
> screen, 7 plies to mate, a repeated and an illegal move sent as text ignored,
> no restarts. Test games were deleted from both boards; 8 chess texts in the
> Heltec chat history remain from the stage with the old firmware. With physical keys
> and against the stock MeshCore app it was not checked; the Heltec has no chess screen.

> **0.3.2 + online maps over Wi-Fi on the M9** (30 September 2026, after the web portal commit):
> Wi-Fi client (`src/Internet.cpp`: up to 5 networks in NVS `mm-wifi`, scanning, connecting,
> NTP), OpenStreetMap tiles over HTTPS with certificate verification (`include/RootCerts.h`),
> our own PNG decoder (`src/MapPng.cpp`, ROM miniz), a cache of downloaded tiles on SD
> in MMT1 format, zoom 3–18, the last view in NVS `mm-map`, position by IP
> (get.geojs.io, fallback ipapi.co) if there is no GPS and no saved view. The screen “Connect →
> Internet over Wi-Fi”: list of networks, password entry. Installed on the M9 with targeted checks via
> `flash.py` (without a full run): boot #78, ELF
> `F9EBE5B87BE4AA44DE745D14AE3319149CB0483C7D39EB3D0CFFD7E6322CD9CA`. The Heltec was built
> (the shared radar, portal and Wi-Fi probe were touched) but not reflashed; the client is not part of its
> build. Checked on the M9: the user chose a network and entered the password on the
> M9 keyboard; connection, NTP (`clock_source: NTP`); z14 tiles of central Moscow,
> which were not on SD, were downloaded and shown; after the client was turned off the same tiles
> are read from SD; after a reboot (#78) the M9 connected by itself and restored the view;
> `map locate` — centre by IP (Kazan, z12). Load: 24 pans at z17 in 100 s — 8 new
> tiles, 0 errors, internal heap 140–142 KB (222 KB without the client), no restarts,
> LoRa RX 5 → 10. The access point and the radar take Wi-Fi away from the client (pause); after
> they are turned off the client reconnects (radar: 3 s). The PNG decoder on the host matched
> Pillow pixel for pixel: 1/4/8-bit palette with tRNS, 8/16-bit grey, grey+alpha, RGB,
> RGBA, 256 and 512 px tiles, a real OSM tile; truncated and 300×300 PNGs are rejected.
> Full `finish_on_hardware.py` run on these packages (M9 — boot #80, ELF
> `F9EBE5B8…`; Heltec — boot #50, ELF `C539C748FD19E359…`): all 15
> hardware stages passed, from `flash-m9` to `heltec-ble`, including the Wi-Fi probe of the M9 as a client
> of the Heltec access point with the internet client's network saved. The `csi` stage in the first
> attempt failed because of a bug in the check: `heltec-ui` leaves the Heltec access point
> on, and `csi_check.py` turned it off only on the M9. After the fix the check was
> continued with `--resume` on the same boots: CSI in both directions, 48 frames/s.
> `release_check.py` did not pass for the same reason as before: there is no compatibility check against
> stock MeshCore on the new M9 ELF (it needs temporary flashing of the Heltec with official MeshCore).
> Not checked: long-term operation, network loss in the middle of a download, a full SD card, physical
> keys when entering a password with capitals and symbols (the user checked only their own
> network), coexistence with BLE on under load.

> **Experiment: heart rate and breathing via CSI in the “reflection” setup** (30 September 2026): M9 — beacon
> at 100 frames/s, Heltec — receiver next to it (30–50 cm), a raw IQ stream over USB
> (`csistream`, recordings `logs/csi-vitals-1.txt`, `logs/csi-vitals-empty.txt`, 0600);
> a person sat still 70 cm in front of the boards, not between them. Spectra of the principal
> component of the amplitudes of 52 subcarriers: peaks in the heart-rate range (60–96/min) and the “breathing” range
> (13–14/min) are present in an empty room too — heart rate and breathing frequencies cannot be
> determined in this setup. Only the power of the 0.1–0.5 Hz oscillations differs (normalised
> amplitudes): with a person present it is about 20 times higher than in an empty room. Heart rate and
> breathing by reflection need a 60 GHz radar (for example MR60BHA2).

> **0.3.2 + Solitaire** (30 September 2026, after the CSI commit): Klondike solitaire on the M9 —
> `src/Solitaire.cpp` (rules, undo, hint, saving), `src/UiSolitaire.inc`
> (screen), a menu tile. Installed on the M9 with targeted checks via `flash.py`: boot #71,
> ELF `816269D0F867B12337155CE597236FFFFB1752CBBE76213AF03A741EBDB51D6F`; the Heltec was not
> reflashed (the game is excluded from its build, its sources did not change).
> Checked on the M9 with USB keys: opening from the menu, dealing, taking and returning, 40 moves
> by hint with auto-move, undo, help, exit with saving; after a
> hardware reset (boot #72) the game was fully restored. The radio received packets during
> the game (RX 0 → 12), free memory about 240 KB. Device screenshots
> were reviewed. Host: 3000 games with random and hinted moves —
> 52 unique cards, save/load and undo exact, corrupted records rejected;
> `tools/ui_preview` — game screens in Russian and English. The user checked the game with the M9's physical keys:
> everything works. Note: a reset via `esptool --after hard-reset` on the CH340 once
> left the M9 unresponsive until an RTS pulse (the firmware then booted normally).

> **0.3.2 + Wi-Fi CSI** (30 September 2026, after the radar commit): the CSI motion sensor
> and a permanent Bluetooth controller. Installed with targeted checks via `flash.py` (without a full
> run): M9 — boot #66, ELF `53EF267106B42ED9191562AFF43A47EF91E505C9FFD11D4B1AC15EF08C5E2AD0`;
> Heltec — boot #44, ELF `060FCCD9791E283AE77F855CBFA0EEF277A955D55611313A3F0A84AA6106CFAA`.
> Checked: `csi_check.py` (`artifacts/csi-check.json`) — Heltec beacon → M9 receiver and
> M9 beacon → Heltec receiver, 49–50 frames/s on channel 1, CSI data changes, without
> receiver restarts; `ble_probe.py` in both directions — authenticated commands and
> BLE → LoRa → ACK (reports in the scratchpad, not in `artifacts/`); the Heltec with BLE off
> disappears from the M9 BLE radar and comes back after BLE is turned on; 6 cycles of opening/closing
> the radar with BLE off — no panics or reboots, CSI after the cycles and after
> turning BLE on/off does not “freeze”. Motion — an experiment with a person, boards on a table
> (−40 dBm): still 0.005–0.011, walking between the boards 0.013–0.039, individual sharp
> movements up to 0.25; the threshold was chosen from these data, the calibration and threshold were not
> verified by another walk. Found and fixed: ESP-NOW frames with MCS0 did not
> go out on the air (now 6 Mbit/s OFDM); the fixed beacon rate “froze”
> CSI on subsequent reception (it is reset on stop); deinitialising NimBLE right
> after stopping a scan caused an M9 panic (`logs/radar-close-panic.log`) — this
> bug was also present in the radar commit build when closing the radar with BLE off; after
> deinitialising and restarting the Bluetooth controller, CSI did not change until
> a reboot — the controller is no longer deinitialised. The full `finish_on_hardware.py`
> (now with a `csi` stage) was not run on this build. Later (~19:21) a parallel
> session reflashed the M9 with its own build (a copy of this tree + solitaire, ELF `844FC0ED5A4B0061…`,
> boot #68), then once more (ELF `B50021EA…`, boot #70); the results above refer
> to boot #66, the Heltec did not change.

> **0.3.2** (30 September 2026): a signal radar (Wi-Fi, Bluetooth, LoRa) with homing by
> RSSI; the M9 main menu — tiles three per row with scrolling, new “Radar” and “Modules”;
> Heltec — 9 screens. Installed on both boards via `finish_on_hardware.py`:
> M9 — boot #47, ELF `8CBE03A7720C6F7C3E3B6A8774E0758F77E8A353C1E584A14FA1B5769DAFAF14`;
> Heltec — boot #34, ELF `5EB1081EFE2A917F0B3C757365D2E6A7A6BA63F1FD2B3D0AEA1C782D9F46632E`.
> All hardware stages passed, including the new `radar_check.py` (`artifacts/radar-check.json`,
> real radio reception): the M9 found 10 Wi-Fi networks, 13 BLE devices (3 phones/watches) and
> a LoRa node; homing on the Heltec access point — 17 beacons/s, −26 dBm; homing on the Heltec BLE service
> — 11 adverts/s, about −35 dBm; turning on the access point took Wi-Fi away from the radar;
> the Heltec saw the M9 over LoRa directly and got a homing reading from a new M9 advert.
> The M9 BLE service was on all the time (Wi-Fi/BLE coexistence). One-off failure:
> the first BLE attempt M9 → Heltec — “BLE connection failed” after a successful scan
> (`logs/finish-heltec-ble-radar-build-first-attempt.log`), the `--resume` retry on the same
> boots passed, as in 0.3.1. The final `release_check.py` reconciliation again did not pass
> only because of the compatibility check against official MeshCore on the new M9 ELF.
>
> Found and fixed along the way: `scanNetworks()` in Arduino 2.0.17 does not zero
> `home_chan_dwell_time`, and the M9 driver rejected the scan (status 1 after 3 ms) —
> the scan is now started directly through ESP-IDF. `map_ui_check.py` twice got an
> incomplete screenshot at 921600 baud (CH340, no flow control; in isolation
> 20/20 screenshots were intact) — now there is one retry recorded in `capture_retries`; in the final
> run there were no retries. Limits: RSSI gives neither direction nor distance; phone BLE addresses
> change, the device count is approximate; homing while moving outdoors,
> range and device classification accuracy were not measured; radar screenshots
> on the device were reviewed only partially (M9, list and sweep).

> **0.3.1** (30 September 2026): reworked on-screen interface for the M9 and Heltec,
> phonetic Russian layout on the M9 (double space switches RU/EN, → for a capital,
> holding OK in a chat shows a cheat sheet; Sym symbols are not replaced by letters), the setting
> “Battery shows: percent/volts”, path reset and contact deletion,
> `reset_reason` in the status, fixed GPS reception on the Heltec V4 (the module transmits
> on GPIO39). Heltec: 8 screens, a menu on holding PRG, a new message window
> with the LED, screen blanking.
>
> Installed on both boards via `finish_on_hardware.py`: M9 — boot #34,
> ELF `CDA2CA78A537ED248E38153D89F00B5F133C81556CFF2504923EE0A6FA4948C4`; Heltec — boot #30, ELF `44C8DA471944B394590C599EABD55D785F763F1EDCA81391C520E999C6B2BB7F`.
> All hardware stages passed: flashing, clock, data preservation, M9 map and UI
> (layout, double space, cheat sheet, drafts, lock, LoRa while
> locked), radio exchange with ACK, M9 UI with sending and ACK, parallel operation of
> USB and radio, Heltec OLED (8 screens, an “OK” reply from the menu delivered over LoRa with ACK,
> the settings menu closed without changes, Wi-Fi/BLE, encryption test; screenshots from
> the screen reviewed), Wi-Fi and BLE on both boards. One-off failures with a successful
> `--resume` continuation on the same boots: no Heltec response over native USB
> after `heltec-ui` (without a reboot) and the first BLE attempt M9 → Heltec
> (`logs/finish-heltec-ble-first-attempt.log`).
>
> The final `release_check.py` reconciliation did not pass only because of the missing
> compatibility check against official MeshCore on the new M9 ELF
> (`meshcore-stock-check.json` refers to 0.3.0); it requires temporarily
> flashing the Heltec with official MeshCore.
>
> Heltec GPS (stock GNSS connector): NMEA is received with a correct
> checksum; no position was obtained — the module either sees no satellites or reports a date
> that disagrees with the trusted time, and such a position is not used. While
> the module was being connected, the Heltec on 0.3.0 once stopped responding over USB and
> rebooted. The layout was also checked with the `tools/ui_preview` host renderer.
> The results below refer to 0.3.0.

On 30 September 2026 the final packages were installed on the ThinkNode M9 and the
connected Heltec V4 with 2 MB PSRAM. The overall hardware verification is complete:
`artifacts/hardware-finish.json` — `passed`,
`artifacts/release-check.json` — `passed_hardware_suite`.
All checks of the installed pair refer to boot #23 on each board.
The `heltec_v4_r8` target was built, but the other hardware revision was not checked.

The ELF SHA-256 of the installed application were compared with the package manifests:

| Board | ELF SHA-256 |
| --- | --- |
| M9 | `6F78DBFF99181D1560EED15FBE76C9D32338C1CE56B0CF41AD989C6626E9C66C` |
| Heltec V4 | `AD74F6B254299F68EF92E287F3F626F2E3E7619D22EE3AB239EF1CC79FF0F747` |

## Confirmed on the devices

- Radio parameters: 868.731 MHz, BW 62.5 kHz, SF8, CR4/6, power setting
  10 dBm, our forwarding limit 3. The persistent MeshCore keys survived
  reinstallation and restart.
- Signed adverts, contact discovery, direct messages in both directions
  with a real ACK and one incoming copy. Independent exchange with official
  MeshCore 1.17.1 was checked on the final M9 ELF: adverts, repeated direct
  messages and the Public channel in both directions (`meshcore-stock-check.json`).
  After the reference check the Heltec was returned to MeshMesh 0.3.0.
- Production M9 UI: Russian input, backspace, sending and ACK, map,
  panning/zoom, map library, waiting-for-fresh-GPS mode, lock,
  holding OK to unlock, dimming and waking. The checks use
  USB key events; the user confirmed the physical buttons earlier.
- Heltec OLED: six pages, quick reply with ACK, Wi-Fi/BLE control.
  Real screenshots were reviewed; the web styling in a browser was not checked.
- The radio keeps working during the map, the lock and a slow USB download:
  ACK received in 1.54 seconds during a download lasting 13.51 seconds.
- Wi-Fi on both boards: real HTTP requests, the main page, refusal without
  authorisation, protected APIs. On the M9 — transfer of a binary tile and exact read
  back. BLE stayed on during the Wi-Fi STA check.
- BLE in both directions: pairing with encryption and authentication, selftest,
  status/config/history with fragmentation, a send command and the subsequent
  real LoRa ACK. The first attempt of the reverse connection to the Heltec was not
  established; a retry on the same boots, with Wi-Fi and BLE on both boards,
  passed. The initial failure was saved separately and noted in the final report.
- The original MM/1 keys, history, radio settings, compass calibration
  and SD were preserved. Kazan: 1022 tiles z12–14; detailed area: 218 tiles z15–16.
  Corrupted and interrupted downloads do not replace intact tiles; invalid settings
  are not applied partially. The UI/API show the last 64 messages.
- The M9 RTC keeps trusted time after a restart. The old GPS date of
  8 July does not replace it and is not treated as a fresh position. The GPS outputs NMEA;
  the IMU and magnetometer output samples. Both boards pass the
  cryptography, UTF-8 and corrupted-packet rejection checks.

Two bugs in the verification tools were fixed: the Heltec quick-reply check
takes into account the own identifiers of incoming MeshCore messages, and the BLE check
reads the real advertised name from the API. The verified stages were continued without
restarting the devices; the causes and original logs are kept in the receipt.

## Web interface in the style of the M9 screen (after 0.3.2)

The Wi-Fi page (`web/index.html`) was redone to match the palette, icons and sections
of the M9 screen: a main menu of nine tiles, a status bar, chats with read
marks and delivery statuses, nodes with a card (write, on the map, path reset,
deletion), a map with node markers, own position, azimuth and scale, a list of
maps, navigation, connections, radar (signals, homing, CSI), modules, radio
and screen settings, key hints and Solitaire (the game runs in the browser).
New APIs: `/api/connections`, `/api/radar` (holds the radar while the page is
open; 10 s after it is closed the radar is released unless it is open on
the screen) and the commands `resetpath`/`forget NODE_ID`.

- Headless Chromium on an API mock-up with real device data: screenshots of all
  sections at widths 390 and 1280 px, M9 and Heltec variants, no JavaScript errors.
- `tools/check_web_chat.cjs` and `tools/check_web_codec.cjs` pass.
- Installed on both boards via `tools/flash.py` (M9 boot 76, Heltec 49).
  `tools/wifi_probe.py`: the Heltec received the whole page over Wi-Fi (121,760 bytes),
  checked refusal without a password, all APIs including the new ones, and tile write/read.
  Reverse run (Heltec — access point, M9 — client): the page and all APIs
  passed; there are no maps on the Heltec, as it has no SD. The Heltec on-screen radar opens
  and closes as before.
- The M9 on-screen radar opens and closes as before; invalid IDs in the new
  commands are rejected.

Not checked: the page on a real phone, controlling the radar and turning off
Wi-Fi from the browser on the device (done only on the mock-up), the homing sound in
the browser. While the access point is open, the radar does not scan Wi-Fi networks, and the CSI
receiver does not work (the beacon does). The web shows names of networks and BLE devices, like
the screen; addresses are not transmitted. The full `finish_on_hardware.py` run was not performed.

## Community boards (1 October 2026)

Targets were added for ten boards we have no access to ([boards.md](boards.md)). Checked
on the computer: building all 13 targets and packaging the new ones; identical M9 machine code
(and equivalence for the Heltec V4) after moving shared code to the board description; booting
the ESP32 images of the T-Beam and T-LoRa in Espressif QEMU to `READY` with responses to USB commands and
creation of LittleFS; the web page for the statuses of all boards (Node); Android — tests and build.
Nothing was run on the community boards. The M9 and Heltec V4 with these changes
were updated by the Android app session (M9 #100, Heltec #71, targeted checks);
a full hardware run on them was not performed.

## GAT562 30S, nRF52840 (1 October 2026)

The nRF52 port was installed and checked on the connected board — details in
[gat562.md](gat562.md#verified-october-1-2026). In short: UF2 installation and updates via DFU
with a matching build hash and the storage preserved; exchange with the M9 (adverts, direct messages
in both directions with ACK and one copy); BLE pairing with a Mac and long commands/replies; BLE and
LoRa radar; the display, joystick, buzzer and a chess game with the M9 confirmed by the owner; the Android
app in the emulator with the board through the USB bridge (sections, sending with ✓✓). The board has no GPS module;
the app on a real phone with this board and the server modes from the side of the official
MeshCore app were not checked. The M9, Heltec V4, Heltec V3 and T-Deck builds
with the shared changes passed; 0.3.4 was not installed on the M9 and Heltec.

GAT562, app 0.3.6 (2 October): the owner connected to the board over Bluetooth from a phone;
the cause of the first error “no MeshMesh BLE service” was the Android service cache from the earlier pairing
with MeshCore; app 0.3.6-app2 clears it by itself.

GAT562, 0.3.6 (2 October): the GPS module is not fitted on our board — the manufacturer's schematic,
a check of the lines with pull-ups and an inspection of the case by the owner ([gat562.md](gat562.md)).

GAT562, 0.3.5 (2 October): fixed the hang on the splash screen with GPS off (details in
[gat562.md](gat562.md#fixed-in-035-hang-on-the-splash-screen)); restarts in
both GPS states and a mode change were checked on the board, data were preserved.

## Limits of the result

The user checks the separate MeshCore device on their own.
A fresh GPS position under open sky, compass accuracy and orientation, LoRa
range and forwarding through a third repeater were not checked. The web interface
was reviewed in headless Chromium, but not on a phone.
Our BLE does not implement the official MeshCore companion API; a macOS connection
with an old BLE keychain was not rechecked. Satellite maps, address
search, routing, voice and OTA are not available yet.

Migration, discovery and protocol limitations:
[meshcore-migration.md](meshcore-migration.md).
Archive of results for the previous version: [verification-0.2.md](../verification-0.2.md).
