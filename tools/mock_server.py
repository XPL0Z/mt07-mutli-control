#!/usr/bin/env python3
"""Fake ESP32: serves the web app on this computer, with a simulated plate.

Run it, open http://localhost:8000, then type b or m + Enter in the terminal to
jam the plate or to move it by hand.
"""
import json
import threading
import time
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import parse_qs, urlsplit

DATA = Path(__file__).resolve().parent.parent / "data"
MOVE_S = 1.8
CONFIRM_S = 2.0


class Plate:
    """Same visible behaviour as lib/plate/PlateController.h."""

    def __init__(self):
        self.lock = threading.Lock()
        self.target = self.magnet = self.servo = True
        self.state = "visible"
        self.blocked = False
        self.since = time.monotonic()

    def status(self):
        with self.lock:
            now = time.monotonic()
            if self.state == "moving":
                if now - self.since >= MOVE_S:
                    if not self.blocked:
                        self.magnet = self.target
                    self.state, self.since = "arrived", now
            if self.state != "moving":
                if self.magnet == self.target:
                    self.state, self.since = "visible" if self.target else "hidden", now
                elif now - self.since >= CONFIRM_S:
                    self.state, self.servo = "jammed", False
            return {
                "state": "moving" if self.state == "arrived" else self.state,
                "targetVisible": self.target,
                "magnet": self.magnet,
                "servo": self.servo,
            }

    def set_target(self, visible):
        with self.lock:
            moving = self.state in ("moving", "arrived")
            if visible != self.target or not (moving or visible == self.magnet):
                self.target, self.servo, self.state = visible, True, "moving"
                self.since = time.monotonic()

    def move_by_hand(self):
        with self.lock:
            self.magnet = not self.magnet
            self.since = time.monotonic()


class Handler(SimpleHTTPRequestHandler):
    plate = Plate()

    def __init__(self, *args, **kwargs):
        super().__init__(*args, directory=DATA, **kwargs)

    def do_GET(self):
        if urlsplit(self.path).path != "/api/plate":
            return super().do_GET()
        self.reply(200, json.dumps(self.plate.status()).encode())

    def do_POST(self):
        url = urlsplit(self.path)
        value = parse_qs(url.query).get("visible", [""])[0]
        if url.path != "/api/plate":
            return self.reply(404)
        if value not in ("0", "1"):
            return self.reply(400)
        self.plate.set_target(value == "1")
        self.reply(204)

    def reply(self, code, body=b""):
        self.send_response(code)
        self.send_header("Content-Type", "application/json")
        self.send_header("Cache-Control", "no-store")
        if code != 204:
            self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def log_message(self, *args):
        pass


def main():
    server = ThreadingHTTPServer(("127.0.0.1", 8000), Handler)
    threading.Thread(target=server.serve_forever, daemon=True).start()
    print("Open http://localhost:8000\nb: block or free the plate, m: move it by hand, q: quit")
    plate = Handler.plate
    while (key := input("> ").strip()) != "q":
        if key == "b":
            plate.blocked = not plate.blocked
            print("Blocked" if plate.blocked else "Free")
        elif key == "m":
            plate.move_by_hand()


if __name__ == "__main__":
    try:
        main()
    except (KeyboardInterrupt, EOFError):
        pass
