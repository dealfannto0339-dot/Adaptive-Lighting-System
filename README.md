# 💡 ADAPT-LUX

Adaptive Lighting System

ADAPT-LUX merupakan sistem penerangan jalan adaptif berbasis ESP32 yang mengatur kecerahan lampu secara otomatis berdasarkan kondisi cahaya lingkungan dan aktivitas di sekitar area penerangan.

✨ Features

- 🌙 Automatic Day/Night Detection
- 🚶 Dual PIR Motion Detection
- 💡 Automatic LED Brightness Control
- ⚡ Voltage, Current, and Power Monitoring
- 📟 OLED Display Monitoring
- 🚨 Electrical Fault Detection with Buzzer

🔧 Hardware Components

- ESP32
- Light Sensor MDL-07
- 2x PIR HC-SR501
- INA219
- OLED SSD1306 128×64
- LED
- MOSFET IRLZ44N
- Buzzer

⚙️ Working Principle

1. 🌤️ Light Detection
   Sensor MDL-07 membaca intensitas cahaya untuk menentukan kondisi siang atau malam.

2. 🚶 Motion Detection
   Dua sensor PIR mendeteksi aktivitas di sekitar lampu.

3. 💡 Automatic Brightness Control
   ESP32 mengatur kecerahan LED menggunakan PWM:
   
   - Siang hari: LED OFF.
   - Malam hari tanpa aktivitas: LED 30%.
   - Malam hari dengan aktivitas: LED 100%.

4. ⚡ Power Monitoring
   INA219 mengukur tegangan dan arus, kemudian ESP32 menghitung daya listrik yang digunakan.

5. 🚨 Fault Detection
   Sistem mendeteksi ketidaksesuaian kondisi lampu berdasarkan pembacaan arus. Jika gangguan terdeteksi, buzzer akan aktif sebagai peringatan.

6. 📟 OLED Monitoring
   OLED menampilkan informasi tegangan, arus, daya, kondisi cahaya, aktivitas PIR, kecerahan LED, dan status kelistrikan.

📌 Pin Configuration

Component| ESP32 GPIO
MDL-07| 34
PIR 1| 27
PIR 2| 26
LED PWM| 25
Buzzer| 33
OLED SDA| 21
OLED SCL| 22
INA219 SDA/SCL| 21/22

📚 Required Libraries

- Adafruit GFX Library
- Adafruit SSD1306
- Adafruit INA219

🖥️ Development Environment

- Arduino IDE
- ESP32 Dev Module

---

ADAPT-LUX | Smart Lighting, Efficient Energy.
