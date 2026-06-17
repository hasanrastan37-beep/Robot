#!/usr/bin/env python3
"""
main.py – Entertainment Robot orchestrator.
Starts UI and game engine, handles AI chat and game logic.
Call 'python main.py' after compiling all components.
"""
import os, sys, json, socket, subprocess, time, threading

SOCK_PATH = "/tmp/ent_robot.sock"
ENGINE_BIN = "./core/game_engine"
UI_BIN = "./ui/ui"

def load_config():
    """Read bot.conf using Java helper (fallback to defaults)."""
    props = {"player.name": "Commander", "ai.mock": "true", "default.level": "1"}
    try:
        import subprocess
        out = subprocess.check_output(["java", "-cp", "config", "ConfigManager", "get", "player.name"], text=True).strip()
        if out and out != "null": props["player.name"] = out
    except: pass
    return props

CONFIG = load_config()

class GameEngine:
    def __init__(self):
        self.proc = None
    def start(self):
        self.proc = subprocess.Popen([ENGINE_BIN], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True)
        self.proc.stdout.readline()  # READY
    def send(self, cmd):
        self.proc.stdin.write(cmd + "\n")
        self.proc.stdin.flush()
        lines = []
        while True:
            line = self.proc.stdout.readline()
            if not line: break
            lines.append(line.strip())
            if line.startswith("OK") or line.startswith("ERR") or line.startswith("WIN") or line.startswith("LOSE") or line.startswith("QUIT"):
                break
        return "\n".join(lines)
    def stop(self):
        if self.proc: self.proc.terminate()

class UIClient:
    def __init__(self, path):
        self.path = path
        self.sock = None
        self.proc = None
    def start(self):
        if os.path.exists(self.path): os.unlink(self.path)
        self.proc = subprocess.Popen([UI_BIN, self.path], stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL)
        for _ in range(30):
            if os.path.exists(self.path): break
            time.sleep(0.2)
        self.sock = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
        self.sock.connect(self.path)
    def send(self, msg):
        self.sock.sendall((msg + "\n").encode())
    def recv(self):
        data = b""
        while not data.endswith(b"\n"):
            data += self.sock.recv(1)
        return data.decode().strip()
    def close(self):
        if self.sock: self.sock.close()
        if self.proc: self.proc.terminate()

def ai_chat(prompt):
    # Mock AI
    return f"Beep boop! {CONFIG['player.name']}, you said: '{prompt}'. I am here to entertain you."

def run():
    engine = GameEngine()
    ui = UIClient(SOCK_PATH)
    engine.start()
    ui.start()
    ui.send(f"CHAT Welcome {CONFIG['player.name']}! I am your robot companion.")
    ui.send("MODE chat")

    mode = "chat"
    running = True
    while running:
        msg = ui.recv()
        if msg.startswith("CMD "):
            cmd = msg[4:]
            if cmd == "F1": mode = "chat"; ui.send("MODE chat")
            elif cmd == "F2":
                mode = "game"
                ui.send("MODE game")
                lvl = CONFIG.get("default.level", "1")
                resp = engine.send(f"NEW {lvl}")
                for line in resp.split("\n"): ui.send(line)
            elif cmd == "F3": running = False; engine.send("QUIT")
            elif mode == "chat":
                reply = ai_chat(cmd)
                ui.send(f"CHAT {reply}")
            elif mode == "game" and cmd.startswith("MOVE"):
                resp = engine.send(cmd)
                for line in resp.split("\n"): ui.send(line)
    ui.close()
    engine.stop()

if __name__ == "__main__":
    run()
