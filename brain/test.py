

from google import genai

API_KEY = "YOUR API KEY"
client = genai.Client(api_key=API_KEY)

print("Senin hesabına açık olan Gemini Modelleri:")
for model in client.models.list():
    # Sadece isimleri yazdır
    print(model.name)