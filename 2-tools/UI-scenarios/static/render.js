// Canvas renderer for the ported Sim, mirroring designed_ui.c's draw_widget() glyph
// blit (same 5x7 bitmap font, same uppercase-only rendering via toUpperCase) and the
// keyboard overlay's layout. Renders at a fixed CSS pixel scale onto a 240x320 canvas.
"use strict";

function hex(c) { return `#${c}`; }

function drawGlyph(ctx, font, ch, x, y, scale, color) {
  const col = font[ch.toUpperCase()];
  if (!col) return;
  ctx.fillStyle = color;
  for (let c = 0; c < 5; ++c) {
    for (let r = 0; r < 7; ++r) {
      if (col[c] & (1 << r)) ctx.fillRect(x + c * scale, y + r * scale, scale, scale);
    }
  }
}

function drawText(ctx, font, text, box, scale, align, fg, caret) {
  const charW = 6 * scale, charH = 7 * scale;
  const maxChars = Math.floor(box.w / charW);
  const shown = text.slice(0, maxChars);
  const textW = shown.length * charW;
  const startX = box.x + (box.w - textW) * (align === "left" ? 0 : align === "right" ? 1 : 0.5);
  const startY = box.y + (box.h - charH) / 2;
  for (let i = 0; i < shown.length; ++i) drawGlyph(ctx, font, shown[i], startX + i * charW, startY, scale, fg);
  if (caret) {
    ctx.fillStyle = fg;
    ctx.fillRect(startX + shown.length * charW, startY, scale, charH);
  }
}

function drawWidget(ctx, font, sim, w) {
  ctx.fillStyle = hex(w.bg);
  ctx.fillRect(w.x, w.y, w.w, w.h);
  const text = sim.content(w);
  if (w.kind === "Bar") {
    const pct = w.value || 0;
    ctx.fillStyle = hex(w.fg);
    ctx.fillRect(w.x, w.y, (w.w * pct) / 100, w.h);
    return;
  }
  if (w.kind === "Chart" && w.points && w.points.length > 1) {
    const pts = w.points;
    const lo = Math.min(...pts), hi = Math.max(...pts);
    const span = hi > lo ? hi - lo : 1;
    ctx.strokeStyle = hex(w.fg);
    ctx.lineWidth = 1;
    ctx.beginPath();
    pts.forEach((p, i) => {
      const x = w.x + (i * w.w) / (pts.length - 1);
      const y = w.y + w.h - 1 - ((p - lo) * (w.h - 1)) / span;
      i === 0 ? ctx.moveTo(x, y) : ctx.lineTo(x, y);
    });
    ctx.stroke();
    return;
  }
  if (w.kind === "Line") {
    ctx.strokeStyle = hex(w.fg);
    ctx.beginPath();
    ctx.moveTo(w.x, w.y + w.h / 2);
    ctx.lineTo(w.x + w.w, w.y + w.h / 2);
    ctx.stroke();
    return;
  }
  if (w.kind === "Label" || w.kind === "Button" || w.kind === "Textfield") {
    const isEditing = sim.keyboard && w._index === sim.keyboard.fieldIndex;
    drawText(ctx, font, text, w, w.scale, w.align, hex(w.fg), isEditing);
  }
}

function drawKeyboardKey(ctx, font, k, invert) {
  const y = KEYBOARD_Y + k.y;
  ctx.fillStyle = invert ? "#ffffff" : "#1948a0".slice(0, 7);
  ctx.fillStyle = invert ? "#ffffff" : "#193048";
  ctx.fillRect(k.x, y, k.w, k.h);
  const label = k.label || k.code;
  const fg = invert ? "#000000" : "#ffffff";
  drawText(ctx, font, label, { x: k.x, y, w: k.w, h: k.h }, 1, "center", fg, false);
}

function labelBox(ctx, font, x, y, w, h, text, scale, fg, bg) {
  ctx.fillStyle = bg;
  ctx.fillRect(x, y, w, h);
  drawText(ctx, font, text, { x, y, w, h }, scale, "center", fg, false);
}

function drawPicker(ctx, font, sim) {
  const bg = "#10244a", card = "#1948a0".slice(0, 7), card2 = "#193068", mint = "#47e5b5";
  ctx.fillStyle = bg;
  ctx.fillRect(0, 0, LCD_W, LCD_H);
  const ready = sim.networks.state === "READY";
  const count = ready ? sim.networks.entries.length : 0;
  const first = sim.picker.firstNetwork;
  const pages = count ? Math.ceil(count / PICKER_ROWS) : 1;
  labelBox(ctx, font, 0, 0, LCD_W, 38, `WIFI  ${Math.floor(first / PICKER_ROWS) + 1}/${pages}`, 2, mint, bg);
  if (!count) {
    const msg = ready ? "NO NETWORKS" : sim.networks.state === "BUSY" ? "SCANNING..." : "SCAN FAILED";
    labelBox(ctx, font, 0, 120, LCD_W, 44, msg, 2, "#ffffff", bg);
  }
  for (let i = 0; i < PICKER_ROWS && first + i < count; ++i) {
    const ap = sim.networks.entries[first + i];
    const y = PICKER_TOP + i * PICKER_HEIGHT;
    labelBox(ctx, font, 6, y, 228, 25, ap.ssid, ap.ssid.length <= 19 ? 2 : 1, "#ffffff", card2);
    labelBox(ctx, font, 6, y + 25, 228, 17, `${ap.secured ? "SECURED" : "OPEN"}    ${ap.rssi} DBM`, 1, mint, card2);
  }
  const buttons = ["BACK", "PREV", "NEXT", "SCAN"];
  buttons.forEach((label, i) => {
    const enabled = i === 0 || (i === 1 && first > 0) || (i === 2 && first + PICKER_ROWS < count) ||
                    (i === 3 && sim.networks.state !== "BUSY");
    labelBox(ctx, font, i * 60 + 1, PICKER_BAR, 58, 44, label, 2, enabled ? "#ffffff" : "#666688", card2);
  });
}

function drawPage(ctx, font, sim) {
  const page = sim.pages[sim.page];
  ctx.fillStyle = hex(page.bg);
  ctx.fillRect(0, 0, LCD_W, LCD_H);
  for (const w of sim.activeWidgets()) drawWidget(ctx, font, sim, w);
  if (sim.picker) { drawPicker(ctx, font, sim); return; }
  if (sim.keyboard) {
    ctx.fillStyle = "#193048";
    ctx.fillRect(0, KEYBOARD_Y, LCD_W, KEYBOARD_H);
    for (const k of KEYBOARD_KEYS) drawKeyboardKey(ctx, font, k, k.code === KEY_SHIFT && sim.keyboard.shift);
  }
}
