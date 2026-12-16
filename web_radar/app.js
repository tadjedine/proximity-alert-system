import {
  CAUTION_THRESHOLD_MM,
  DANGER_THRESHOLD_MM,
  OUT_OF_RANGE_MM,
  RadarMemory,
  ZONE_CAUTION,
  ZONE_DANGER,
  ZONE_ESTOP,
  ZONE_LABELS,
  ZONE_SAFE,
  parseTelemetryLine,
} from "./protocol.js";

const canvas = document.getElementById("radarCanvas");
const ctx = canvas.getContext("2d");

const connectBtn = document.getElementById("connectBtn");
const connDot = document.getElementById("connDot");
const connLabel = document.getElementById("connLabel");
const zonePill = document.getElementById("zonePill");
const angleValue = document.getElementById("angleValue");
const distanceValue = document.getElementById("distanceValue");
const rateLabel = document.getElementById("rateLabel");
const estopOverlay = document.getElementById("estopOverlay");
const compatBanner = document.getElementById("compatBanner");
const rangeButtons = Array.from(document.querySelectorAll(".range-btn"));

const memory = new RadarMemory(4500);

const state = {
  connected: false,
  port: null,
  reader: null,
  keepReading: false,
  maxRangeMm: 800,
  targetAngle: 90,
  displayAngle: 90,
  sweepDir: 1,
  latestDistMm: OUT_OF_RANGE_MM,
  latestZone: ZONE_SAFE,
  estop: false,
  packetTimestamps: [],
  lastFrameMs: performance.now(),
};

function checkCompatibility() {
  if (!window.isSecureContext) {
    compatBanner.textContent =
      "Web Serial requires http://localhost. Launch via start_radar.bat / start_radar.ps1 instead of opening index.html directly.";
    compatBanner.classList.remove("hidden");
    connectBtn.disabled = true;
    return false;
  }
  if (!("serial" in navigator)) {
    compatBanner.textContent =
      "Web Serial API is unavailable in this browser. Please open this page in Google Chrome or Microsoft Edge.";
    compatBanner.classList.remove("hidden");
    connectBtn.disabled = true;
    return false;
  }
  return true;
}

function setConnectionUI(connected, label) {
  state.connected = connected;
  connDot.className = `status-dot ${connected ? "online" : "offline"}`;
  connLabel.textContent = label;
  connectBtn.textContent = connected ? "Disconnect" : "Connect STM32";
  connectBtn.classList.toggle("connected", connected);
}

function updateHudReadouts(nowMs) {
  const zoneKey = ZONE_LABELS[state.latestZone] ?? "SAFE";
  const zoneClass = zoneKey.toLowerCase();

  zonePill.textContent = zoneKey;
  zonePill.className = `zone-pill zone-${zoneClass}`;
  estopOverlay.classList.toggle("hidden", !state.estop);

  if (!state.connected && state.packetTimestamps.length === 0) {
    angleValue.textContent = "--°";
    distanceValue.textContent = "-- cm";
    distanceValue.className = "readout-value";
    rateLabel.textContent = "0 Hz";
    return;
  }

  angleValue.textContent = `${Math.round(state.targetAngle)}°`;
  if (state.latestDistMm >= OUT_OF_RANGE_MM) {
    distanceValue.textContent = "Clear";
  } else {
    distanceValue.textContent = `${(state.latestDistMm / 10).toFixed(1)} cm`;
  }
  distanceValue.className = `readout-value ${zoneClass}`;

  const cutoff = nowMs - 2000;
  state.packetTimestamps = state.packetTimestamps.filter((t) => t >= cutoff);
  rateLabel.textContent = `${Math.round(state.packetTimestamps.length / 2)} Hz`;
}

function ingestLine(line) {
  const nowMs = performance.now();
  const parsed = parseTelemetryLine(line, nowMs);
  if (!parsed) return;

  if (parsed.type === "pong") {
    connLabel.textContent = `Connected (${parsed.tag})`;
    return;
  }

  state.targetAngle = parsed.angleDeg;
  state.sweepDir = parsed.sweepDir;
  state.latestDistMm = parsed.distanceMm;
  state.latestZone = parsed.zone;
  state.estop = parsed.estop;
  state.packetTimestamps.push(nowMs);
  memory.record(parsed, state.maxRangeMm, nowMs);
}

async function connectSerial() {
  try {
    const port = await navigator.serial.requestPort();
    await port.open({ baudRate: 115200 });
    await port.setSignals({ dataTerminalReady: true, requestToSend: true });

    state.port = port;
    state.keepReading = true;
    memory.clear();
    state.packetTimestamps = [];
    setConnectionUI(true, "Connected");

    // Send PING + STATUS so firmware acknowledges and starts streaming immediately.
    if (port.writable) {
      const writer = port.writable.getWriter();
      await writer.write(new TextEncoder().encode("PING\nSTATUS\n"));
      writer.releaseLock();
    }

    readLoop(port);
  } catch (err) {
    if (err && err.name === "NotFoundError") {
      return; // User cancelled port picker
    }
    setConnectionUI(false, err?.message || "Connection failed");
    await disconnectSerial();
  }
}

async function readLoop(port) {
  let buffer = "";
  const decoder = new TextDecoderStream();
  const readableStreamClosed = port.readable.pipeTo(decoder.writable).catch(() => {});
  const reader = decoder.readable.getReader();
  state.reader = reader;

  try {
    while (state.keepReading) {
      const { value, done } = await reader.read();
      if (done) break;
      if (!value) continue;

      buffer += value;
      let nlIdx;
      while ((nlIdx = buffer.indexOf("\n")) !== -1) {
        const line = buffer.slice(0, nlIdx);
        buffer = buffer.slice(nlIdx + 1);
        ingestLine(line);
      }
    }
  } catch (err) {
    if (state.keepReading) {
      connLabel.textContent = "USB Disconnected";
    }
  } finally {
    try {
      reader.releaseLock();
    } catch {}
    await readableStreamClosed;
    if (state.keepReading) {
      await disconnectSerial("Disconnected");
    }
  }
}

async function disconnectSerial(label = "Disconnected") {
  state.keepReading = false;
  const port = state.port;
  const reader = state.reader;
  state.port = null;
  state.reader = null;

  if (reader) {
    try {
      await reader.cancel();
    } catch {}
  }

  if (port) {
    try {
      await port.setSignals({ dataTerminalReady: false });
    } catch {}
    try {
      await port.close();
    } catch {}
  }

  setConnectionUI(false, label);
}

function drawRadar(nowMs) {
  const dt = Math.max(0.001, Math.min(0.1, (nowMs - state.lastFrameMs) / 1000));
  state.lastFrameMs = nowMs;

  if (state.connected && !state.estop) {
    state.displayAngle += (state.targetAngle - state.displayAngle) * Math.min(1, dt * 20);
  }

  const rect = canvas.getBoundingClientRect();
  const dpr = window.devicePixelRatio || 1;
  const targetW = Math.max(300, Math.floor(rect.width * dpr));
  const targetH = Math.max(200, Math.floor(rect.height * dpr));
  if (canvas.width !== targetW || canvas.height !== targetH) {
    canvas.width = targetW;
    canvas.height = targetH;
  }

  ctx.save();
  ctx.scale(dpr, dpr);

  const w = rect.width;
  const h = rect.height;
  ctx.clearRect(0, 0, w, h);

  const padX = 48;
  const padTop = 34;
  const padBottom = 26;
  const radius = Math.max(100, Math.min((w - padX * 2) / 2, h - padTop - padBottom));
  const cx = w / 2;
  const cy = h - padBottom;

  drawDishAndGrid(cx, cy, radius);
  drawSweepBeam(cx, cy, radius);
  drawObstacleRays(cx, cy, radius, nowMs);
  drawOriginHub(cx, cy);

  ctx.restore();
  updateHudReadouts(nowMs);
  requestAnimationFrame(drawRadar);
}

function drawDishAndGrid(cx, cy, radius) {
  // Subtle dark green radar dish fill
  const dishGrad = ctx.createRadialGradient(cx, cy, 0, cx, cy, radius);
  dishGrad.addColorStop(0, "rgba(22, 74, 46, 0.24)");
  dishGrad.addColorStop(1, "rgba(6, 18, 12, 0.72)");

  ctx.beginPath();
  ctx.moveTo(cx, cy);
  ctx.arc(cx, cy, radius, Math.PI, 0, false);
  ctx.closePath();
  ctx.fillStyle = dishGrad;
  ctx.fill();

  // Slightly dimmer flanks outside 20..160 deg servo travel
  ctx.fillStyle = "rgba(3, 8, 6, 0.45)";
  for (const [startDeg, endDeg] of [
    [0, 20],
    [160, 180],
  ]) {
    ctx.beginPath();
    ctx.moveTo(cx, cy);
    ctx.arc(cx, cy, radius, -toRad(endDeg), -toRad(startDeg), false);
    ctx.closePath();
    ctx.fill();
  }

  // Concentric range arcs + clean distance labels along right baseline
  ctx.font = '600 12px "Consolas", "Cascadia Mono", monospace';
  ctx.textAlign = "right";
  ctx.textBaseline = "bottom";

  for (let i = 1; i <= 4; i++) {
    const r = radius * (i / 4);
    ctx.beginPath();
    ctx.arc(cx, cy, r, Math.PI, 0, false);
    ctx.strokeStyle = i === 4 ? "rgba(56, 255, 138, 0.72)" : "rgba(46, 255, 133, 0.44)";
    ctx.lineWidth = i === 4 ? 2 : 1.3;
    ctx.stroke();

    const cm = Math.round((state.maxRangeMm / 10) * (i / 4));
    ctx.fillStyle = "rgba(130, 245, 178, 0.85)";
    ctx.fillText(`${cm}cm`, cx + r - 6, cy - 6);
  }

  // Subtle dashed zone guides at 20 cm (Danger) and 50 cm (Caution)
  for (const [threshMm, color] of [
    [DANGER_THRESHOLD_MM, "rgba(255, 68, 92, 0.42)"],
    [CAUTION_THRESHOLD_MM, "rgba(255, 176, 32, 0.34)"],
  ]) {
    if (threshMm >= state.maxRangeMm) continue;
    const r = radius * (threshMm / state.maxRangeMm);
    ctx.save();
    ctx.setLineDash([5, 5]);
    ctx.beginPath();
    ctx.arc(cx, cy, r, -toRad(160), -toRad(20), false);
    ctx.strokeStyle = color;
    ctx.lineWidth = 1.2;
    ctx.stroke();
    ctx.restore();
  }

  // Baseline
  ctx.beginPath();
  ctx.moveTo(cx - radius, cy);
  ctx.lineTo(cx + radius, cy);
  ctx.strokeStyle = "rgba(56, 255, 138, 0.72)";
  ctx.lineWidth = 2;
  ctx.stroke();

  // Radial lines & degree labels (30, 60, 90, 120, 150)
  ctx.font = '600 13px "Consolas", "Cascadia Mono", monospace';
  ctx.textAlign = "center";
  ctx.textBaseline = "middle";

  for (const deg of [30, 60, 90, 120, 150]) {
    const rad = toRad(deg);
    const x2 = cx + radius * Math.cos(rad);
    const y2 = cy - radius * Math.sin(rad);

    ctx.beginPath();
    ctx.moveTo(cx, cy);
    ctx.lineTo(x2, y2);
    ctx.strokeStyle = "rgba(46, 255, 133, 0.42)";
    ctx.lineWidth = 1.2;
    ctx.stroke();

    const lx = cx + (radius + 20) * Math.cos(rad);
    const ly = cy - (radius + 18) * Math.sin(rad);
    ctx.fillStyle = "rgba(122, 232, 166, 0.9)";
    ctx.fillText(`${deg}°`, lx, ly);
  }
}

function drawObstacleRays(cx, cy, radius, nowMs) {
  const rays = memory.getActiveRays(state.maxRangeMm, nowMs);
  if (rays.length === 0) return;

  for (const ray of rays) {
    const startR = radius * (ray.distMm / state.maxRangeMm);
    const a1 = -toRad(ray.angleDeg + 0.65);
    const a2 = -toRad(ray.angleDeg - 0.65);

    const fillAlpha = (ray.zone === ZONE_DANGER ? 0.88 : 0.72) * Math.pow(ray.alpha, 1.3);

    // Solid crimson shadow wedge from detected object distance out to the outer arc
    ctx.beginPath();
    ctx.arc(cx, cy, radius, a1, a2, false);
    ctx.arc(cx, cy, startR, a2, a1, true);
    ctx.closePath();
    ctx.fillStyle = `rgba(255, 38, 62, ${fillAlpha.toFixed(3)})`;
    ctx.fill();

    // Bright leading edge highlight at the exact obstacle surface
    ctx.beginPath();
    ctx.arc(cx, cy, startR, a1, a2, false);
    ctx.strokeStyle = `rgba(255, 190, 196, ${(0.9 * ray.alpha).toFixed(3)})`;
    ctx.lineWidth = 2.6;
    ctx.stroke();
  }
}

function drawSweepBeam(cx, cy, radius) {
  if (!state.connected) return;

  // Smooth 26-degree green phosphor fan trailing behind displayAngle
  const slices = 22;
  const stepDeg = 1.2;
  const trailSign = -state.sweepDir;

  for (let i = 0; i < slices; i++) {
    const t = 1 - i / slices;
    const degA = state.displayAngle + trailSign * (i * stepDeg);
    const degB = state.displayAngle + trailSign * ((i + 1) * stepDeg);
    const clampedA = Math.max(0, Math.min(180, degA));
    const clampedB = Math.max(0, Math.min(180, degB));
    if (clampedA === clampedB) continue;

    const minD = Math.min(clampedA, clampedB);
    const maxD = Math.max(clampedA, clampedB);

    ctx.beginPath();
    ctx.moveTo(cx, cy);
    ctx.arc(cx, cy, radius, -toRad(maxD), -toRad(minD), false);
    ctx.closePath();
    ctx.fillStyle = `rgba(42, 255, 128, ${(0.34 * t * t).toFixed(3)})`;
    ctx.fill();
  }

  // Leading beam line with subtle neon glow
  const rad = toRad(state.displayAngle);
  const bx = cx + radius * Math.cos(rad);
  const by = cy - radius * Math.sin(rad);

  ctx.save();
  ctx.shadowColor = state.estop ? "#ff334b" : "#3dff94";
  ctx.shadowBlur = 12;
  ctx.beginPath();
  ctx.moveTo(cx, cy);
  ctx.lineTo(bx, by);
  ctx.strokeStyle = state.estop ? "#ff4d63" : "#5dff9f";
  ctx.lineWidth = 2.4;
  ctx.stroke();
  ctx.restore();
}

function drawOriginHub(cx, cy) {
  ctx.save();
  ctx.shadowColor = state.estop ? "#ff334b" : "#2eff85";
  ctx.shadowBlur = 10;
  ctx.beginPath();
  ctx.arc(cx, cy, 5.5, 0, Math.PI * 2);
  ctx.fillStyle = state.estop ? "#ff334b" : "#3dff94";
  ctx.fill();
  ctx.restore();
}

function toRad(deg) {
  return (deg * Math.PI) / 180;
}

connectBtn.addEventListener("click", () => {
  if (state.connected) {
    disconnectSerial("Disconnected");
  } else {
    connectSerial();
  }
});

for (const btn of rangeButtons) {
  btn.addEventListener("click", () => {
    state.maxRangeMm = Number.parseInt(btn.dataset.range, 10);
    for (const b of rangeButtons) {
      b.classList.toggle("active", b === btn);
    }
  });
}

if ("serial" in navigator) {
  navigator.serial.addEventListener("disconnect", (event) => {
    if (state.port && event.target === state.port) {
      disconnectSerial("USB Unplugged");
    }
  });
}

checkCompatibility();
requestAnimationFrame(drawRadar);
