"""Exercise the same validation and export routes used by the browser."""
import base64
import io
import json
import tempfile
import unittest
from pathlib import Path
import zipfile

from app import PAGE_NAMES, app, color


class DesignerTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.directory = Path(temp.name) / "generated"
        self.addCleanup(app.config.update, OUTPUT_DIR=app.config["OUTPUT_DIR"])
        app.config["OUTPUT_DIR"] = self.directory
        self.client = app.test_client()
        self.widget = dict(kind="Button", x=1, y=2, w=120, h=44, text="VOLUME +",
                           fg="#ffffff", bg="#000000", scale=2, align="center",
                           bind="", action="VOLUME_UP", value=50, points=[0, 100])
        self.project = dict(version=1, name="Test", screens=[
            dict(name="Home", bg="#101525", widgets=[self.widget]),
            dict(name="Blank", bg="#000000", widgets=[])])

    def export(self):
        response = self.client.post("/export", json=self.project)
        self.assertEqual(response.status_code, 200)
        self.assertEqual(response.get_json()["directory"], "components/service/ui/generated")
        design = self.directory / "design.json"
        self.assertEqual(json.loads(design.read_text(encoding="utf-8")), self.project)
        return (self.directory / "layout.c").read_text(encoding="utf-8")

    def test_download_leaves_files_alone(self):
        response = self.client.post("/download", json=self.project)
        buf = io.BytesIO(base64.b64decode(response.get_json()["archive"]))
        with zipfile.ZipFile(buf) as archive:
            self.assertIsNone(archive.testzip())
            self.assertEqual(json.loads(archive.read("design.json")), self.project)
            self.assertIn("layout.c", archive.namelist())
        self.assertFalse(self.directory.exists())

    def test_invalid_export_preserves_previous_files(self):
        self.export()
        before = {p: p.read_bytes() for p in self.directory.iterdir()}
        self.widget["x"] = -1
        self.assertEqual(self.client.post("/export", json=self.project).status_code, 400)
        self.assertEqual(before, {p: p.read_bytes() for p in self.directory.iterdir()})

    def test_event_and_navigation(self):
        self.assertIn("UI_VOLUME_UP", self.export())
        self.widget["action"] = "screen:1"
        code = self.export()
        self.assertIn(".target = 1", code)
        self.assertIn("const unsigned designed_page_count", code)

    def test_parameter(self):
        self.widget.update(kind="Label", bind="DEVICE_NAME")
        code = self.export()
        self.assertIn("PARAM_DEVICE_NAME", code)
        self.assertNotIn("UI_VOLUME_UP", code)

    def test_invalid_input(self):
        for key, value in [("x", 121), ("h", 0), ("bind", "BAD_KEY"),
                           ("text", '";'), ("points", [0]), ("scale", True),
                           ("action", "screen:2"), ("bg", "#abcdef00")]:
            with self.subTest(key=key):
                original = self.widget[key]
                self.widget[key] = value
                for route in ["/validate", "/export"]:
                    self.assertEqual(self.client.post(route, json=self.project).status_code, 400)
                self.widget[key] = original

    def test_device_pages(self):
        root = self.directory.parent / "pages"
        self.addCleanup(app.config.update, PAGE_DIR=app.config["PAGE_DIR"])
        app.config["PAGE_DIR"] = root
        self.project["screens"][1:1] = [
            dict(name=name, bg="#101525", widgets=[]) for name in PAGE_NAMES[1:-1]]
        self.project["screens"][PAGE_NAMES.index("connection")]["widgets"] = [
            dict(self.widget, action="WIFI_SCAN", text="SCAN")]
        for index, name in enumerate(PAGE_NAMES):
            page = self.project["screens"][index]
            page["source"] = name
            (root / name).mkdir(parents=True)
            (root / name / "page.json").write_text(json.dumps(page), encoding="utf-8")
        pages = self.client.get("/pages").get_json()
        self.assertEqual(pages["screens"], self.project["screens"])
        pages["screens"][0]["name"] = "Unsaved"
        pages["screens"][-1]["widgets"] = [
            dict(self.widget, action="TARGET_3", bind="DIAG_TARGET_3"),
            dict(self.widget, action="AUDIO", bind="DIAG_AUDIO")]
        self.assertEqual(self.client.post("/pages/dianogstic", json=pages).status_code, 200)
        self.project = self.client.get("/pages").get_json()
        self.assertEqual(self.project["screens"][0]["name"], "Home")
        self.assertEqual(self.project["screens"][-1], pages["screens"][-1])
        code = self.export()
        self.assertIn("UI_WIFI_SCAN", code)
        self.assertIn("UI_TARGET_3", code)
        self.assertIn("DIAG_AUDIO", code)
        pages["screens"].reverse()
        self.assertEqual(self.client.post("/pages/home", json=pages).status_code, 400)
        self.assertEqual(self.client.post("/pages/unknown", json=pages).status_code, 404)

    def test_editor_receives_device_page_order(self):
        html = self.client.get("/").get_data(as_text=True)
        self.assertIn('"sources": ' + json.dumps(PAGE_NAMES), html)

    def test_colors(self):
        self.assertEqual([color(s) for s in ["#ff0000", "#00ff00", "#0000ff"]],
                         ["0xf800", "0x7e0", "0x1f"])


if __name__ == "__main__":
    unittest.main()
