<div align="center">

------- 🇮🇹 **[Readme in Italiano][readme-it-url]** 🇮🇹 --------

<hr />
</div>

<div align="center">
<h2>FreeClock ESP32</h2>

[![PlatformIO](https://img.shields.io/badge/PlatformIO-FF7F00?logo=platformio&logoColor=white)](#)
[![ESP32](https://img.shields.io/badge/ESP32-E7352C?logo=espressif&logoColor=white)](#)
[![Arduino](https://img.shields.io/badge/Arduino-00878F?logo=arduino&logoColor=white)](#)
[![BLE](https://img.shields.io/badge/BLE-0082FC?logo=bluetooth&logoColor=white)](#)

<a href="https://github.com/Matese-Makers/FreeClock">
<img alt="Progetto FreeClock" src="./gh-assets/FreeClock_project.png" width="200">
</a>

<p><em>This software is part of the <a href="https://github.com/Matese-Makers/FreeClock"><strong>FreeClock</strong></a> project — an open source smart clock that's easy to assemble, with a 3D-printable case and a mobile app for management. Build your own and join the project!</em></p>

</div>

## 💡 Overview

FreeClock ESP32 is the firmware that powers the **FreeClock** smart LED matrix clock.\
It runs on an ESP32 microcontroller and manages an LED matrix display with multiple information modules, configurable via **Bluetooth Low Energy (BLE)** through the companion mobile app.

### 📺 Display Modules

Each module can be independently enabled/disabled and has its own auto-scroll toggle:

- ⏰ **Clock** — time display with 24h/12h format, AM/PM indicator, flashing seconds separator
- 📅 **Calendar** — date and day of the week
- 🌦️ **Weather** — real-time data from OpenWeatherMap (city, conditions, humidity, wind, pressure, min/max temp)
- 📰 **News** — latest headlines from NewsAPI
- 🏷️ **Brand** — custom scrolling text message
- 💬 **Daily Quote** — quote of the day from configurable API
- 🧩 **Daily Quiz** — riddle with timed answer reveal
- 🎵 **Jukebox** — 28 built-in melodies playable via buzzer with text overlay on display

### 🔗 BLE Configuration

Full device configuration via Bluetooth Low Energy with the companion mobile app:

- 📡 BLE GATT server with 11 characteristics
- 🔐 6-digit PIN security (randomly generated, shown on LED display)
- 🤝 Bonding support (paired devices skip PIN after first connection)
- 🔒 Encrypted characteristics for WiFi and security settings
- 📖 JSON-based read/write protocol with partial update support
- 🔔 Real-time status notifications (WiFi, IP, firmware version)
- 📶 WiFi network scanning directly from the app

### 📶 WiFi & Connectivity

- 🌐 WiFi Station mode with automatic reconnection
- 🕐 NTP time synchronization (pool.ntp.org, time.cloudflare.com, time.google.com)
- 🌍 POSIX timezone support with daylight saving time
- 🔄 Configurable API data refresh interval (default: 15 min)

### 🔄 OTA Updates

- 📥 Over-the-Air firmware updates triggered via BLE
- ✅ Automatic version check against update server
- 📺 Update progress displayed on LED matrix

### 🖥️ Display Settings

- 💡 Brightness control (0–15 levels)
- ⚡ Scroll speed (10–100 ms per frame)
- ⏱️ Auto-scroll interval between modules (1–10 min)
- 🌙 Display scheduling with on/off times (night mode)

### 🔊 Sound & Interaction

- 🎵 Passive buzzer with 28 built-in melodies
- 🔔 Sound effects for WiFi connection, quiz, and startup
- 🔘 Physical button: short press to cycle modules, long press (5s) to show BLE PIN

### 🌍 Multi-language Support

- 🇮🇹 Italian (default)
- 🇬🇧 English
- 🔄 Language-aware display strings for weather, time, and UI

### ⚙️ Tech Stack

- 🔧 **PlatformIO** with Arduino framework
- 📡 **ESP32** (NodeMCU-32S / ESP32-DevKitC)
- 📺 `MD_Parola` v3.6+ — LED matrix display control (MAX7219)
- 📡 `NimBLE-Arduino` v2.1+ — Bluetooth Low Energy stack
- 📦 `ArduinoJson` v7 — JSON serialization/deserialization
- 🕐 `Time` v1.6+ — time/date management
- 💾 **SPIFFS** — persistent settings storage

## 🚀 Getting Started

### Prerequisites

- **PlatformIO** (CLI or VS Code extension)
- **ESP32 board** (NodeMCU-32S or ESP32-DevKitC)
- **MAX7219 LED matrix** (4 units, FC-16 type)
- **Passive buzzer** (for sound features and melodies)
- **Push button** (for manual interaction)

### Hardware Wiring

| Component | Pin | ESP32 Pin |
|-----------|-----|-----------|
| LED Matrix VCC | + | 5V |
| LED Matrix GND | − | GND |
| LED Matrix DIN | DIN | GPIO23 |
| LED Matrix CS | CS | GPIO21 |
| LED Matrix CLK | CLK | GPIO18 |
| Buzzer | + | GPIO5 |
| Buzzer | − | GND |
| Button | Terminal 1 | GPIO26 |
| Button | Terminal 2 | GND |

### Installation

1. **Clone the repository:**

   ```bash
   git clone https://github.com/luigirossidev/freeclock-esp32.git
   cd freeclock-esp32
   ```

2. **Open the project in VS Code** with the PlatformIO extension installed. The project will be automatically recognized.

3. **Select the target environment:** in the PlatformIO toolbar at the bottom of VS Code, click on the environment selector and choose `nodemcu-32s` or `esp32dev` depending on your board.

4. **Build:** click the **✓ (Build)** button in the PlatformIO toolbar to compile the firmware.

5. **Upload firmware:** connect the ESP32 via USB and click the **→ (Upload)** button in the PlatformIO toolbar.

6. **Serial monitor (debug):** click the **Monitor** button in the PlatformIO toolbar to open the serial output.

> **Note:** if the ESP32 board already has other firmware installed, it is recommended to erase the flash memory before uploading FreeClock. In PlatformIO, click on the PlatformIO icon in the sidebar, expand your environment, and under **Platform** click **Erase Flash**.

### First Boot

1. The device starts and displays the **BLE PIN** on the LED matrix
2. Open the **FreeClock Mobile** app and start the pairing wizard
3. Enter the 6-digit PIN shown on the display
4. Configure WiFi, timezone, and modules through the app
5. The clock syncs time via NTP and starts displaying information

## 🎵 Built-in Melodies

The Jukebox module includes 28 melodies:

Baby Elephant Walk, Brahms Lullaby, Doom E1M1, Fur Elise, Game of Thrones, Happy Birthday, Harry Potter, Imperial March, Keyboard Cat, Merry Christmas, Minuet in G, Never Gonna Give You Up, Nokia Ringtone, Ode to Joy, Pac-Man, Pink Panther, Silent Night, Star Trek, Star Wars, Super Mario Bros, Take On Me, Tetris Theme, The Godfather, Zelda Lullaby, Zelda Theme, Rose Rosse, The Flintstones, Beverly Hills Cop.

## 📱 Companion App

Configure and manage your FreeClock with the **FreeClock Mobile** app:

<a href="https://play.google.com/store/apps/details?id=net.luigirossi.freeclock">
  <img alt="Get it on Google Play" src="https://upload.wikimedia.org/wikipedia/commons/7/78/Google_Play_Store_badge_EN.svg" height="50">
</a>
&nbsp;&nbsp;
<a href="https://apps.apple.com/app/id6780427119">
  <img alt="Download on the App Store" src="https://upload.wikimedia.org/wikipedia/commons/3/3c/Download_on_the_App_Store_Badge.svg" height="50">
</a>

Source code: [freeclock-mobile](https://github.com/luigirossidev/freeclock-mobile)

## 🤝 Contributing

Contributions are welcome! Here's how you can help:

1. **Fork** the repository
2. **Create** a branch for your feature (`git checkout -b feature/my-feature`)
3. **Commit** your changes (`git commit -m 'Add my feature'`)
4. **Push** the branch (`git push origin feature/my-feature`)
5. **Open** a Pull Request

Make sure the code follows the existing project style and that all features are working properly before submitting a PR.

To report bugs or request new features, [open an issue](https://github.com/luigirossidev/freeclock-esp32/issues).

## 📄 License

This project is released under the **GNU Affero General Public License v3.0 (AGPL-3.0)**.

This means you are free to use, modify, and distribute this software, provided that:
- Any modified version made available over a network must be released under the same license
- The source code must be made available to users who interact with the software over a network

For the full license text, see the [LICENSE](LICENSE) file.

## 🙏 Acknowledgments

This project would not have been possible without the amazing open source libraries and their authors:

- **[Marco Colli (MajicDesigns)](https://github.com/MajicDesigns)** — for [MD_Parola](https://github.com/MajicDesigns/MD_Parola), the exceptional LED matrix display library that is the heart of FreeClock's display system
- **[h2zero](https://github.com/h2zero)** — for [NimBLE-Arduino](https://github.com/h2zero/NimBLE-Arduino), a lightweight and efficient BLE stack for ESP32
- **[Benoît Blanchon](https://github.com/bblanchon)** — for [ArduinoJson](https://github.com/bblanchon/ArduinoJson), the go-to JSON library for embedded systems
- **[Paul Stoffregen](https://github.com/PaulStoffregen)** — for the [Time](https://github.com/PaulStoffregen/Time) library for time/date management
- **[Daniel Eichhorn (squix78)](https://github.com/squix78)** — for [JsonStreamingParser](https://github.com/squix78/json-streaming-parser), lightweight JSON streaming for constrained devices

<!--URL for Links-->
[readme-en-url]: README.md
[readme-it-url]: README.it.md
