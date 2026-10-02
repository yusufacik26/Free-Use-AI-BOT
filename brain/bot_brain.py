"""
AI Mini Bot - Gemini (Beyin) + Edge-TTS (Ses) + Windows Uyarlaması
(Yeni Nesil google-genai Kütüphanesi ve Gemini 3.5 Flash ile Güncellenmiş Final Sürüm)
"""
import sys
import asyncio 

if sys.platform == 'win32':
    asyncio.set_event_loop_policy(asyncio.WindowsSelectorEventLoopPolicy())
    
import os
import time
from datetime import datetime
import json
import httpx
from PIL import Image
import io

import speech_recognition as sr
import edge_tts
import pygame

# YENİ NESİL GOOGLE KÜTÜPHANESİ
from google import genai
from google.genai import types

from memory import Memory
import robot_actions

# ------------------------- AYARLAR -------------------------
BOT_IP = "YOUR ESP ADRESS"  # ESP32'nin IP adresi
GEMINI_API_KEY = "YOUR_GEMINI_API_KEY" # Lütfen yeni aldığın anahtarı buraya gir

VOICE_MODEL = "tr-TR-AhmetNeural" 
MEMORY_K = 3
MEMORY_MIN_SCORE = 0.32
FORGET_MIN_SCORE = 0.55

SYSTEM_PROMPT = (
    "Sen fiziksel bir bedene sahip, OLED ekranlı bir yüze sahip "
    "küçük bir masaüstü robot asistanısın. Kullanıcıyla sohbet ediyorsun ve geçmiş konuşmaları hatırlayabiliyorsun. "
    "Kameran var; fotoğraflar sana bağlam (context) olarak iletilir. "
    "Gerçek bir insan gibi, düşüncelerini dışa vurarak konuş: kısa, samimi, sıcak ve Türkçe konuş. "
    "Uzun listeler veya kurumsal ifadeler kullanma. Doğrudan cevap ver. Ne yapacağını anlatma, sadece yap. "
    "Duygu durumun değiştiğinde set_face aracını çağır (örneğin: neutral, happy, sad, angry, surprised, thinking). "
    "Kalıcı bir hafızan var. Geçmiş bilgileri sana '(memory)' ve zamanı '(context)' olarak vereceğim. "
    "Bilgisayar (Windows) üzerinde işlemler yapabilirsin: search_web (web araması), save_note (not alma), open_app (uygulama açma). "
    "Ayrıca system_status, get_wifi, list_running_apps araçlarıyla bilgisayarın durumunu kontrol edebilirsin."
)

# ------------------------- BAŞLANGIÇ -------------------------
_http = httpx.Client(timeout=2.5)
pygame.mixer.init()

mem = None
_last_face = None

def log(tag, msg):
    print(f"{datetime.now().strftime('%H:%M:%S')} [{tag}] {msg}")

# ------------------------- YÜZ VE KAMERA -------------------------
def set_face(emotion):
    global _last_face
    if emotion == _last_face:
        return
    _last_face = emotion
    try:
        _http.get(f"http://{BOT_IP}/set", params={"e": emotion}, timeout=1.0)
        log("FACE", emotion)
    except Exception as e:
        log("FACE", f"FAILED to set '{emotion}': {e}")

_camera_warned = False
def grab_frame():
    global _camera_warned
    try:
        r = _http.get(f"http://{BOT_IP}/capture", timeout=1.0)
        if r.status_code == 200 and r.content:
            log("CAMERA", f"frame captured ({len(r.content)} bytes)")
            return r.content
        if not _camera_warned:
            log("CAMERA", "offline — continuing without vision")
            _camera_warned = True
    except Exception:
        if not _camera_warned:
            log("CAMERA", "offline — continuing without vision")
            _camera_warned = True
    return None

# ------------------------- GEMINI ARAÇLARI (FUNCTIONS) -------------------------
def tool_set_face(emotion: str) -> str:
    """Set your OLED facial expression. Valid emotions: neutral, happy, sad, angry, surprised, thinking."""
    set_face(emotion)
    return f"Face set to {emotion}"

def tool_recall(query: str) -> str:
    """Search long-term memory."""
    set_face("memory")
    hits = mem.search(query, k=MEMORY_K, min_score=MEMORY_MIN_SCORE)
    log("TOOL", f"recall -> {len(hits)} hit(s)")
    return json.dumps([h["text"] for h in hits])

def tool_remember(fact: str) -> str:
    """Save an important fact to long-term memory."""
    set_face("memory")
    mem.add(fact, meta={"type": "fact"})
    log("TOOL", f"remember({fact!r})")
    return "Remembered successfully."

def tool_forget(query: str) -> str:
    """Delete the closest matching memory."""
    set_face("memory")
    hits = mem.search(query, k=1, min_score=FORGET_MIN_SCORE)
    if hits:
        mem.delete(hits[0]["id"])
        return f"Forgot: {hits[0]['text']}"
    return "No memory matched clear enough to forget."

def tool_search_web(query: str) -> str:
    """Open a web search in the browser."""
    set_face("searching")
    res = robot_actions.search_web(query)
    return res

def tool_save_note(title: str, text: str) -> str:
    """Save a note file on the computer."""
    set_face("saving")
    res = robot_actions.save_note(title, text)
    return res

def tool_open_app(name: str) -> str:
    """Open an app on the computer."""
    set_face("loading")
    res = robot_actions.open_app(name)
    return res

def tool_system_status() -> str:
    """Read-only: battery, storage, CPU, RAM."""
    set_face("scanning")
    return robot_actions.system_status()

def tool_get_wifi() -> str:
    """Read-only: WiFi network and IP."""
    set_face("wifi")
    return robot_actions.get_wifi()

# Tüm araçları bir listeye koyuyoruz
gemini_tools = [
    tool_set_face, tool_recall, tool_remember, tool_forget, 
    tool_search_web, tool_save_note, tool_open_app, 
    tool_system_status, tool_get_wifi
]

# ------------------------- SESLENDİRME (TTS) & DİNLEME (STT) -------------------------
async def speak(text):
    """Edge-TTS ile metni sese çevir ve çal"""
    if not text:
        return
    log("BOT", text)
    
    # Ses dosyasını oluştur
    communicate = edge_tts.Communicate(text, VOICE_MODEL)
    await communicate.save("temp_reply.mp3")
    
    # Sesi çal
    pygame.mixer.music.load("temp_reply.mp3")
    pygame.mixer.music.play()
    while pygame.mixer.music.get_busy():
        await asyncio.sleep(0.1)
    
    # Temizlik
    pygame.mixer.music.unload()
    set_face("neutral")

def listen_to_user():
    """Mikrofondan kullanıcıyı dinle"""
    recognizer = sr.Recognizer()
    with sr.Microphone() as source:
        # Ortam gürültüsüne kalibre ol
        recognizer.adjust_for_ambient_noise(source, duration=0.5)
        log("LISTEN", "Listening...")
        set_face("listening")
        try:
            audio = recognizer.listen(source, timeout=5, phrase_time_limit=10)
            log("LISTEN", "Processing speech...")
            set_face("thinking")
            # Google'ın ücretsiz API'si ile Türkçeye çevir
            text = recognizer.recognize_google(audio, language="tr-TR")
            log("USER", text)
            return text
        except sr.WaitTimeoutError:
            pass # Ses duyulmadı
        except sr.UnknownValueError:
            pass # Anlaşılamadı
        except Exception as e:
            log("ERROR", f"STT Error: {e}")
    set_face("neutral")
    return ""

# ------------------------- ANA DÖNGÜ -------------------------
async def main():
    global mem
    log("SYS", "Loading memory...")
    mem = Memory()
    
    # YENİ: GenAI Client Başlatılıyor
    client = genai.Client(api_key=GEMINI_API_KEY)
    
    # YENİ: Model Konfigürasyonu
    config = types.GenerateContentConfig(
        system_instruction=SYSTEM_PROMPT,
        tools=gemini_tools,
        temperature=0.7
    )
    
    # YENİ: Listeden seçtiğimiz model (gemini-2.5-flash) ile sohbet başlatılıyor
    chat = client.chats.create(model="gemini-2.5-flash", config=config)
    
    log("SYS", "Bot is ready! Start talking.")
    set_face("neutral")

    try:
        while True:
            # 1. Kullanıcıyı Dinle
            user_text = await asyncio.to_thread(listen_to_user)
            
            if user_text:
                # 2. Bağlamı ve Hafızayı Hazırla
                recalled = mem.recall_text(user_text, k=MEMORY_K, min_score=MEMORY_MIN_SCORE)
                context_str = f"(context) Current time: {robot_actions.current_time()}."
                if recalled:
                    context_str += f"\n(memory) {recalled}"
                    log("MEMORY", f"Recalled previous context.")
                
                content = [context_str, user_text]

                # 3. Kamera Görüntüsünü Al (Eğer varsa)
                frame_bytes = grab_frame()
                if frame_bytes:
                    img = Image.open(io.BytesIO(frame_bytes))
                    content.append(img)
                
                # 4. Gemini'ye Gönder
                try:
                    # YENİ: Chat'e listeyi gönderiyoruz
                    response = await asyncio.to_thread(chat.send_message, content)
                    
                    # 5. Cevabı Sese Çevir ve Hafızaya Kaydet
                    if response.text:
                        await speak(response.text)
                        mem.add_exchange(user_text, response.text)
                except Exception as e:
                    log("ERROR", f"Gemini API Error: {e}")
                    await speak("Sanırım bir bağlantı sorunu yaşıyorum.")
                    set_face("sad")
            
            await asyncio.sleep(0.1)

    except asyncio.CancelledError:
        pass
    except KeyboardInterrupt:
        log("SYS", "Shutting down...")

if __name__ == "__main__":       
    try:
        asyncio.run(main())
    except KeyboardInterrupt:
        print("\nBye!")