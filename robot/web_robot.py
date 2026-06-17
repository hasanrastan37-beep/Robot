#!/usr/bin/env python3
"""
web_robot.py – نسخهٔ تحت وب ربات سرگرمی برای اجرا در Railway.
با Flask یک API و یک صفحهٔ ساده ارائه می‌دهد.
"""
import os, sys, json, subprocess, time
from flask import Flask, request, jsonify, render_template_string

app = Flask(__name__)

# مسیر فایل‌های کامپایل‌شده (در Railway باید قبلاً کامپایل شوند)
ENGINE_BIN = "./core/game_engine"

# بارگذاری تنظیمات
def load_config():
    props = {"player.name": "Commander", "ai.mock": "true", "ai.token": "", "default.level": "1"}
    try:
        out = subprocess.check_output(["java", "-cp", "config", "ConfigManager", "get", "player.name"], text=True).strip()
        if out and out != "null": props["player.name"] = out
    except: pass
    return props

CONFIG = load_config()

# هوش مصنوعی
def call_ai(prompt):
    if CONFIG["ai.mock"] == "true":
        return f"{CONFIG['player.name']} عزیز، گفتی: «{prompt}»"
    # در غیر این صورت از API واقعی استفاده کنید (مطابق نمونهٔ قبلی)
    return "AI واقعی فعال نیست."

# موتور بازی (ارتباط با C)
class GameEngine:
    def __init__(self):
        self.proc = None
    def start(self):
        self.proc = subprocess.Popen([ENGINE_BIN], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True, bufsize=1)
        self.proc.stdout.readline()  # READY
    def send(self, cmd):
        if not self.proc: return ""
        self.proc.stdin.write(cmd + "\n")
        self.proc.stdin.flush()
        lines = []
        while True:
            line = self.proc.stdout.readline()
            if not line: break
            lines.append(line.strip())
            if line.startswith("OK") or line.startswith("ERR") or line.startswith("WIN") or line.startswith("LOSE"):
                break
        return "\n".join(lines)
    def stop(self):
        if self.proc: self.proc.terminate()

engine = GameEngine()
engine.start()

# صفحهٔ اصلی (HTML ساده)
@app.route('/')
def index():
    return render_template_string('''
<!DOCTYPE html>
<html dir="rtl">
<head><meta charset="UTF-8"><title>ربات سرگرمی</title>
<style>
  body { font-family: Tahoma; background: #111; color: #0f0; margin: 20px; }
  input, button { font-size: 16px; padding: 8px; margin: 5px; }
  #chat { border:1px solid #0f0; height: 300px; overflow-y: auto; padding:10px; margin-bottom:10px; }
  .user { color: cyan; } .bot { color: lime; }
</style></head>
<body>
  <h1>🤖 ربات سرگرمی – {{ name }}</h1>
  <div id="chat"></div>
  <input type="text" id="msg" placeholder="پیام یا دستور بازی (MOVE 2 3) ..." size="50">
  <button onclick="send()">ارسال</button>
  <button onclick="newGame()">بازی جدید</button>
  <script>
    async function send() {
      const msg = document.getElementById('msg').value;
      const res = await fetch('/chat', {method:'POST', headers:{'Content-Type':'application/json'}, body: JSON.stringify({text: msg})});
      const data = await res.json();
      addMessage('user', msg);
      addMessage('bot', data.reply);
      if (data.grid) drawGrid(data.grid);
      document.getElementById('msg').value = '';
    }
    function newGame() { fetch('/new_game').then(r=>r.json()).then(d=> { addMessage('bot', 'بازی جدید شروع شد'); }); }
    function addMessage(role, text) {
      const d = document.getElementById('chat');
      d.innerHTML += `<div class="${role}">${role=='user'?'👤':'🤖'}: ${text}</div>`;
      d.scrollTop = d.scrollHeight;
    }
  </script>
</body></html>''', name=CONFIG["player.name"])

@app.route('/chat', methods=['POST'])
def chat():
    data = request.get_json()
    text = data.get('text', '')
    resp = ""
    if text.startswith("MOVE"):
        eng_resp = engine.send(text)
        resp = "حرکت انجام شد." if "OK" in eng_resp else "حرکت نامعتبر."
    else:
        resp = call_ai(text)
    return jsonify({"reply": resp})

@app.route('/new_game')
def new_game():
    engine.send("QUIT")
    engine.stop()
    engine.start()
    engine.send(f"NEW {CONFIG['default.level']}")
    return jsonify({"reply": "بازی سطح {} آغاز شد.".format(CONFIG['default.level'])})

if __name__ == '__main__':
    app.run(host='0.0.0.0', port=int(os.environ.get("PORT", 5000)))
