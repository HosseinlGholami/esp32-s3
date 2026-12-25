// Port of core_fsm.c + designed_ui.c's navigation/draft logic, for clicking through
// real page.json screens without flashing hardware. Mirrors the C source structurally
// so the two can be compared line-by-line; it is not generated from it.
"use strict";

const LCD_W = 240, LCD_H = 320;
const KEYBOARD_Y = 164, KEYBOARD_H = 156;
const SWIPE_THRESHOLD = 60;

// Page indices, matching components/logic/core-fsm/include/core_fsm.h.
const CORE_PAGE_HOME = 0, CORE_PAGE_SETTINGS = 1, CORE_PAGE_CONNECTION = 2,
      CORE_PAGE_UPDATE_RATE = 3, CORE_PAGE_DIAGNOSTICS = 4;

// Splice indices, matching designed_ui.c's CONNECTION_*/HOME_CHART_INDEX constants.
const CONNECTION_SSID_INDEX = 4, CONNECTION_PASSWORD_INDEX = 6,
      CONNECTION_OTA_URL_INDEX = 8, CONNECTION_OTA_SERVER_INDEX = 10;
const HOME_CHART_INDEX = 5;

const PICKER_ROWS = 5, PICKER_TOP = 40, PICKER_HEIGHT = 46, PICKER_BAR = 276;

// Mock scan result, standing in for a real esp_wifi scan - this demos the picker UI,
// not real radio behavior.
const MOCK_NETWORKS = [
  { ssid: "Lab", rssi: -42, secured: true },
  { ssid: "MiXeD", rssi: -51, secured: true },
  { ssid: "Guest", rssi: -67, secured: false },
  { ssid: "Office5G", rssi: -58, secured: true },
  { ssid: "Neighbor", rssi: -80, secured: true },
  { ssid: "FreeWifi", rssi: -72, secured: false },
];

const KEY_DONE = "DONE", KEY_CANCEL = "CANCEL", KEY_SHIFT = "SHIFT", KEY_BACKSPACE = "BACKSPACE";
const KEYBOARD_KEYS = [
  ..."qwertyuiop".split("").map((c, i) => ({ x: i * 24, y: 0, w: 24, h: 24, code: c })),
  ..."asdfghjkl-".split("").map((c, i) => ({ x: i * 24, y: 24, w: 24, h: 24, code: c })),
  ..."zxcvbnm_.!".split("").map((c, i) => ({ x: i * 24, y: 48, w: 24, h: 24, code: c })),
  ..."1234567890".split("").map((c, i) => ({ x: i * 24, y: 72, w: 24, h: 24, code: c })),
  { x: 0, y: 96, w: 48, h: 32, code: KEY_SHIFT, label: "SHIFT" },
  { x: 48, y: 96, w: 96, h: 32, code: " ", label: "SPACE" },
  { x: 144, y: 96, w: 96, h: 32, code: KEY_BACKSPACE, label: "DEL" },
  { x: 0, y: 128, w: 120, h: 28, code: KEY_CANCEL, label: "CANCEL" },
  { x: 120, y: 128, w: 120, h: 28, code: KEY_DONE, label: "DONE" },
];

// Mirrors param.c's schema defaults relevant to the UI (full numeric bounds aren't
// needed here; the simulator only models what's visibly bound on screen).
const PARAM_DEFAULTS = {
  DEVICE_NAME: "ES3C28P",
  WIFI_SSID: "Lab",
  WIFI_PASSWORD: "sample-key",
  OTA_URL: "",
  OTA_SERVER: "",
  SPEAKER_VOLUME: 100,
  MARKET_POLL_S: 60,
};
const RATE_MIN = 15, RATE_MAX = 600, RATE_STEP = 15;

class Sim {
  constructor(pages) {
    this.pages = pages; // array of {bg,name,source,widgets[]} from /pages
    this.params = { ...PARAM_DEFAULTS };
    this.page = CORE_PAGE_HOME;
    this.wifi = { state: "OFF", rssi: 0 }; // OFF | CONNECTING | CONNECTED | FAILED
    this.market = { state: "IDLE", gold: 0, silver: 0, chart: null };
    this.wifiDraft = null;
    this.otaDraft = null;
    this.keyboard = null; // {fieldIndex, buf, shift} while open
    this.picker = null; // {firstNetwork} while the network picker overlay is open
    this.networks = { state: "IDLE", entries: [] }; // IDLE | BUSY | READY | ERROR
    this.log = [];
    this.editingLive = {}; // fieldIndex -> live text, cleared on commit
  }

  note(msg) {
    this.log.unshift(msg);
    this.log = this.log.slice(0, 40);
  }

  // --- navigation, mirrors core_fsm.c's navigate() ---
  navigate(dest) {
    if (dest < 0 || dest >= this.pages.length) return false;
    this.page = dest;
    if (dest === CORE_PAGE_CONNECTION) {
      this.wifiDraft = { ssid: this.params.WIFI_SSID, password: this.params.WIFI_PASSWORD, dirty: false };
      this.otaDraft = { url: this.params.OTA_URL, server: this.params.OTA_SERVER, dirty: false };
      this.editingLive = {};
    }
    this.note(`NAVIGATE -> ${this.pages[dest].name}`);
    return true;
  }

  // --- dispatch, mirrors core_fsm.c's handle_diagnostics() ---
  dispatch(event, payload) {
    switch (event) {
      case "NAVIGATE":
        return this.navigate(payload.page);
      case "WIFI_SAVE": {
        this.params.WIFI_SSID = this.wifiDraft.ssid;
        this.params.WIFI_PASSWORD = this.wifiDraft.password;
        this.params.OTA_URL = this.otaDraft.url;
        this.params.OTA_SERVER = this.otaDraft.server;
        this.wifiDraft.dirty = this.otaDraft.dirty = false;
        this.note(`SAVE connection: ssid="${this.params.WIFI_SSID}"`);
        if (this.params.WIFI_SSID) this.simulateConnect();
        else this.wifi = { state: "OFF", rssi: 0 };
        return true;
      }
      case "WIFI_CANCEL":
        this.wifiDraft.dirty = this.otaDraft.dirty = false;
        this.note("CANCEL connection edits");
        this.navigate(CORE_PAGE_CONNECTION); // reload, mirroring core_fsm.c's navigate(active_page)
        return true;
      case "WIFI_SCAN":
        this.simulateScan();
        return true;
      case "WIFI_SELECT": {
        const ap = this.networks.entries[payload.index];
        if (!ap) return false;
        if (!ap.secured || this.wifiDraft.ssid !== ap.ssid) this.wifiDraft.password = "";
        this.wifiDraft.ssid = ap.ssid;
        this.wifiDraft.dirty = true;
        this.note(`SELECT network "${ap.ssid}"`);
        return true;
      }
      case "RATE_DOWN":
        this.params.MARKET_POLL_S = Math.max(RATE_MIN, this.params.MARKET_POLL_S - RATE_STEP);
        return true;
      case "RATE_UP":
        this.params.MARKET_POLL_S = Math.min(RATE_MAX, this.params.MARKET_POLL_S + RATE_STEP);
        return true;
      default:
        return false;
    }
  }

  // Mocked scan result, since there is no real radio here - the point is to demo the
  // picker UI (pagination, select-to-autofill), not a real esp_wifi scan.
  simulateScan() {
    this.networks = { state: "BUSY", entries: [] };
    this.note("WIFI scan started (mocked)");
    setTimeout(() => {
      this.networks = { state: "READY", entries: MOCK_NETWORKS };
      this.note(`WIFI scan found ${MOCK_NETWORKS.length} networks (mocked)`);
      if (this.picker) this.redrawCb && this.redrawCb();
    }, 400);
  }

  // Mocked connection outcome, since there is no real radio here - the point is to
  // demo the UI states (CONNECTING -> CONNECTED/FAILED), not to join a real network.
  simulateConnect() {
    this.wifi = { state: "CONNECTING", rssi: 0 };
    this.note("WIFI connecting (mocked)...");
  }
  forceWifiState(state) {
    this.wifi = state === "CONNECTED" ? { state, rssi: -54 } : { state, rssi: 0 };
    this.note(`WIFI forced -> ${state}`);
    if (state === "CONNECTED" && this.market.state === "IDLE") this.simulateMarket();
  }
  simulateMarket() {
    this.market = {
      state: "OK", gold: 249364, silver: 3944,
      chart: Array.from({ length: 40 }, (_, i) => Math.round(30 + 40 * Math.sin(i / 6) + i)),
    };
    this.note("MARKET prices fetched (mocked)");
  }
  forceMarketState(state) {
    if (state === "OK") this.simulateMarket();
    else { this.market.state = state; this.note(`MARKET forced -> ${state}`); }
  }

  // --- content(), mirrors designed_ui.c ---
  content(w) {
    if (w.kind === "Textfield") {
      const live = this.editingLive[w._index];
      const text = live !== undefined ? live : (w._buffer || "");
      return w._mask ? "-".repeat(text.length) : text;
    }
    if (!w.bind) return w.text;
    switch (w.bind) {
      case "DIAG_WIFI":
        if (this.wifi.state === "CONNECTING") return "WIFI CONNECTING";
        if (this.wifi.state === "CONNECTED") return `WIFI OK ${this.wifi.rssi}DBM`;
        if (this.wifi.state === "FAILED") return "WIFI FAILED";
        return "WIFI OFF";
      case "DIAG_GOLD":
        return this.market.state === "IDLE" ? "GOLD -- T" : this.toman(this.market.gold);
      case "DIAG_SILVER":
        return this.market.state === "IDLE" ? "SILVER -- T" : this.toman(this.market.silver);
      case "MARKET_POLL_S":
        return String(this.params.MARKET_POLL_S);
      default:
        return this.params[w.bind] !== undefined ? String(this.params[w.bind]) : w.text;
    }
  }
  toman(n) {
    return String(n).replace(/\B(?=(\d{3})+(?!\d))/g, ",") + " T";
  }

  // --- the Connection page's runtime splice, mirrors designed_ui.c's connection_page() ---
  connectionWidgets() {
    const base = this.pages[CORE_PAGE_CONNECTION].widgets;
    const splice = (i, buf, mask) => ({ ...base[i], kind: "Textfield", _index: i, _buffer: buf, _mask: !!mask });
    return base.map((w, i) => {
      if (i === CONNECTION_SSID_INDEX) return splice(i, this.wifiDraft.ssid, false);
      if (i === CONNECTION_PASSWORD_INDEX) return splice(i, this.wifiDraft.password, true);
      if (i === CONNECTION_OTA_URL_INDEX) return splice(i, this.otaDraft.url, false);
      if (i === CONNECTION_OTA_SERVER_INDEX) return splice(i, this.otaDraft.server, false);
      return w;
    });
  }
  homeWidgets() {
    const base = this.pages[CORE_PAGE_HOME].widgets;
    if (!this.market.chart) return base;
    return base.map((w, i) => (i === HOME_CHART_INDEX ? { ...w, points: this.market.chart } : w));
  }
  activeWidgets() {
    if (this.page === CORE_PAGE_CONNECTION) return this.connectionWidgets();
    if (this.page === CORE_PAGE_HOME) return this.homeWidgets();
    return this.pages[this.page].widgets;
  }

  // --- keyboard, mirrors designed_ui.c's open_keyboard/keyboard_hit/close_keyboard ---
  openKeyboard(fieldIndex, current) {
    this.keyboard = { fieldIndex, buf: current || "", shift: false };
    this.editingLive[fieldIndex] = this.keyboard.buf;
  }
  keyPress(code) {
    const kb = this.keyboard;
    if (!kb) return;
    if (code === KEY_DONE || code === KEY_CANCEL) {
      if (code === KEY_DONE) this.commitField(kb.fieldIndex, kb.buf);
      delete this.editingLive[kb.fieldIndex];
      this.keyboard = null;
      return;
    }
    if (code === KEY_SHIFT) { kb.shift = !kb.shift; return; }
    if (code === KEY_BACKSPACE) { kb.buf = kb.buf.slice(0, -1); }
    else { kb.buf += kb.shift ? code.toUpperCase() : code; }
    this.editingLive[kb.fieldIndex] = kb.buf;
  }
  commitField(index, text) {
    if (index === CONNECTION_SSID_INDEX) { this.wifiDraft.ssid = text; this.wifiDraft.dirty = true; }
    else if (index === CONNECTION_PASSWORD_INDEX) { this.wifiDraft.password = text; this.wifiDraft.dirty = true; }
    else if (index === CONNECTION_OTA_URL_INDEX) { this.otaDraft.url = text; this.otaDraft.dirty = true; }
    else if (index === CONNECTION_OTA_SERVER_INDEX) { this.otaDraft.server = text; this.otaDraft.dirty = true; }
    this.note(`FIELD[${index}] = "${text}"`);
  }

  // --- network picker, mirrors designed_ui.c's draw_picker()/picker_hit() ---
  openPicker() {
    this.picker = { firstNetwork: 0 };
    if (this.networks.state === "IDLE") this.simulateScan();
  }
  pickerHit(x, y) {
    const count = this.networks.state === "READY" ? this.networks.entries.length : 0;
    if (y >= PICKER_BAR) {
      if (x < 60) { this.picker = null; return; }
      if (x < 120) { if (this.picker.firstNetwork) this.picker.firstNetwork -= PICKER_ROWS; return; }
      if (x < 180) { if (this.picker.firstNetwork + PICKER_ROWS < count) this.picker.firstNetwork += PICKER_ROWS; return; }
      if (this.networks.state !== "BUSY") { this.picker.firstNetwork = 0; this.simulateScan(); }
      return;
    }
    if (this.networks.state === "READY" && y >= PICKER_TOP && y < PICKER_TOP + PICKER_HEIGHT * PICKER_ROWS) {
      const index = this.picker.firstNetwork + Math.floor((y - PICKER_TOP) / PICKER_HEIGHT);
      if (index < count) {
        this.dispatch("WIFI_SELECT", { index });
        this.picker = null;
      }
    }
  }

  // --- hit testing, mirrors designed_ui.c's activate()/keyboard_hit() ---
  hit(x, y) {
    if (this.picker) { this.pickerHit(x, y); return; }
    if (this.keyboard) {
      const ky = y - KEYBOARD_Y;
      if (ky < 0) return;
      for (const k of KEYBOARD_KEYS) {
        if (x >= k.x && x < k.x + k.w && ky >= k.y && ky < k.y + k.h) {
          this.keyPress(k.code);
          return;
        }
      }
      return;
    }
    const widgets = this.activeWidgets();
    for (let i = widgets.length - 1; i >= 0; --i) {
      const w = widgets[i];
      if (x < w.x || x >= w.x + w.w || y < w.y || y >= w.y + w.h) continue;
      if (w.kind === "Textfield") { this.openKeyboard(w._index, w._buffer); return; }
      if (w.action && w.action.startsWith("screen:")) { this.dispatch("NAVIGATE", { page: Number(w.action.slice(7)) }); return; }
      if (w.action === "WIFI_SCAN") { this.openPicker(); return; }
      if (w.action === "WIFI_SAVE") { this.dispatch("WIFI_SAVE"); return; }
      if (w.action === "WIFI_CANCEL") { this.dispatch("WIFI_CANCEL"); return; }
      if (w.action === "RATE_DOWN") { this.dispatch("RATE_DOWN"); return; }
      if (w.action === "RATE_UP") { this.dispatch("RATE_UP"); return; }
      return;
    }
  }
  // Left swipe on Home opens the Settings menu. Mirrors designed_ui_poll()'s swipe
  // tracking: only fires past SWIPE_THRESHOLD, mostly-horizontal motion.
  swipe(dx, dy) {
    if (this.page !== CORE_PAGE_HOME) return false;
    if (Math.abs(dy) > Math.abs(dx)) return false;
    if (dx > -SWIPE_THRESHOLD) return false;
    this.dispatch("NAVIGATE", { page: CORE_PAGE_SETTINGS });
    return true;
  }
}
