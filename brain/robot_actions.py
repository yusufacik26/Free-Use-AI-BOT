"""
robot_actions.py - Mac-AI-Buddy ("Robot") temel eylemleri.

Bu modül sadece aşağıdaki güvenli işlemleri içerir:
  - open_app: İzin verilen uygulamaları açar
  - save_note: Masaüstüne not kaydeder
  - search_web: Tarayıcıda arama yapar
Servolar ve fiziksel hareket komutları tamamen kaldırılmıştır.
"""

import datetime
import os
import re
import subprocess
import urllib.parse

# Notların kaydedileceği dizin
NOTES_DIR = os.path.expanduser("~/Desktop/RobotNotes")

# Açılmasına izin verilen uygulamalar (küçük harf)
APP_ALLOWLIST = {
    "chrome", "notepad", "calculator", "explorer", "cmd"
}

def current_time():
    """Okunabilir mevcut yerel zaman."""
    now = datetime.datetime.now()
    hour = now.strftime("%I").lstrip("0") or "12"
    return now.strftime(f"%A, %B %d, %Y, {hour}:%M %p")

def search_web(query):
    """Tarayıcıda Google araması yapar."""
    query = (query or "").strip()
    if not query:
        return "Arama sorgusu verilmedi."
    
    url = "https://www.google.com/search?q=" + urllib.parse.quote(query)
    try:
        # Windows'ta varsayılan tarayıcıda link açmak için 'start' komutu
        if os.name == 'nt':
            os.startfile(url)
        else: # Mac/Linux fallback
            subprocess.run(["open", url], check=False)
        return f"Tarayıcıda arama açıldı: {query}"
    except Exception as e:
        return f"Tarayıcı açılamadı: {e}"

def save_note(title, text):
    """Notları txt formatında kaydeder."""
    title = (title or "note").strip()
    text = (text or "").strip()
    
    os.makedirs(NOTES_DIR, exist_ok=True)
    safe_title = re.sub(r"[^A-Za-z0-9 _-]", "", title).strip() or "note"
    stamp = datetime.datetime.now().strftime("%Y%m%d_%H%M%S")
    path = os.path.join(NOTES_DIR, f"{stamp}_{safe_title}.txt")
    
    try:
        with open(path, "w", encoding="utf-8") as f:
            f.write(f"# {title}\n\n{text}\n")
        return f"Not kaydedildi: {path}"
    except Exception as e:
        return f"Not kaydedilemedi: {e}"

def open_app(name):
    """Sadece beyaz listedeki uygulamaları açar."""
    name = (name or "").strip()
    if name.lower() not in APP_ALLOWLIST:
        return f"'{name}' izin verilen uygulamalar listesinde yok."
    
    try:
        # Windows'ta exe isimleriyle açılış yapıyoruz (Örn: chrome, notepad)
        if os.name == 'nt':
            subprocess.Popen(f"{name}.exe", shell=True)
        else: # Mac fallback
            subprocess.run(["open", "-a", name], check=False)
        return f"{name} açıldı."
    except Exception as e:
        return f"{name} açılamadı: {e}"

if __name__ == "__main__":
    print(current_time())
    print("Modül sadeleştirildi, servo komutları silindi.")