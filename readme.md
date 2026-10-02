# AI Mini Bot (Windows Sürümü) 🤖

ESP32 ve Python gücünü birleştiren, masaüstünüzde sizinle sesli iletişim kurabilen, görebilen ve Windows bilgisayarınızda temel işlemler yapabilen akıllı bir yapay zeka asistanı. 

Bu proje, orijinal Mac-AI-Buddy projesinin Windows ekosistemine, yeni nesil Gemini API mimarisine (google-genai) ve servo motorlardan arındırılmış "saf asistan" yapısına uyarlanmış modern bir versiyonudur.

## 🌟 Özellikler

* **Sesli İletişim (STT & TTS):** Sizi mikrofon aracılığıyla dinler ve Edge-TTS ile doğal, akıcı bir Türkçeyle yanıt verir.
* **Görsel Algı (Vision):** ESP32 üzerindeki kamera modülü sayesinde ortamı görebilir ve bağlama uygun yorumlar yapabilir.
* **OLED Yüz İfadeleri:** Kendi duygusal durumuna (mutlu, üzgün, düşünüyor, dinliyor) göre SSD1306 OLED ekranındaki mimiklerini anlık olarak değiştirir.
* **Kalıcı Hafıza:** Önceki sohbetlerinizi hatırlar, sizin için önemli olan bilgileri uzun vadeli veritabanına (`memory.py`) kaydeder.
* **Windows Entegrasyonu:** Web'de arama yapabilir (`search_web`), notlar kaydedebilir (`save_note`) ve uygulamaları başlatabilir (`open_app`).

## 🛠️ Donanım Gereksinimleri

* **Mikrodenetleyici:** Kamera modüllü ESP32 (Örn: Seeed XIAO ESP32S3 Sense)
* **Ekran:** SSD1306 128x64 OLED Ekran (I2C)
* **Bilgisayar Donanımı:** Mikrofon ve hoparlör

## 💻 Yazılım ve Kurulum

Sistem Python 3.13+ üzerinde çalışmaktadır. Aşağıdaki kütüphanelerin kurulu olması gerekir:

```bash
pip install google-genai edge-tts SpeechRecognition pygame httpx Pillow