# Monitoring Suhu ESP32 (Study Jam #1 Embedded Development)

Sistem monitoring suhu berbasis ESP32 dengan LCD I2C, LED, buzzer, dan simulasi baterai, dibuat di Wokwi.

**Link Wokwi:** https://wokwi.com/projects/484541020820663297

## Komponen
ESP32, sensor NTC, potensiometer (simulasi baterai), LCD 16x2 I2C, 3 LED + resistor 220 Ω, buzzer.

## Pin
| Komponen | GPIO |
|---|---|
| NTC | 34 |
| Potensiometer | 32 |
| LCD SDA / SCL | 21 / 22 |
| LED merah / kuning / hijau | 33 / 25 / 26 |
| Buzzer | 27 |

## Status suhu
- Sampai 30 °C: NORMAL (LED hijau)
- Di atas 30 °C dan di bawah 40 °C: WASPADA (LED kuning)
- 40 °C ke atas: BAHAYA (LED merah dan buzzer)

## Modifikasi
| Task | Normal | Hemat |
|---|---|---|
| Baca NTC | 100 ms | 500 ms |
| LCD | 500 ms | 3000 ms |
| Serial | 2000 ms | 5000 ms |

Power Saving Mode aktif saat baterai di bawah 3,3 V dan berakhir di 3,4 V. Backlight LCD serta LED hijau dan kuning mati, sedangkan alarm bahaya tetap aktif secara berkedip.

## Cara menjalankan
1. Buat project ESP32 di Wokwi.
2. Salin `sketch.ino` dan `diagram.json`.
3. Tambahkan library LiquidCrystal I2C, lalu klik Play.
