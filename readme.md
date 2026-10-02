<div align="center">

# 🤖 AI Mini Bot (Windows Edition)

**Sizi Gören, Duyan ve Sizinle Konuşan Fiziksel Yapay Zeka Asistanınız**

[![Python Version](https://img.shields.io/badge/Python-3.13%2B-blue?logo=python&logoColor=white)](https://www.python.org/)
[![Platform](https://img.shields.io/badge/Platform-Windows-0078D6?logo=windows&logoColor=white)](#)
[![API](https://img.shields.io/badge/AI-Gemini_2.5_Flash-orange?logo=google&logoColor=white)](https://aistudio.google.com/)
[![Hardware](https://img.shields.io/badge/Hardware-ESP32-green?logo=espressif&logoColor=white)](#)

<!-- BURAYA İLERİDE BOTUNUN BİR FOTOĞRAFINI VEYA GIF'İNİ EKLEYEBİLİRSİN -->
<img src="https://via.placeholder.com/600x200.png?text=Bota+Ait+Bir+Fotograf+veya+GIF+Ekle" alt="AI Mini Bot Banner">

*Orijinal Mac-AI-Buddy projesinin; Windows ekosistemine, Google'ın yeni nesil GenAI kütüphanesine ve stabil bir "saf asistan" yapısına uyarlanmış modern versiyonudur.*

</div>

---

## ✨ Öne Çıkan Özellikler

- 🗣️ **Doğal Sesli İletişim:** Mikrofonunuzdan sizi dinler ve **Edge-TTS** (AhmetNeural) ile akıcı bir Türkçe kullanarak yanıt verir.
- 👁️ **Görsel Algı (Vision):** ESP32 üzerindeki kamera sayesinde etrafı görebilir. Gemini'nin Vision yeteneğiyle ortamı, nesneleri ve yüzünüzü analiz eder.
- 🎭 **Dinamik Yüz İfadeleri:** Kendi duygu durumuna göre (mutlu, üzgün, düşünüyor, dinliyor) **OLED ekranındaki** mimiklerini anlık olarak değiştirir.
- 🧠 **Kalıcı Hafıza:** Sizinle olan geçmiş sohbetlerini ve önemli detayları `memory.py` sayesinde hatırlar.
- 💻 **Windows Entegrasyonu:** Size sadece cevap vermekle kalmaz; sizin için Chrome'u açabilir, notlar kaydedebilir ve web'de arama yapabilir.

---

## 🛠️ Mimari & Kullanılan Teknolojiler

Proje temel olarak ikiye ayrılır: **Gövde (ESP32)** ve **Beyin (Python/Windows)**.

| Kategori | Teknolojiler & Donanımlar |
| :--- | :--- |
| **Yapay Zeka** | `google-genai` (Gemini 2.5 Flash), Prompt Engineering |
| **Ses İşleme** | `SpeechRecognition` (STT), `edge-tts` (TTS), `pygame` |
| **Donanım (Gövde)** | Kamera Modüllü ESP32 (örn. Seeed XIAO ESP32S3 Sense), SSD1306 128x64 OLED |
| **Haberleşme** | Yerel Ağ (Wi-Fi) üzerinden HTTP İstekleri (`httpx`) |

---

## 🚀 Kurulum Adımları

Projeyi kendi bilgisayarınızda çalıştırmak için aşağıdaki adımları sırasıyla izleyin.

### 1. Donanım (ESP32) Kurulumu
1. `bot_face.ino` kodunu Arduino IDE kullanarak ESP32 kartınıza yükleyin.
2. Kodun içindeki **SSID** ve **PASSWORD** alanlarına kendi Wi-Fi bilgilerinizi girin (Bilgisayarınızla aynı ağda olmalıdır).
3. Kartı çalıştırın ve Seri Port Ekranından (115200 baud) kartın aldığı **IP Adresini** not edin.

### 2. Yazılım (Python) Kurulumu
Proje dosyalarını bilgisayarınıza indirdikten sonra gerekli kütüphaneleri kurun:
```bash
pip install google-genai edge-tts SpeechRecognition pygame httpx Pillow
