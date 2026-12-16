export const OUT_OF_RANGE_MM = 4000;
export const DANGER_THRESHOLD_MM = 200;
export const CAUTION_THRESHOLD_MM = 500;

export const ZONE_SAFE = 0;
export const ZONE_CAUTION = 1;
export const ZONE_DANGER = 2;
export const ZONE_ESTOP = 3;

export const ZONE_LABELS = {
  [ZONE_SAFE]: "SAFE",
  [ZONE_CAUTION]: "CAUTION",
  [ZONE_DANGER]: "DANGER",
  [ZONE_ESTOP]: "ESTOP",
};

export function classifyZone(distanceMm, estop = false) {
  if (estop) return ZONE_ESTOP;
  if (distanceMm < DANGER_THRESHOLD_MM) return ZONE_DANGER;
  if (distanceMm < CAUTION_THRESHOLD_MM) return ZONE_CAUTION;
  return ZONE_SAFE;
}

/**
 * Parse a single ASCII telemetry line from STM32 USB CDC:
 *   RADAR,<t_ms>,<angle_deg>,<dist_mm>,<zone>,<sweep_dir>,<estop>
 * or:
 *   PONG,<tag>
 */
export function parseTelemetryLine(line, nowMs = performance.now()) {
  const text = String(line ?? "").trim();
  if (!text) return null;

  const parts = text.split(",").map((p) => p.trim());
  if (parts[0] === "PONG") {
    return {
      type: "pong",
      tag: parts[1] || "RADAR",
      receivedAtMs: nowMs,
    };
  }

  if (parts[0] !== "RADAR" || parts.length < 5) {
    return null;
  }

  const timestampMs = Number.parseInt(parts[1], 10);
  const angleDeg = Number.parseFloat(parts[2]);
  const distanceMm = Number.parseInt(parts[3], 10);
  const rawZone = Number.parseInt(parts[4], 10);
  const rawDir = parts.length > 5 ? Number.parseInt(parts[5], 10) : 1;
  const estopFlag = parts.length > 6 ? Number.parseInt(parts[6], 10) === 1 : rawZone === ZONE_ESTOP;

  if (
    !Number.isFinite(timestampMs) ||
    !Number.isFinite(angleDeg) ||
    !Number.isFinite(distanceMm) ||
    !Number.isFinite(rawZone)
  ) {
    return null;
  }

  const clampedAngle = Math.max(0, Math.min(180, angleDeg));
  const clampedDist = Math.max(0, Math.min(OUT_OF_RANGE_MM, distanceMm));
  const estop = estopFlag || rawZone === ZONE_ESTOP;
  const zone = rawZone in ZONE_LABELS ? rawZone : classifyZone(clampedDist, estop);
  const sweepDir = rawDir < 0 ? -1 : 1;

  return {
    type: "radar",
    timestampMs,
    angleDeg: clampedAngle,
    distanceMm: clampedDist,
    zone,
    sweepDir,
    estop,
    receivedAtMs: nowMs,
  };
}

/**
 * Stores per-degree obstacle echoes with smooth gap-filling between consecutive
 * 3-degree servo steps and automatic fading over persistenceMs.
 */
export class RadarMemory {
  constructor(persistenceMs = 4500) {
    this.persistenceMs = persistenceMs;
    this.bins = Array.from({ length: 181 }, () => null);
    this.lastAngle = null;
  }

  clear() {
    this.bins.fill(null);
    this.lastAngle = null;
  }

  record(reading, maxRangeMm, nowMs = reading.receivedAtMs) {
    const cur = Math.round(reading.angleDeg);
    const prev = this.lastAngle === null ? cur : this.lastAngle;
    const span = Math.abs(cur - prev);

    // Fill intermediate 1-degree bins if this is a normal sweep step (<= 8 deg)
    const start = span <= 8 ? Math.min(prev, cur) : Math.max(0, cur - 1);
    const end = span <= 8 ? Math.max(prev, cur) : Math.min(180, cur + 1);
    const isHit = reading.distanceMm > 0 && reading.distanceMm < OUT_OF_RANGE_MM && reading.distanceMm <= maxRangeMm;

    for (let deg = start; deg <= end; deg++) {
      if (isHit) {
        this.bins[deg] = {
          distMm: reading.distanceMm,
          zone: reading.zone,
          updatedAtMs: nowMs,
        };
      } else {
        this.bins[deg] = null;
      }
    }

    this.lastAngle = cur;
  }

  getActiveRays(maxRangeMm, nowMs) {
    const rays = [];
    for (let deg = 0; deg <= 180; deg++) {
      const entry = this.bins[deg];
      if (!entry) continue;
      const age = nowMs - entry.updatedAtMs;
      if (age >= this.persistenceMs) {
        this.bins[deg] = null;
        continue;
      }
      if (entry.distMm <= maxRangeMm) {
        rays.push({
          angleDeg: deg,
          distMm: entry.distMm,
          zone: entry.zone,
          alpha: Math.max(0, 1 - age / this.persistenceMs),
        });
      }
    }
    return rays;
  }
}
