"use strict";

let sim, font, ctx;
const canvas = document.getElementById("screen");
ctx = canvas.getContext("2d");

async function boot() {
  const res = await fetch("/pages");
  const data = await res.json();
  if (data.error) {
    document.body.insertAdjacentHTML("afterbegin", `<p style="color:#f66">${data.error}</p>`);
    return;
  }
  font = data.font;
  sim = new Sim(data.screens);
  sim.redrawCb = redraw;
  buildPageButtons();
  wireCanvas();
  wireMockButtons();
  redraw();
}

function buildPageButtons() {
  const el = document.getElementById("pageButtons");
  sim.pages.forEach((p, i) => {
    const b = document.createElement("button");
    b.textContent = p.name;
    b.onclick = () => { sim.navigate(i); redraw(); };
    el.appendChild(b);
  });
}

function wireMockButtons() {
  document.querySelectorAll("[data-wifi]").forEach(b =>
    b.onclick = () => { sim.forceWifiState(b.dataset.wifi); redraw(); });
  document.querySelectorAll("[data-market]").forEach(b =>
    b.onclick = () => { sim.forceMarketState(b.dataset.market); redraw(); });
}

function canvasPoint(ev) {
  const rect = canvas.getBoundingClientRect();
  const scaleX = canvas.width / rect.width, scaleY = canvas.height / rect.height;
  return { x: Math.floor((ev.clientX - rect.left) * scaleX), y: Math.floor((ev.clientY - rect.top) * scaleY) };
}

function wireCanvas() {
  let down = null;
  canvas.addEventListener("mousedown", (ev) => { down = canvasPoint(ev); });
  canvas.addEventListener("mouseup", (ev) => {
    if (!down) return;
    const up = canvasPoint(ev);
    const dx = up.x - down.x, dy = up.y - down.y;
    if (Math.abs(dx) > 12 || Math.abs(dy) > 12) {
      if (!sim.swipe(dx, dy)) sim.note("Gesture ignored (not enough leftward motion)");
    } else {
      sim.hit(down.x, down.y);
    }
    down = null;
    redraw();
  });
}

function redraw() {
  drawPage(ctx, font, sim);
  const log = document.getElementById("log");
  log.innerHTML = sim.log.map(line => `<li>${line}</li>`).join("");
}

boot();
