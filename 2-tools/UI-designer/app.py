"""Local ES3C28P screen editor and component generator."""
import base64
import io
import json
import re
import sys
import tempfile
import threading
import webbrowser
import zipfile
from pathlib import Path

from flask import Flask, jsonify, render_template, request

ROOT = Path(__file__).resolve().parent
app = Flask(__name__)
app.config.update(MAX_CONTENT_LENGTH=512 * 1024, TRUSTED_HOSTS=["127.0.0.1", "localhost"])
OUTPUT = Path("components/service/ui/generated")
app.config["OUTPUT_DIR"] = ROOT.parents[1] / OUTPUT
PAGE_NAMES = ("home", "settings-menu", "connection", "update-rate", "dianogstic")
app.config["PAGE_DIR"] = ROOT.parents[1] / "3-front-end"
write_lock = threading.Lock()
FONT = json.loads((ROOT / "static/font.json").read_text())
KINDS = ["Label", "Button", "Panel", "Bar", "Chart", "Line"]
EVENTS = ["RECORD", "PLAY", "CLEAR", "TONE", "VOLUME_DOWN", "VOLUME_UP", "AUDIO",
          "WIFI_SCAN", "WIFI_SAVE", "WIFI_CANCEL", "RATE_DOWN", "RATE_UP",
          *[f"TARGET_{i}" for i in range(1, 6)]]
DIAGNOSTICS = ["DIAG_MEMORY", "DIAG_STATUS", "DIAG_RAW", "DIAG_XY", "DIAG_TAPS",
               "DIAG_STATS", "DIAG_LEVEL", "DIAG_AUDIO", "DIAG_WIFI", "DIAG_GOLD", "DIAG_SILVER",
               *[f"DIAG_TARGET_{i}" for i in range(1, 6)]]
BINDINGS = ["DEVICE_NAME", "SPEAKER_VOLUME", "MIC_MUTED", "BTC_RISE_BPS",
            "GOLD_RISE_BPS", "TIME_ZONE", "MARKET_POLL_S", *DIAGNOSTICS]


@app.get("/")
def index():
    return render_template("index.html", config=dict(font=FONT, kinds=KINDS,
                           events=EVENTS, bindings=BINDINGS, sources=PAGE_NAMES))


def check(ok, message):
    if not ok:
        raise ValueError(message)


def integer(value, low, high):
    return type(value) is int and low <= value <= high


def color(value):
    check(isinstance(value, str) and re.fullmatch("#[0-9a-fA-F]{6}", value), "Invalid color")
    n = int(value[1:], 16)
    return hex(((n >> 8) & 0xf800) | ((n >> 5) & 0x7e0) | ((n >> 3) & 31))


def validate(project):
    check(type(project.get("version")) is int and project["version"] == 1, "Expected format version 1")
    pages = project["screens"]
    check(isinstance(pages, list) and 1 <= len(pages) <= 16, "Use 1 to 16 screens")
    for item in [project, *pages]:
        check(isinstance(item["name"], str) and 1 <= len(item["name"]) <= 48, "Invalid name")
    for page in pages:
        color(page["bg"])
        widgets = page["widgets"]
        check(isinstance(widgets, list) and len(widgets) <= 80, "Limit of 80 widgets per screen")
        for w in widgets:
            check(w["kind"] in KINDS, "Unknown widget")
            check(integer(w["x"], 0, 239) and integer(w["y"], 0, 319)
                  and integer(w["w"], 1, 240-w["x"]) and integer(w["h"], 1, 320-w["y"]),
                  "Keep widgets inside the display")
            color(w["fg"])
            color(w["bg"])
            check(integer(w["scale"], 1, 5) and w["align"] in ["left","center","right"], "Invalid type")
            check(isinstance(w["text"], str) and len(w["text"]) <= 64
                  and all(c in FONT for c in w["text"]), "Use supported uppercase display characters")
            check(w["bind"] in ["", *BINDINGS], "Unknown parameter")
            check(w["action"] in ["", *EVENTS, *[f"screen:{i}" for i in range(len(pages))]],
                  "Unknown action")
            check(integer(w["value"], 0, 100), "Use a value from 0 to 100")
            check(isinstance(w["points"], list) and 2 <= len(w["points"]) <= 64
                  and all(integer(n, 0, 100) for n in w["points"]), "Use 2 to 64 points from 0 to 100")


def load_pages():
    with write_lock:
        screens = [json.loads((app.config["PAGE_DIR"] / name / "page.json").read_text(
            encoding="utf-8-sig")) for name in PAGE_NAMES]
    project = dict(version=1, name="Device screens", screens=screens)
    validate(project)
    check([screen.get("source") for screen in screens] == list(PAGE_NAMES), "Invalid page order")
    return project


@app.get("/pages")
def pages():
    try:
        return jsonify(load_pages())
    except (OSError, ValueError, KeyError, TypeError, AttributeError) as error:
        return jsonify(error=f"Cannot open device screens. {error}"), 400


@app.post("/pages/<name>")
def save_page(name):
    if name not in PAGE_NAMES:
        return jsonify(error="Unknown page"), 404
    project = request.get_json()
    try:
        validate(project)
        check([s.get("source") for s in project["screens"]] == list(PAGE_NAMES),
              "Open the two device screens in their original order to save a page")
        page = project["screens"][PAGE_NAMES.index(name)]
        publish({"page.json": json.dumps(page, indent=2) + "\n"}, app.config["PAGE_DIR"] / name)
    except (ValueError, KeyError, TypeError, AttributeError) as error:
        return jsonify(error=f"Invalid page. {error}"), 400
    except OSError as error:
        return jsonify(error=f"Could not save page. {error.strerror}"), 500
    return jsonify(saved=f"3-front-end/{name}/page.json")


def publish(files, directory):
    """Stage validated files before replacing the known project paths."""
    with write_lock:
        directory.mkdir(parents=True, exist_ok=True)
        with tempfile.TemporaryDirectory(dir=directory) as tmp:
            for name, content in files.items():
                (Path(tmp) / name).write_text(content, encoding="utf-8", newline="\n")
            for name in files:
                (Path(tmp) / name).replace(directory / name)


@app.post("/validate")
@app.post("/download")
@app.post("/export")
def process():
    project = request.get_json()
    try:
        validate(project)
    except (ValueError, KeyError, TypeError, AttributeError) as error:
        return jsonify(error=f"Invalid design. {error}"), 400
    if request.path == "/validate":
        return jsonify(ok=True)
    files = {"design.json": json.dumps(project, ensure_ascii=False, separators=(",", ":")) + "\n",
             "layout.c": generate(project)}
    if request.path == "/export":
        try:
            publish(files, app.config["OUTPUT_DIR"])
        except OSError as error:
            app.logger.exception("UI generation failed")
            return jsonify(error=f"Cannot write {OUTPUT.as_posix()}. {error.strerror}"), 500
        return jsonify(directory=OUTPUT.as_posix(), files=list(files))
    data = io.BytesIO()
    with zipfile.ZipFile(data, "w", zipfile.ZIP_DEFLATED) as archive:
        for name, content in files.items():
            archive.writestr(name, content)
    return jsonify(archive=base64.b64encode(data.getvalue()).decode("ascii"))


def generate(project):
    lines = ["// Generated by UI Designer. Edit design.json and regenerate.",
             '#include "layout.h"', "", "const uint8_t designed_font[128][5] = {"]
    for ch, cols in FONT.items():
        lines.append(f"    [{ord(ch)}] = {{{', '.join(map(str, cols))}}},")
    lines.append("};")
    pages = []
    for i, page in enumerate(project["screens"]):
        widgets = page["widgets"]
        pages.append(f"    {{{color(page['bg'])}, {len(widgets)}, " +
                     (f"screen_{i}" if widgets else "NULL") + "},")
        if not widgets:
            continue
        lines.append(f"static const widget_t screen_{i}[] = {{")
        for w in widgets:
            action = w["action"] if w["kind"] == "Button" else ""
            target = int(action[7:]) if action.startswith("screen:") else -1
            event = "UI_" + action if action in EVENTS else "-1"
            param = "PARAM_" + w["bind"] if w["bind"] else "-1"
            align = ["left", "center", "right"].index(w["align"])
            text = json.dumps(w["text"]).replace("?", r"\?")
            if w["bind"] in DIAGNOSTICS:
                param = w["bind"]
            pts = ", ".join(map(str, w["points"]))
            samples = f".count = {len(w['points'])}, .points = {{{pts}}}," if w["kind"] == "Chart" else ""
            lines.extend(["    {",
                f"        .kind = W_{w['kind'].upper()}, .x = {w['x']}, .y = {w['y']}, .w = {w['w']}, .h = {w['h']},",
                f"        .fg = {color(w['fg'])}, .bg = {color(w['bg'])}, .scale = {w['scale']}, .align = {align},",
                f"        .text = {text}, .param = {param}, .event = {event}, .target = {target},",
                f"        .value = {w['value']}, {samples}".rstrip(),
                "    },"])
        lines.append("};")
    return "\n".join([*lines, "const page_t designed_pages[] = {", *pages, "};",
                      "const unsigned designed_page_count = sizeof(designed_pages) / sizeof(designed_pages[0]);", ""])


if __name__ == "__main__":
    if "--open" in sys.argv:
        threading.Timer(1, webbrowser.open, args=("http://127.0.0.1:5055",)).start()
    app.run(host="127.0.0.1", port=5055, debug=False)

