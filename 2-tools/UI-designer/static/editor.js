"use strict";
const $ = (s) => document.querySelector(s);
// Inline icons keep the editor usable without a network connection.
const paths = {
  folder: "M3 19V5h7l2 3h9v11z",
  down: "m6 9 6 6 6-6",
  up: "m6 15 6-6 6 6",
  undo: "M9 5 3 11l6 6M4 11h10q6 0 6 7",
  redo: "m15 5 6 6-6 6M20 11H10q-6 0-6 7",
  play: "M6 4v16l13-8z",
  code: "m7 6-6 6 6 6m10-12 6 6-6 6M14 4l-4 16",
  grid: "M4 4h16v16H4zM12 4v16M4 12h16",
  screens: "M4 3h13v15H4zM8 21h12V7",
  plus: "M5 12h14M12 5v14",
  minus: "M5 12h14",
  chip: "M5 5h14v14H5zM9 9h6v6H9zM9 2v3m6-3v3M9 19v3m6-3v3M2 9h3m-3 6h3m14-6h3m-3 6h3",
  Label: "M4 7V4h16v3M12 4v16m-4 0h8",
  Button: "M4 5h16q2 0 2 2v9H4q-2 0-2-2V7q0-2 2-2M9 10h6M13 13l1 8 2-3 4-1z",
  Panel: "M3 4h18v16H3zM3 9h18",
  Bar: "M2 8h20v8H2zM5 11v2m3-2v2m3-2v2m3-2v2",
  Chart: "M3 3v17h18M6 15l5-6 4 3 6-8",
  Line: "M4 19 20 5",
  copy: "M8 8h12v13H8zM4 15V4h11",
  trash: "M3 6h18M6 6l1 15h10l1-15M9 6V3h6v3m-5 4v7m4-7v7",
};
function icon(k) {
  return (
    '<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.7" stroke-linecap="round" stroke-linejoin="round"><path d="' +
    paths[k] +
    '"/></svg>'
  );
}
document.querySelectorAll("i[data-i]").forEach((i) => (i.innerHTML = icon(i.dataset.i)));
const dark = "#101525",
  card = "#1C2439",
  white = "#F4F6FF",
  mint = "#43E4AD",
  muted = "#A4AEC8",
  violet = "#7254EF";
const points = [
  17, 22, 18, 27, 24, 34, 32, 49, 41, 46, 29, 25, 30, 26, 38, 34, 53, 48, 57, 51, 60, 55, 72, 78,
  67, 70, 59, 61, 49, 53, 45, 58, 68, 65, 75, 73, 91, 85, 89,
];
function widget(
  kind,
  x,
  y,
  w,
  h,
  text = "",
  fg = white,
  bg = dark,
  scale = 1,
  align = "center",
  extra = {},
) {
  return {
    kind,
    x,
    y,
    w,
    h,
    text,
    fg,
    bg,
    scale,
    align,
    value: 65,
    points: [...points],
    bind: "",
    action: "",
    ...extra,
  };
}
function screen(name) {
  return { name, bg: dark, widgets: [] };
}
function example() {
  const home = screen("Dashboard"),
    audio = screen("Audio controls");
  home.widgets = [
    widget("Label", 12, 10, 120, 18, "MARKET WATCH", white, dark, 1, "left"),
    widget("Label", 168, 10, 60, 18, "12:48", muted, dark, 1, "right"),
    widget("Panel", 10, 38, 220, 172, "", white, card),
    widget("Label", 22, 48, 80, 18, "BTC / USD", muted, card, 1, "left"),
    widget("Label", 142, 48, 76, 18, "+3.26%", mint, card, 1, "right"),
    widget("Label", 22, 72, 196, 30, "$97,842.50", white, card, 3, "left"),
    widget("Chart", 22, 110, 196, 64, "", mint, card),
    widget("Label", 22, 182, 196, 16, "1H       6H       1D       1W", muted, card),
    widget("Panel", 10, 218, 220, 40, "", white, card),
    widget("Label", 22, 227, 75, 22, "GOLD", "#FFC966", card, 2, "left"),
    widget("Label", 102, 227, 116, 22, "$2,684.30", white, card, 2, "right"),
    widget("Button", 10, 266, 220, 44, "AUDIO  >", white, violet, 2, "center", {
      action: "screen:1",
    }),
  ];
  audio.widgets = [
    widget("Label", 10, 10, 220, 30, "AUDIO", white, dark, 2),
    widget("Label", 10, 55, 160, 20, "VOLUME", muted, dark, 2, "left"),
    widget("Label", 170, 55, 60, 20, "100", white, dark, 2, "right", { bind: "SPEAKER_VOLUME" }),
    widget("Bar", 10, 85, 220, 9, "", mint, card, 1, "center", { bind: "SPEAKER_VOLUME" }),
    ...["VOLUME_DOWN", "VOLUME_UP", "TONE", "CLEAR"].map((action, i) =>
      widget(
        "Button",
        10 + 114 * (i % 2),
        112 + 60 * Math.floor(i / 2),
        106,
        48,
        ["-", "+", "TONE", "CLEAR"][i],
        white,
        card,
        2,
        "center",
        { action },
      ),
    ),
    widget("Button", 10, 266, 220, 44, "< BACK", white, violet, 2, "center", {
      action: "screen:0",
    }),
  ];
  return { version: 1, name: "Market monitor", screens: [home, audio] };
}
// The document is plain JSON. Selection, history and preview state stay local.
const canvas = $("canvas"),
  ctx = canvas.getContext("2d"),
  device = $("#device");
const clamp = (v, l, h) => Math.max(l, Math.min(v, h));
const key = "es3c28p.designer.v1";
let onDisk = [];
const dirtyPages = () =>
  deviceProject() ? project.screens.filter((s, i) => JSON.stringify(s) !== onDisk[i]) : [];
function showStatus() {
  if (!deviceProject()) return;
  const dirty = dirtyPages();
  $("#saved").textContent = dirty.length ? dirty.length + " unsaved" : "Saved to disk";
}
window.addEventListener("beforeunload", (e) => {
  if (dirtyPages().length) {
    e.preventDefault();
    e.returnValue = true;
  }
});
// A running Flask instance may still serve the earlier template until restarted.
const sources = cfg.sources ?? ["home", "settings-menu", "connection", "update-rate", "dianogstic"];
const deviceProject = () =>
  project.screens.length === sources.length && sources.every((s, i) => project.screens[i].source === s);
let taps = [0, 0, 0, 0, 0],
  audio = "RECORD",
  level = 0,
  audioTimer,
  xy = [0, 0];

function previewText(w) {
  if (!preview) return w.text;
  switch (w.bind) {
    case "SPEAKER_VOLUME":
      return String(volume);
    case "DIAG_TAPS":
      return "TAPS " + taps.reduce((a, b) => a + b, 0) + "/15";
    case "DIAG_RAW":
      return "RAW " + xy.join(" ");
    case "DIAG_XY":
      return "XY  " + xy.join(" ");
    case "DIAG_AUDIO":
      return audio;
    default:
      return w.text;
  }
}
function simulate(action) {
  if (action.startsWith("TARGET_")) {
    const i = Number(action.slice(-1)) - 1;
    taps[i] = Math.min(3, taps[i] + 1);
    return;
  }
  if (action === "CLEAR") {
    clearTimeout(audioTimer);
    audio = "RECORD";
    level = 0;
    return;
  }
  if (action === "AUDIO") action = audio === "PLAY" ? "PLAY" : "RECORD";
  if (action === "PLAY" ? audio !== "PLAY" : audio !== "RECORD") return;
  if (!["TONE", "PLAY", "RECORD"].includes(action)) return;
  clearTimeout(audioTimer);
  audio = { TONE: "TESTING", PLAY: "PLAYING", RECORD: "REC 2S" }[action];
  level = 65;
  audioTimer = setTimeout(() => {
    audio = action === "RECORD" ? "PLAY" : "RECORD";
    level = 0;
    draw();
    if (audio === "PLAY")
      audioTimer = setTimeout(() => {
        audio = "RECORD";
        draw();
      }, 30000);
  }, 2000);
}
let project = example(),
  page = 0,
  selected = -1,
  zoom = 1,
  snap = false,
  preview = false,
  drag = null;
let undo = [],
  redo = [],
  timer,
  origin,
  volume = 100;
const current = () => project.screens[page],
  list = () => current().widgets,
  active = () => list()[selected];
const state = () => JSON.stringify([project, page, selected]);
function toast(s) {
  $("#toast").textContent = s;
  $("#toast").hidden = false;
  clearTimeout(timer);
  timer = setTimeout(() => ($("#toast").hidden = true), 2900);
}
function persist() {
  try {
    if (!deviceProject()) localStorage.setItem(key, JSON.stringify(project));
    $("#saved").textContent = deviceProject() ? "Edited in browser" : "Saved locally";
  } catch {
    $("#saved").textContent = "Save JSON to keep changes";
  }
}
function commit(before) {
  if (before !== state()) {
    undo.push(before);
    if (undo.length > 80) undo.shift();
    redo = [];
    persist();
  }
  refresh();
}
function edit(fn) {
  const before = state();
  fn();
  commit(before);
}
function historyStep(from, to) {
  if (preview || !from.length) return;
  to.push(state());
  [project, page, selected] = JSON.parse(from.pop());
  persist();
  refresh();
}
function rgb(hex) {
  const n = parseInt(hex.slice(1), 16);
  return (
    "rgb(" +
    [((n >> 19) * 255) / 31, (((n >> 10) & 63) * 255) / 63, (((n >> 3) & 31) * 255) / 31].join(
      ",",
    ) +
    ")"
  );
}
// Keep glyph, chart and clipping arithmetic in sync with components/service/ui/designed_ui.c.
function paint(w) {
  const { kind, x, y, h, scale: s } = w,
    width = w.w;
  ctx.fillStyle = rgb(kind === "Line" ? w.fg : w.bg);
  ctx.fillRect(x, y, width, h);
  ctx.fillStyle = rgb(w.fg);
  if (kind === "Label" || kind === "Button") {
    let text = previewText(w);
    text = text.slice(0, Math.floor(width / (6 * s)));
    let left =
      x +
      Math.floor(
        ((width - text.length * 6 * s) * ["left", "center", "right"].indexOf(w.align)) / 2,
      );
    const top = y + Math.trunc((h - 7 * s) / 2);
    ctx.save();
    ctx.beginPath();
    ctx.rect(x, y, width, h);
    ctx.clip();
    for (const c of text) {
      cfg.font[c]?.forEach((bits, col) => {
        for (let r = 0; r < 7; r++)
          if (bits & (1 << r)) ctx.fillRect(left + col * s, top + r * s, s, s);
      });
      left += 6 * s;
    }
    if (preview && w.bind.startsWith("DIAG_TARGET_")) {
      const n = taps[Number(w.bind.slice(-1)) - 1];
      for (let j = 0; j < n; j++)
        ctx.fillRect(x + Math.floor(width / 2) - 13 + j * 10, y + h - 8, 6, 3);
    }
    ctx.restore();
  } else if (kind === "Bar") {
    const value =
      preview && w.bind === "DIAG_LEVEL"
        ? level
        : preview && w.bind === "SPEAKER_VOLUME"
          ? volume
          : w.value;
    ctx.fillRect(x, y, Math.floor((width * value) / 100), h);
  } else if (kind === "Chart") {
    let prev;
    for (let i = 0; i < width; i++) {
      const span = Math.max(1, width - 1),
        t = i * (w.points.length - 1),
        idx = Math.floor(t / span),
        f = t % span;
      const n = w.points[idx] * (span - f) + (w.points[idx + 1] || 0) * f;
      const pos = h - 1 - Math.floor((n * (h - 1)) / (span * 100));
      prev ??= pos;
      const top = Math.max(0, Math.min(prev, pos) - 1);
      ctx.fillRect(x + i, y + top, 1, 1 + Math.max(prev, pos) - top);
      prev = pos;
    }
  }
}
function draw() {
  ctx.fillStyle = rgb(current().bg);
  ctx.fillRect(0, 0, 240, 320);
  list().forEach(paint);
  const w = active(),
    box = $("#selection");
  box.hidden = !w || preview;
  if (!box.hidden) {
    Object.assign(box.style, {
      left: w.x * zoom + "px",
      top: w.y * zoom + "px",
      width: w.w * zoom + "px",
      height: w.h * zoom + "px",
    });
    box.querySelector("b").textContent = w.w + " × " + w.h;
  }
  $("#mesh").hidden = !snap || preview;
  $("#mesh").style.backgroundSize = 4 * zoom + "px " + 4 * zoom + "px";
}
function resize(next) {
  const area = $("#stage");
  zoom = clamp(
    next || Math.min((area.clientWidth - 76) / 240, (area.clientHeight - 76) / 320),
    0.5,
    4,
  );
  device.style.width = 240 * zoom + "px";
  device.style.height = 320 * zoom + "px";
  $("#zoom").textContent = Math.round(100 * zoom) + "%";
  draw();
}
function button(parent, k, label, fn, title = label) {
  const b = document.createElement("button");
  b.innerHTML = "<i>" + icon(k) + "</i><span></span>";
  b.lastChild.textContent = label;
  b.title = title;
  b.onclick = fn;
  parent.append(b);
  return b;
}
function add(kind, x, y) {
  if (preview) return;
  if (list().length >= 80) return toast("This screen already has 80 widgets");
  const [width, h] = [
    [108, 24],
    [120, 44],
    [140, 80],
    [152, 10],
    [180, 70],
    [160, 2],
  ][cfg.kinds.indexOf(kind)];
  const bg =
    kind === "Button" ? violet : ["Panel", "Chart", "Bar"].includes(kind) ? card : current().bg;
  const w = widget(
    kind,
    clamp(Math.round((x ?? 120) - width / 2), 0, 240 - width),
    clamp(Math.round((y ?? 160) - h / 2), 0, 320 - h),
    width,
    h,
    ["Label", "Button"].includes(kind) ? kind.toUpperCase() : "",
    ["Bar", "Chart"].includes(kind) ? mint : white,
    bg,
    2,
  );
  edit(() => {
    selected = list().push(w) - 1;
  });
}
for (const k of cfg.kinds) {
  const b = button($("#palette"), k, k, () => add(k));
  b.draggable = true;
  b.ondragstart = (e) => e.dataTransfer.setData("text/plain", k);
}
function choose(i) {
  selected = i;
  refresh();
}
function refresh() {
  showStatus();
  $("#projectName").textContent = project.name;
  $("#pages").replaceChildren(...project.screens.map((p, i) => new Option(p.name, i)));
  $("#pages").value = page;
  $("#savePage").hidden = preview || !deviceProject();
  $("#savePage").title = "Save 3-front-end/" + current().source + "/page.json";
  $("#undo").disabled = preview || !undo.length;
  $("#redo").disabled = preview || !redo.length;
  $("#lower").disabled = preview || selected <= 0;
  $("#raise").disabled = preview || selected < 0 || selected === list().length - 1;
  $("#layers").replaceChildren();
  $("#count").textContent = list().length;
  list().forEach((w, i) => {
    const b = button($("#layers"), w.kind, w.text || w.kind, () => choose(i));
    b.classList.toggle("active", i === selected);
    b.disabled = preview;
    $("#layers").prepend(b);
  });
  document
    .querySelectorAll("#palette button,#addPage,#fileBtn,#grid,#pages")
    .forEach((b) => (b.disabled = preview));
  $("#addPage").disabled = preview || deviceProject();
  inspect();
  draw();
}
function div(parent, cls = "", tag = "div") {
  const node = document.createElement(tag);
  node.className = cls;
  parent.append(node);
  return node;
}
function section(title) {
  const node = div($("#inspector"), "", "section");
  div(node, "", "h2").textContent = title;
  return node;
}
// Inspector inputs update the display live and commit one undo step per change.
function field(parent, obj, k, label, type = "text", opts = []) {
  const wrap = div(parent, "", "label");
  wrap.textContent = label;
  const row = div(wrap, "row");
  const input = div(row, "", type === "select" ? "select" : "input");
  input.id = "prop-" + k;
  if (type === "select") for (const [v, t] of opts) input.add(new Option(t, v));
  else input.type = type;
  if (type === "number") [input.min, input.max] = opts;
  input.value = obj[k];
  let hex;
  if (type === "color") {
    hex = div(row, "", "input");
    hex.value = obj[k];
    hex.maxLength = 7;
    hex.onchange = () => {
      if (/^#[a-f0-9]{6}$/i.test(hex.value)) edit(() => (obj[k] = hex.value));
      else hex.value = obj[k];
    };
  }
  let before;
  function change() {
    before ??= state();
    let v = input.value;
    if (type === "number") v = clamp(Math.round(Number(v)), ...opts);
    if (k === "text") {
      const caret = input.selectionStart;
      v = Array.from(v.toUpperCase())
        .filter((c) => cfg.font[c])
        .join("")
        .slice(0, 64);
      if (v !== input.value.toUpperCase())
        toast("Unsupported character or text longer than 64 characters");
      input.value = v;
      input.setSelectionRange(caret, caret);
    }
    if (k === "name") v = v.trim().slice(0, 48) || "Screen";
    if (k === "points") {
      v = v.split(",").map((n) => Number(n.trim()));
      if (
        v.length < 2 ||
        v.length > 64 ||
        v.some((n) => !Number.isInteger(n) || n < 0 || n > 100)
      ) {
        toast("Enter 2–64 comma-separated values from 0 to 100");
        input.value = obj[k];
        return;
      }
    }
    obj[k] = v;
    if (hex) hex.value = v;
    draw();
  }
  if (k !== "name" && k !== "points" && type !== "select") input.oninput = change;
  input.onchange = () => {
    change();
    commit(before);
  };
  input.onkeydown = (e) => {
    if (e.key === "Enter") input.blur();
  };
}
function inspect() {
  const root = $("#inspector"),
    w = active();
  root.replaceChildren();
  if (preview) {
    const sec = section("Touch preview");
    div(sec, "", "p").textContent =
      "Tap a button to navigate or simulate a core event. Volume starts at 100. Other parameters show sample values. No commands reach the device.";
    div(sec, "", "p").textContent = "Press Esc to return to editing.";
    return;
  }
  if (!w) {
    const sec = section("Screen");
    field(sec, current(), "name", "Name");
    field(sec, current(), "bg", "Background", "color");
    div(sec, "", "p").textContent =
      "Drag a widget onto the display or click one to place it in the center. Select a layer to edit its properties.";
    if (project.screens.length > 1 && !deviceProject())
      button(sec, "trash", "Delete screen", removePage);
    return;
  }
  const head = section("");
  head.replaceChildren();
  const bar = div(head, "row");
  div(bar, "", "i").innerHTML = icon(w.kind);
  div(bar, "", "strong").textContent = w.kind;
  div(bar, "grow");
  button(bar, "copy", "", duplicate, "Duplicate");
  button(bar, "trash", "", remove, "Delete");
  const pos = section("Geometry");
  for (const [a, b] of [
    ["x", "y"],
    ["w", "h"],
  ]) {
    const row = div(pos, "pair"),
      xy = a === "x";
    field(row, w, a, xy ? "X" : "Width", "number", xy ? [0, 240 - w.w] : [1, 240 - w.x]);
    field(row, w, b, xy ? "Y" : "Height", "number", xy ? [0, 320 - w.h] : [1, 320 - w.y]);
  }
  const look = section("Appearance");
  if (["Button", "Label"].includes(w.kind)) {
    field(look, w, "text", w.bind ? "Sample text" : "Text");
    const row = div(look, "pair");
    field(row, w, "scale", "Type size", "number", [1, 5]);
    field(row, w, "align", "Alignment", "select", [
      ["left", "Left"],
      ["center", "Center"],
      ["right", "Right"],
    ]);
    if (w.text.length * 6 * w.scale > w.w || w.scale * 7 > w.h)
      div(look, "", "p").textContent =
        "Text is clipped. Increase the size of the widget or reduce type size.";
  }
  if (w.kind === "Bar") field(look, w, "value", "Sample value (%)", "number", [0, 100]);
  if (w.kind === "Chart") field(look, w, "points", "Chart samples (0–100)");
  if (w.kind !== "Panel") field(look, w, "fg", "Foreground", "color");
  if (w.kind !== "Line") field(look, w, "bg", "Background", "color");
  if (["Button", "Label", "Bar"].includes(w.kind)) {
    const sec = section("Behavior");
    const bindings = w.kind === "Bar" ? ["SPEAKER_VOLUME", "DIAG_LEVEL"] : cfg.bindings;
    field(sec, w, "bind", "Parameter", "select", [["", "Static"], ...bindings.map((b) => [b, b])]);
    if (w.kind === "Button") {
      field(sec, w, "action", "On tap", "select", [
        ["", "None"],
        ...project.screens.map((p, i) => ["screen:" + i, "Go to " + p.name]),
        ...cfg.events.map((e) => [e, e]),
      ]);
      if (w.h < 44 || w.w < 44)
        div(sec, "", "p").textContent = "A touch area of at least 44 × 44 px is recommended.";
    }
  }
}
function remove() {
  if (active() && !preview)
    edit(() => {
      list().splice(selected, 1);
      selected = -1;
    });
}
function duplicate() {
  if (!active() || preview || list().length >= 80) return;
  const w = structuredClone(active());
  w.x = Math.min(240 - w.w, w.x + 6);
  w.y = Math.min(320 - w.h, w.y + 6);
  edit(() => {
    selected = list().push(w) - 1;
  });
}
function reorder(delta) {
  const index = selected + delta;
  if (preview || !active() || !list()[index]) return;
  edit(() => {
    list().splice(index, 0, list().splice(selected, 1)[0]);
    selected = index;
  });
}
function removePage() {
  if (!confirm("Delete this screen and unlink buttons that open it?")) return;
  edit(() => {
    project.screens.splice(page, 1);
    for (const p of project.screens)
      for (const w of p.widgets)
        if (w.action.startsWith("screen:")) {
          const n = Number(w.action.slice(7));
          if (n === page) w.action = "";
          if (n > page) w.action = "screen:" + (n - 1);
        }
    page = 0;
    selected = -1;
  });
}
// Convert browser coordinates to physical LCD pixels at any zoom level.
function position(e) {
  const r = canvas.getBoundingClientRect();
  return [
    Math.floor(((e.clientX - r.left) * 240) / r.width),
    Math.floor(((e.clientY - r.top) * 320) / r.height),
  ];
}
function hit(x, y) {
  return list().findLastIndex((w) => x >= w.x && x < w.x + w.w && y >= w.y && y < w.y + w.h);
}
device.ondragover = (e) => e.preventDefault();
device.ondrop = (e) => {
  e.preventDefault();
  const kind = e.dataTransfer.getData("text/plain");
  if (cfg.kinds.includes(kind)) add(kind, ...position(e));
};
device.onpointerdown = (e) => {
  if (e.button || drag) return;
  const [x, y] = position(e),
    size = e.target.tagName === "EM";
  device.setPointerCapture(e.pointerId);
  if (!size && !preview) choose(hit(x, y));
  if (active() || preview)
    drag = { x, y, size, w: { ...active() }, before: state(), id: e.pointerId };
};
device.onpointermove = (e) => {
  const [x, y] = position(e);
  $("#coords").textContent = x + " , " + y;
  const d = drag;
  if (!d || d.id !== e.pointerId) {
    canvas.style.cursor = hit(x, y) < 0 ? "default" : preview ? "pointer" : "move";
    return;
  }
  if (preview) {
    if (Math.abs(x - d.x) > 12 || Math.abs(y - d.y) > 12) d.cancel = true;
    return;
  }
  const w = active(),
    round = (n) => (snap ? Math.round(n / 4) * 4 : n);
  if (!d.moved && x === d.x && y === d.y) return;
  d.moved = true;
  if (d.size) {
    w.w = clamp(round(d.w.w + x - d.x), 1, 240 - w.x);
    w.h = clamp(round(d.w.h + y - d.y), 1, 320 - w.y);
  } else {
    w.x = clamp(round(d.w.x + x - d.x), 0, 240 - w.w);
    w.y = clamp(round(d.w.y + y - d.y), 0, 320 - w.h);
  }
  for (const k of ["x", "y", "w", "h"]) $("#prop-" + k).value = w[k];
  draw();
};
device.onpointerup = (e) => {
  if (!drag || drag.id !== e.pointerId) return;
  const d = drag;
  drag = null;
  if (!preview) {
    if (d.before !== state()) commit(d.before);
    return;
  }
  xy = [d.x, d.y];
  draw();
  const w = list()[hit(d.x, d.y)];
  if (d.cancel || !w || w.kind !== "Button" || !w.action) return;
  if (w.action.startsWith("screen:")) {
    page = Number(w.action.slice(7));
    refresh();
    return;
  }
  if (w.action.startsWith("VOLUME"))
    volume = clamp(volume + (w.action === "VOLUME_UP" ? 5 : -5), 0, 100);
  simulate(w.action);
  draw();
  toast("Simulated " + w.action);
};
device.onpointercancel = () => {
  if (drag && !preview) commit(drag.before);
  drag = null;
};
$("#stage").onpointerdown = (e) => {
  if (!device.contains(e.target) && !preview) choose(-1);
};
$("#pages").onchange = (e) => {
  page = Number(e.target.value);
  choose(-1);
};
$("#addPage").onclick = () => {
  if (project.screens.length >= 16) return toast("Limit of 16 screens");
  edit(() => {
    page = project.screens.push(screen("Screen " + (project.screens.length + 1))) - 1;
    selected = -1;
  });
};
$("#preview").onclick = () => {
  if (drag) return;
  preview = !preview;
  if (preview) {
    origin = [page, selected];
    selected = -1;
    volume = 100;
    audio = "RECORD";
    xy = [0, 0];
    taps.fill(0);
    level = 0;
  } else {
    clearTimeout(audioTimer);
    [page, selected] = origin;
  }
  $("#preview").classList.toggle("active", preview);
  $("#preview").innerHTML = "<i>" + icon("play") + "</i>" + (preview ? "Exit preview" : "Preview");
  refresh();
};
$("#grid").onclick = () => {
  $("#grid").classList.toggle("active", (snap = !snap));
  draw();
};
$("#zoom").onclick = () => resize();
$("#minus").onclick = () => resize(zoom - 0.25);
$("#plus").onclick = () => resize(zoom + 0.25);
$("#undo").onclick = () => historyStep(undo, redo);
$("#redo").onclick = () => historyStep(redo, undo);
$("#raise").onclick = () => reorder(1);
$("#lower").onclick = () => reorder(-1);
$("#fileBtn").onclick = () => ($("#menu").hidden = !$("#menu").hidden);
document.addEventListener("click", (e) => {
  if (!$("#fileBtn").contains(e.target)) $("#menu").hidden = true;
});
function replace(p) {
  edit(() => {
    project = p;
    page = 0;
    selected = -1;
  });
}
async function openDevice(index = 0) {
  try {
    const res = await fetch("/pages", { cache: "no-store" });
    const doc = await res.json();
    if (!res.ok) throw Error(doc.error);
    onDisk = doc.screens.map((s) => JSON.stringify(s));
    replace(doc);
    page = index;
    choose(-1);
  } catch (err) {
    toast(err.message);
  }
}
$("#openDevice").onclick = () => openDevice();
$("#savePage").onclick = async () => {
  const name = current().source;
  if (!deviceProject() || preview) return;
  try {
    const snapshot = JSON.stringify(current());
    const result = await post("pages/" + name, project);
    const { saved } = await result.json();
    toast("Saved " + saved);
    onDisk[sources.indexOf(name)] = snapshot;
    showStatus();
  } catch (err) {
    toast(err.message);
  }
};
$("#blank").onclick = () =>
  replace({ version: 1, name: "Untitled", screens: [screen("Screen 1")] });
$("#sample").onclick = () => replace(example());
$("#rename").onclick = () => {
  const name = prompt("Project name", project.name)?.trim().slice(0, 48);
  if (name) edit(() => (project.name = name));
};
function download(blob, name) {
  const a = document.createElement("a");
  a.href = URL.createObjectURL(blob);
  a.download = name;
  a.click();
  setTimeout(() => URL.revokeObjectURL(a.href), 30000);
}
$("#save").onclick = () =>
  download(
    new Blob([JSON.stringify(project, null, 2)], { type: "application/json" }),
    "design.json",
  );
async function post(path, p) {
  const res = await fetch("/" + path, {
    method: "POST",
    headers: { "Content-Type": "application/json" },
    body: JSON.stringify(p),
  });
  if (res.status === 204) throw Error("Empty response from the local server");
  if (!res.ok)
    throw Error(res.status === 413 ? "Design exceeds 512 KiB" : (await res.json()).error);
  return res;
}
$("#open").onclick = () => $("#upload").click();
$("#upload").onchange = async (e) => {
  try {
    const file = e.target.files[0];
    if (!file) return;
    if (file.size > 524288) throw Error("Design exceeds 512 KiB");
    let p = JSON.parse(await file.text());
    if (sources.includes(p.source) && Array.isArray(p.widgets)) {
      const index = sources.indexOf(p.source);
      const doc = await (await fetch("/pages", { cache: "no-store" })).json();
      if (doc.error) throw Error(doc.error);
      onDisk = doc.screens.map((s) => JSON.stringify(s));
      doc.screens[index] = p;
      await post("validate", doc);
      replace(doc);
      choose(-1);
      page = index;
      refresh();
      return;
    }
    await post("validate", p);
    if (p.screens.length === sources.length && sources.every((s, i) => p.screens[i].source === s)) {
      const device = await (await fetch("/pages", { cache: "no-store" })).json();
      onDisk = device.screens?.map((s) => JSON.stringify(s)) || [];
    }
    replace(p);
  } catch (err) {
    toast(err.message);
  } finally {
    e.target.value = "";
  }
};
$("#export").onclick = async () => {
  const button = $("#export");
  button.disabled = true;
  try {
    if (deviceProject()) {
      if (dirtyPages().length) throw Error("Save each edited device page before generating C");
      // A second tab may have saved the other screen since this one was opened.
      const doc = await (await fetch("/pages", { cache: "no-store" })).json();
      if (doc.error) throw Error(doc.error);
      onDisk = doc.screens.map((s) => JSON.stringify(s));
      project = doc;
      choose(-1);
    }
    const res = await post("export", project);
    const { directory } = await res.json();
    toast("Generated layout.c and design.json in " + directory);
  } catch (err) {
    toast(err.message);
  } finally {
    button.disabled = false;
  }
};
$("#archive").onclick = async () => {
  try {
    const res = await post("download", project);
    const { archive } = await res.json();
    const bytes = Uint8Array.from(atob(archive), (c) => c.charCodeAt(0));
    if (bytes[0] !== 80 || bytes[1] !== 75) throw Error("Missing ZIP data");
    download(new Blob([bytes], { type: "application/zip" }), "designed_ui.zip");
    toast("Downloaded layout.c and design.json");
  } catch (err) {
    toast(err.message);
  }
};
window.onkeydown = (e) => {
  if (drag || ["INPUT", "SELECT"].includes(e.target.tagName)) return;
  if (e.key === "Escape") {
    if (preview) $("#preview").click();
    else choose(-1);
    return;
  }
  if (preview) return;
  if (e.ctrlKey || e.metaKey) {
    const op = {
      s: deviceProject() ? "#savePage" : "#save",
      z: e.shiftKey ? "#redo" : "#undo",
      y: "#redo",
      d: duplicate,
    }[e.key.toLowerCase()];
    if (op) {
      e.preventDefault();
      typeof op === "function" ? op() : $(op).click();
    }
    return;
  }
  if (e.key === "Delete" || e.key === "Backspace") remove();
  if (active() && e.key.startsWith("Arrow")) {
    e.preventDefault();
    const w = active(),
      step = e.shiftKey ? 10 : 1;
    edit(() => {
      w.x = clamp(w.x + step * ((e.key === "ArrowRight") - (e.key === "ArrowLeft")), 0, 240 - w.w);
      w.y = clamp(w.y + step * ((e.key === "ArrowDown") - (e.key === "ArrowUp")), 0, 320 - w.h);
    });
  }
};
window.onresize = () => resize();
try {
  const saved = localStorage.getItem(key);
  if (saved) project = JSON.parse(saved);
} catch {}
refresh();
resize();
persist();
const requested = sources.indexOf(new URLSearchParams(location.search).get("page"));
if (requested >= 0) openDevice(requested);
