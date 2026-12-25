"""Local ES3C28P FSM/UI scenario simulator. Read-only: renders the real
3-front-end/*/page.json files on a canvas and drives a JS port of core_fsm's
navigation/draft logic, so UX flows can be clicked through without flashing hardware."""
import json
import sys
import threading
import webbrowser
from pathlib import Path

from flask import Flask, jsonify, render_template

ROOT = Path(__file__).resolve().parent
app = Flask(__name__)
app.config.update(TRUSTED_HOSTS=["127.0.0.1", "localhost"])
PAGE_NAMES = ("home", "settings-menu", "connection", "update-rate", "dianogstic")
PAGE_DIR = ROOT.parents[1] / "3-front-end"
FONT = json.loads((ROOT / "static/font.json").read_text())


@app.get("/")
def index():
    return render_template("index.html")


@app.get("/pages")
def pages():
    try:
        screens = [json.loads((PAGE_DIR / name / "page.json").read_text(encoding="utf-8-sig"))
                   for name in PAGE_NAMES]
    except (OSError, ValueError) as error:
        return jsonify(error=f"Cannot open device screens. {error}"), 400
    return jsonify(screens=screens, font=FONT)


if __name__ == "__main__":
    if "--open" in sys.argv:
        threading.Timer(1, webbrowser.open, args=("http://127.0.0.1:5056",)).start()
    app.run(host="127.0.0.1", port=5056, debug=False)
