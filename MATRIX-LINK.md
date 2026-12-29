# K0 Matrix Link (v1, experimental)

Two independently useful clocks, paired on Wi-Fi:

- **JWS / ESP8266:** `Kouzeru/k0-matrix-solutions-jws`, default HUB15, 128×16, 8-bit grayscale framebuffer.
- **HUB / ESP32:** `kouzerumatsukite/led_matrix_waktu_shalat_hub15e`, default HUB75 I²S DMA, 128×64, RGB565 framebuffer.

## Setup

1. Copy `matrix_link_config.example.h` to **`matrix_link_config.h`** on both local checkouts. Choose the same randomly generated, private key (at least 16 characters). The actual config is ignored by Git; do not add it to a public repository. A build without a key discovers other unpaired displays but cannot send/receive authenticated clock, control, or frame traffic.
2. Connect both to the same Wi-Fi network using their existing STA configuration. They automatically discover an opposite-role device by UDP LAN/AP broadcast on port 41415 and authenticate a fresh challenge. No fixed IP or internet service needed. Discovery and reconnect are autonomous after the one-time shared key setup. Router client isolation may block direct traffic.
3. Optional no-router fallback: configure `MATRIX_LINK_DIRECT_SSID` and `MATRIX_LINK_DIRECT_PASSWORD` **on the ESP32 build** with the JWS device's existing AP name and WPA password. ESP32 tries the AP after a disconnected interval, without saving these credentials to its router configuration. This requires physical validation; don't invent credentials for someone else's AP. ESP32 moves its own AP to 192.168.5.1 when fallback is configured so its default AP subnet doesn't collide with JWS.
4. Open the local peer-control page: JWS at `http://<JWS-IP>/matrix-link`, HUB at `http://<HUB-IP>:8080/matrix-link`. Browser login: name `matrix`, password the shared key. Use only on a trusted LAN or the local protected AP; HTTP Basic Auth is not encrypted, do not forward these ports to the Internet. No-key discovery status is visible but writes require a key. The UI can mirror either direction and send peer brightness/three logical button events (OK/mode, up/brighter, down/dimmer).
5. Both continue normal local display/clock behaviour when a peer is unavailable. Mirroring times out after 1.5s without a completed frame, and the pairing session times out after 7.5s. If both ask to mirror at once, JWS is the source, HUB the receiver, avoiding feedback.

## Clock and prayer data

Time is exchanged as **displayed civil date + seconds of day + milliseconds**, rather than raw `time_t`: the legacy projects use different NTP/local-time conventions. Only authenticated valid dates from 2023–2099 are accepted. NTP-quality beats RTC-quality; at equal quality JWS is preferred. A peer correction uses a separate in-RAM holdover anchor, not a battery RTC write or a false NTP success; actual NTP/manual setting supersedes holdover. No local date-edit interruption on HUB. This is approximate clock sync (no RTT compensation), not a high-precision time service.

JWS is authoritative for the eight current-day effective prayer times (including local offsets). HUB consumes them on matching civil date; stale, invalid, unordered or missing schedules fall back to its own offline table. It does not copy Wi-Fi secrets, EEPROM, calibration, prayer alarms, or arbitrary settings. JWS's existing prayer schedule and alarm policy remains authoritative; native offline operation is preserved.

## Wire format and memory

`matrix_link_wire.h` documents explicit little-endian fields. UDP datagrams are at most 1,014 bytes: 38-byte header, up to 960 bytes payload, 16-byte HMAC-SHA256 tag (standard platform crypto; host uses OpenSSL). Fresh boot nonces and a challenge-response exchange establish each directional session; post-handshake packet sequence numbers reject replays. Control commands additionally have a stable command ID and a short acknowledgment/retry window; duplicate retries do not repeat the action. The UI reports pending, acknowledged, or unconfirmed delivery (acknowledged means the peer received the command, not that its physical display was measured). Nonce and destination binding stop captured packets from being accepted after a reboot. Authentication provides integrity, **not confidentiality**. No remote flashing/reset endpoints were added.

Frames are self-contained keyframes, divided into complete native scanline strips: grayscale or explicit LE RGB565. Tiny byte-RLE is used only if smaller; otherwise raw. Receiver assembles into a bounded native-size stage, letterboxes with nearest sampling and displays only a complete ordered frame. No temporal reference chains; loss discards an incomplete frame, next keyframe recovers. One bounded heap allocation per active direction, reused, released at disconnect/stop; no per-frame allocations by the Matrix Link frame engine (the Arduino network stack can allocate datagram buffers). Frame allocations are refused if free heap would fall below a reserve. Sender captures its native image once per frame; never relays a received mirror. On ESP8266 each native staging/snapshot is 2,048 B; on ESP32 16,384 B. Fixed packet and decode scratch together ~2 KiB; runtime UDP/network overhead varies. Rate is best-effort up to ~8.3 fps (120ms frame period), max four strip datagrams per send pass, not a measured device FPS. RLE follows a simple shared protocol, deliberately independent of either project's existing RG88/QOI decoder.

JWS web-streaming safety: default HUB15 is GFXcanvas8, not RG88. Its outgoing encoder uses the actual canvas stride; incoming two-channel data decodes to independent lazy RG88 state and projects to the single-byte framebuffer. This prevents the prior 2x read/write beyond the native canvas. The existing streaming interfaces otherwise retain their wire format.

## Verification

Run `sh tests/matrix-link/run.sh` on Linux with g++, ASan/UBSan and OpenSSL development headers. Includes framing bounds, date and sequence wrap, 30,000 codec cases, mock Wi-Fi/UDP authenticated discovery/state/control, both screen directions, packet loss, replay/tamper, reconnect/reboot and no-key discovery. Mock networking is not hardware, throughput or real RF validation. Verify actual target builds and two powered displays before deployment.

Target build recipe: Arduino CLI 1.1.1; ESP8266 D1 mini core 3.1.2, Adafruit GFX 1.11.11, ESPAsyncTCP 1.2.4, ESP Async WebServer 3.7.7, ElegantOTA 3.1.7 (async build flag); ESP32 generic classic core 3.0.7, Adafruit GFX 1.12.4, HUB75 DMA 3.0.12. See the new Matrix Link GitHub workflow. The CI key is a compile-only fixture; no test firmware is published.

JWS additional host regression: `python3 tests/matrix-link/web_buffer.py` compiles the actual RG88 encoder/decoder and checks 128 grayscale-vs-RG88 equivalents and fragmented roundtrips under ASan/UBSan.


## Private device credentials (migration)

Prior public sketches contained example/hardcoded credentials. They are no longer
compiled from the tracked source in these draft branches. Use the ignored
`matrix_link_config.h` file for `MATRIX_DEVICE_STA_SSID` and
`MATRIX_DEVICE_STA_PASSWORD` if you do not want to reuse saved STA credentials.
Set `MATRIX_DEVICE_AP_PASSWORD` (8–63 characters) to enable the device's
WPA-protected AP. Leaving it blank disables that AP instead of exposing an open
network. If the JWS AP is the ESP32 fallback, configure both the JWS AP password
and the matching direct fallback SSID/password in the ESP32 local config.
Set `MATRIX_DEVICE_OTA_PASSWORD` (at least 12 characters) to enable OTA; without
it OTA is disabled instead of accepting unauthenticated updates. JWS ElegantOTA
uses username `matrix` and the private OTA password. Existing Git history is not
rewritten; rotate any previous passwords that are still active.
