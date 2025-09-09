# Smart Transport Monitor (ESP32 + AI)

An IoT prototype for **public transport monitoring** built on **ESP32**, combining real-time sensor data with **AI-powered forecasting**.  
The system collects data from a gas sensor (air quality) and a potentiometer (simulated passenger count), displays it on an **OLED screen**, and provides a **web dashboard** with AI occupancy prediction.

---

## ✨ Features
- 📡 **ESP32 Web Server** – real-time monitoring via a browser  
- 🕒 **RTC Integration** – precise timestamping of data  
- 🌫 **Gas Sensor (MQ-135)** – air quality and CO₂ estimation  
- 👥 **Passenger Simulation (Potentiometer)** – variable passenger count (0–50)  
- 📺 **OLED Display** – local dashboard for transport staff  
- 🤖 **AI Forecasting** – OpenAI API integration for occupancy analysis  
- 🌐 **Wi-Fi Connectivity** – ESP32 hosts a state web page with auto-refresh  

---

## 🛠 Hardware Setup
- ESP32 DevKit v4  
- MQ-135 gas sensor  
- Potentiometer (simulated passenger counter)  
- DS1307 RTC module  
- SSD1306 OLED display (I²C)  

Connections are defined in [`diagram.json`](./diagram.json) and can be simulated in **Wokwi**.

---

## 📷 System Overview
1. Collects **gas and passenger count data**  
2. Sends it to **ESP32 Web Server**  
3. Displays locally on **OLED screen**  
4. Optionally queries **LLM (ChatGPT API)** for AI forecast of transport occupancy  

---

## 🚀 Getting Started

### Build & Flash
This is a [PlatformIO](https://platformio.org) project.  
To build and upload to ESP32:

```bash
pio run --target upload
