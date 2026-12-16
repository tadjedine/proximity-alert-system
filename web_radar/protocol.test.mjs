import assert from "node:assert/strict";
import test from "node:test";
import {
  OUT_OF_RANGE_MM,
  RadarMemory,
  ZONE_CAUTION,
  ZONE_DANGER,
  ZONE_ESTOP,
  ZONE_SAFE,
  parseTelemetryLine,
} from "./protocol.js";
import { createRadarServer } from "./server.mjs";

test("parseTelemetryLine parses valid RADAR frames and PONG replies", () => {
  const r = parseTelemetryLine("RADAR,1234,71,270,1,-1,0\r\n", 100);
  assert.equal(r.type, "radar");
  assert.equal(r.timestampMs, 1234);
  assert.equal(r.angleDeg, 71);
  assert.equal(r.distanceMm, 270);
  assert.equal(r.zone, ZONE_CAUTION);
  assert.equal(r.sweepDir, -1);
  assert.equal(r.estop, false);

  const pong = parseTelemetryLine("PONG,RADAR_V1\n", 200);
  assert.equal(pong.type, "pong");
  assert.equal(pong.tag, "RADAR_V1");

  assert.equal(parseTelemetryLine(""), null);
  assert.equal(parseTelemetryLine("NOISE,1,2"), null);
  assert.equal(parseTelemetryLine("RADAR,bad,71,270,1"), null);
});

test("parseTelemetryLine clamps out-of-bounds angle and handles ESTOP", () => {
  const r = parseTelemetryLine("RADAR,500,220,140,3,1,1", 50);
  assert.equal(r.angleDeg, 180);
  assert.equal(r.zone, ZONE_ESTOP);
  assert.equal(r.estop, true);
});

test("RadarMemory fills 3-deg steps and clears on open-air pass", () => {
  const mem = new RadarMemory(4000);
  mem.record({ angleDeg: 70, distanceMm: 270, zone: ZONE_CAUTION, receivedAtMs: 1000 }, 800);
  mem.record({ angleDeg: 73, distanceMm: 270, zone: ZONE_CAUTION, receivedAtMs: 1045 }, 800);

  const rays = mem.getActiveRays(800, 1100);
  assert.equal(rays.length, 4); // 70, 71, 72, 73 deg
  assert.equal(rays[0].distMm, 270);

  // Open-air readings replace scanned bins cleanly
  mem.record({ angleDeg: 70, distanceMm: OUT_OF_RANGE_MM, zone: ZONE_SAFE, receivedAtMs: 2000 }, 800);
  mem.record({ angleDeg: 73, distanceMm: OUT_OF_RANGE_MM, zone: ZONE_SAFE, receivedAtMs: 2045 }, 800);
  assert.equal(mem.getActiveRays(800, 2100).length, 0);
});

test("Radar HTTP server serves index.html, app.js, and blocks path traversal", async () => {
  const server = createRadarServer();
  await new Promise((resolve) => server.listen(0, "127.0.0.1", resolve));
  try {
    const { port } = server.address();
    const res = await fetch(`http://127.0.0.1:${port}/`);
    assert.equal(res.status, 200);
    const html = await res.text();
    assert.ok(html.includes("radarCanvas"));

    const jsRes = await fetch(`http://127.0.0.1:${port}/protocol.js`);
    assert.equal(jsRes.status, 200);

    const badRes = await fetch(`http://127.0.0.1:${port}/../.gitignore`);
    assert.ok(badRes.status === 403 || badRes.status === 404);
  } finally {
    await new Promise((resolve) => server.close(resolve));
  }
});
