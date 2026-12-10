<div align="center">

------- 🇬🇧 **[Readme in English][readme-en-url]** 🇬🇧 --------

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

<p><em>Questo software fa parte del progetto <a href="https://github.com/Matese-Makers/FreeClock"><strong>FreeClock</strong></a> — un orologio smart open source facile da assemblare, con un guscio stampabile in 3D e un'app mobile per la gestione. Costruiscilo anche tu ed entra a far parte del progetto!</em></p>


</div>

## 💡 Panoramica

FreeClock ESP32 è il firmware che alimenta l'orologio smart **FreeClock** con matrice LED.\
Gira su un microcontrollore ESP32 e gestisce un display a matrice LED con molteplici moduli informativi, configurabili via **Bluetooth Low Energy (BLE)** tramite l'app mobile companion.

### 📺 Moduli Display

Ogni modulo può essere abilitato/disabilitato indipendentemente e dispone di auto-scroll individuale:

- ⏰ **Orologio** — visualizzazione ora in formato 24h/12h, indicatore AM/PM, separatore secondi lampeggiante
- 📅 **Calendario** — data e giorno della settimana
- 🌦️ **Meteo** — dati in tempo reale da OpenWeatherMap (città, condizioni, umidità, vento, pressione, temp. min/max)
- 📰 **Notizie** — ultime notizie da NewsAPI
- 🏷️ **Brand** — messaggio personalizzato scorrevole
- 💬 **Citazione del Giorno** — citazione giornaliera da API configurabile
- 🧩 **Quiz del Giorno** — indovinello con rivelazione risposta a orario programmato
- 🎵 **Jukebox** — 28 melodie integrate riproducibili tramite buzzer con testo sovrapposto sul display

### 🔗 Configurazione BLE

Configurazione completa del dispositivo via Bluetooth Low Energy con l'app mobile companion:

- 📡 Server BLE GATT con 11 caratteristiche
- 🔐 Sicurezza con PIN a 6 cifre (generato casualmente, mostrato sul display LED)
- 🤝 Supporto bonding (i dispositivi associati saltano il PIN dopo la prima connessione)
- 🔒 Caratteristiche crittografate per impostazioni WiFi e sicurezza
- 📖 Protocollo JSON read/write con supporto aggiornamenti parziali
- 🔔 Notifiche di stato in tempo reale (WiFi, IP, versione firmware)
- 📶 Scansione reti WiFi direttamente dall'app

### 📶 WiFi & Connettività

- 🌐 WiFi in modalità Station con riconnessione automatica
- 🕐 Sincronizzazione ora via NTP (pool.ntp.org, time.cloudflare.com, time.google.com)
- 🌍 Supporto timezone POSIX con ora legale
- 🔄 Intervallo di aggiornamento dati API configurabile (default: 15 min)

### 🔄 Aggiornamenti OTA

- 📥 Aggiornamenti firmware Over-the-Air attivabili via BLE
- ✅ Controllo automatico versione dal server di aggiornamento
- 📺 Progresso aggiornamento visualizzato sulla matrice LED

### 🖥️ Impostazioni Display

- 💡 Controllo luminosità (0–15 livelli)
- ⚡ Velocità di scorrimento (10–100 ms per frame)
- ⏱️ Intervallo auto-scroll tra i moduli (1–10 min)
- 🌙 Programmazione display con orari accensione/spegnimento (modalità notturna)

### 🔊 Suono & Interazione

- 🎵 Buzzer passivo con 28 melodie integrate
- 🔔 Effetti sonori per connessione WiFi, quiz e avvio
- 🔘 Pulsante fisico: pressione breve per cambiare modulo, pressione lunga (5s) per mostrare il PIN BLE

### 🌍 Supporto Multi-lingua

- 🇮🇹 Italiano (predefinito)
- 🇬🇧 Inglese
- 🔄 Stringhe display localizzate per meteo, ora e interfaccia

### ⚙️ Stack Tecnologico

- 🔧 **PlatformIO** con framework Arduino
- 📡 **ESP32** (NodeMCU-32S / ESP32-DevKitC)
- 📺 `MD_Parola` v3.6+ — controllo display a matrice LED (MAX7219)
- 📡 `NimBLE-Arduino` v2.1+ — stack Bluetooth Low Energy
- 📦 `ArduinoJson` v7 — serializzazione/deserializzazione JSON
- 🕐 `Time` v1.6+ — gestione data/ora
- 💾 **SPIFFS** — archiviazione persistente impostazioni

## 🚀 Per Iniziare

### Prerequisiti

- **PlatformIO** (CLI o estensione VS Code)
- **Scheda ESP32** (NodeMCU-32S o ESP32-DevKitC)
- **Matrice LED MAX7219** (4 unità, tipo FC-16)
- **Buzzer passivo** (per le funzioni audio e le melodie)
- **Pulsante** (per l'interazione manuale)

### Cablaggio Hardware

| Componente | Pin | Pin ESP32 |
|-----------|-----|-----------|
| Matrice LED VCC | + | 5V |
| Matrice LED GND | − | GND |
| Matrice LED DIN | DIN | GPIO23 |
| Matrice LED CS | CS | GPIO21 |
| Matrice LED CLK | CLK | GPIO18 |
| Buzzer | + | GPIO5 |
| Buzzer | − | GND |
| Pulsante | Terminale 1 | GPIO26 |
| Pulsante | Terminale 2 | GND |

### Installazione

1. **Clona il repository:**

   ```bash
   git clone https://github.com/luigirossidev/freeclock-esp32.git
   cd freeclock-esp32
   ```

2. **Apri il progetto in VS Code** con l'estensione PlatformIO installata. Il progetto verrà riconosciuto automaticamente.

3. **Seleziona l'ambiente target:** nella toolbar di PlatformIO in basso in VS Code, clicca sul selettore ambiente e scegli `nodemcu-32s` o `esp32dev` in base alla tua scheda.

4. **Compila:** clicca il pulsante **✓ (Build)** nella toolbar di PlatformIO per compilare il firmware.

5. **Carica il firmware:** collega l'ESP32 via USB e clicca il pulsante **→ (Upload)** nella toolbar di PlatformIO.

6. **Monitor seriale (debug):** clicca il pulsante **Monitor** nella toolbar di PlatformIO per aprire l'output seriale.

> **Nota:** se sulla scheda ESP32 è già presente un altro firmware, si consiglia di cancellare la memoria flash prima di caricare FreeClock. In PlatformIO, clicca sull'icona PlatformIO nella sidebar, espandi il tuo ambiente e sotto **Platform** clicca **Erase Flash**.

### Primo Avvio

1. Il dispositivo si avvia e mostra il **PIN BLE** sulla matrice LED
2. Apri l'app **FreeClock Mobile** e avvia la procedura guidata di associazione
3. Inserisci il PIN a 6 cifre mostrato sul display
4. Configura WiFi, fuso orario e moduli tramite l'app
5. L'orologio sincronizza l'ora via NTP e inizia a visualizzare le informazioni

## 🎵 Melodie Integrate

Il modulo Jukebox include 28 melodie:

Baby Elephant Walk, Brahms Lullaby, Doom E1M1, Fur Elise, Game of Thrones, Happy Birthday, Harry Potter, Imperial March, Keyboard Cat, Merry Christmas, Minuet in G, Never Gonna Give You Up, Nokia Ringtone, Ode to Joy, Pac-Man, Pink Panther, Silent Night, Star Trek, Star Wars, Super Mario Bros, Take On Me, Tetris Theme, The Godfather, Zelda Lullaby, Zelda Theme, Rose Rosse, The Flintstones, Beverly Hills Cop.

## 📱 App Companion

Configura e gestisci il tuo FreeClock con l'app **FreeClock Mobile**:

<a href="https://play.google.com/store/apps/details?id=net.luigirossi.freeclock">
  <img alt="Scaricala su Google Play" src="https://upload.wikimedia.org/wikipedia/commons/7/78/Google_Play_Store_badge_EN.svg" height="50">
</a>
&nbsp;&nbsp;
<a href="https://apps.apple.com/app/id6780427119">
  <img alt="Scaricala su App Store" src="https://upload.wikimedia.org/wikipedia/commons/3/3c/Download_on_the_App_Store_Badge.svg" height="50">
</a>

Codice sorgente: [freeclock-mobile](https://github.com/luigirossidev/freeclock-mobile)

## 🤝 Contribuire

I contributi sono benvenuti! Ecco come puoi aiutare:

1. **Fai un fork** del repository
2. **Crea** un branch per la tua feature (`git checkout -b feature/la-mia-feature`)
3. **Committa** le tue modifiche (`git commit -m 'Aggiunta la mia feature'`)
4. **Pusha** il branch (`git push origin feature/la-mia-feature`)
5. **Apri** una Pull Request

Assicurati che il codice segua lo stile del progetto esistente e che tutte le funzionalità siano correttamente funzionanti prima di inviare una PR.

Per segnalare bug o richiedere nuove funzionalità, [apri una issue](https://github.com/luigirossidev/freeclock-esp32/issues).

## 📄 Licenza

Questo progetto è rilasciato sotto la **GNU Affero General Public License v3.0 (AGPL-3.0)**.

Ciò significa che sei libero di usare, modificare e distribuire questo software, a condizione che:
- Qualsiasi versione modificata resa disponibile tramite una rete sia rilasciata sotto la stessa licenza
- Il codice sorgente sia reso disponibile agli utenti che interagiscono con il software tramite una rete

Per il testo completo della licenza, consulta il file [LICENSE](LICENSE).

## 🙏 Ringraziamenti

Questo progetto non sarebbe stato possibile senza le fantastiche librerie open source e i loro autori:

- **[Marco Colli (MajicDesigns)](https://github.com/MajicDesigns)** — per [MD_Parola](https://github.com/MajicDesigns/MD_Parola), l'eccezionale libreria per display a matrice LED che è il cuore del sistema di visualizzazione di FreeClock
- **[h2zero](https://github.com/h2zero)** — per [NimBLE-Arduino](https://github.com/h2zero/NimBLE-Arduino), uno stack BLE leggero ed efficiente per ESP32
- **[Benoît Blanchon](https://github.com/bblanchon)** — per [ArduinoJson](https://github.com/bblanchon/ArduinoJson), la libreria JSON di riferimento per i sistemi embedded
- **[Paul Stoffregen](https://github.com/PaulStoffregen)** — per la libreria [Time](https://github.com/PaulStoffregen/Time) per la gestione di data e ora
- **[Daniel Eichhorn (squix78)](https://github.com/squix78)** — per [JsonStreamingParser](https://github.com/squix78/json-streaming-parser), parsing JSON in streaming per dispositivi con risorse limitate

<!--URL for Links-->
[readme-en-url]: README.md
[readme-it-url]: README.it.md
