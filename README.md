<p align="center">
  <img src="https://readme-typing-svg.demolab.com?font=JetBrains+Mono&weight=600&size=24&pause=1000&color=38BDF8&center=true&vCenter=true&width=600&lines=Smart+Parking+System+IoT;Arduino+UNO+%2B+NodeMCU+ESP8266+%2B+Blynk" alt="Typing SVG" />
</p>

<p align="center">
  <img src="https://capsule-render.vercel.app/api?type=waving&color=0f172a&height=120&section=header" alt="Header Wave"/>
</p>

An IoT smart parking prototype built with **Arduino UNO**, **NodeMCU ESP8266**, and **Blynk**. Arduino UNO handles local sensors, servo gate, LEDs, and buzzer so the physical gate still works even without internet, while ESP8266 forwards telemetry to Blynk and buffers data in RAM when offline.

---

### Project Structure

* `parkirardu/parkirardu.ino` — Local controller on Arduino UNO (ultrasonic entry/exit sensors, SG90 servo gate, NTC temperature reading, slot LEDs, buzzer, and UART serial output to ESP8266).
* `parkiresp/parkiresp.ino` — Wi-Fi & Blynk bridge on NodeMCU ESP8266 with offline RAM buffering (up to 30 entries) and auto-reconnect.

---

### Hardware & Pins (Arduino UNO)

* **Ultrasonic Entry:** `TRIG = 2`, `ECHO = 3`
* **Ultrasonic Exit:** `TRIG = 4`, `ECHO = 12`
* **Servo Gate:** Pin `5` (`0°` closed, `90°` open)
* **Slot LEDs:** Green = `6`, Yellow = `7`, Red = `8`
* **Buzzer:** Pin `9`
* **Serial to ESP8266:** `RX = 10`, `TX = 11` (use a voltage divider from UNO TX `5V` to ESP8266 RX `3.3V`)
* **NTC Temp Sensor:** `A0`

---

### Blynk Virtual Pins

* `V0` — Available Slots
* `V1` — Max Slots
* `V2` — Occupancy (%)
* `V3` — Temperature (°C)
* `V4` — Gate Status (`0` = closed, `1` = open)

---

### How It Works

1. Arduino UNO checks entry and exit distances, updates slot count and occupancy, moves the servo gate, and sends `DATA,...` lines over serial.
2. NodeMCU ESP8266 parses the serial data and pushes updates to Blynk when connected.
3. If Wi-Fi or Blynk is down, ESP8266 stays responsive, stores up to 30 recent records in an offline buffer, retries connection every 10 seconds, and flushes queued data once back online.

> Note: Replace `BLYNK_AUTH_TOKEN`, `ssid`, and `pass` in `parkiresp.ino` with your own credentials before uploading or sharing publicly.

<p align="center">
  <img src="https://capsule-render.vercel.app/api?type=waving&color=0f172a&height=100&section=footer" alt="Footer Wave"/>
</p>
