import http from "node:http";
import fs from "node:fs";
import path from "node:path";
import { execFile } from "node:child_process";
import { fileURLToPath } from "node:url";

const __dirname = path.dirname(fileURLToPath(import.meta.url));
const PORT = Number.parseInt(process.env.PORT || "5173", 10);
const NO_OPEN = process.argv.includes("--no-open");

const MIME_TYPES = {
  ".html": "text/html; charset=utf-8",
  ".css": "text/css; charset=utf-8",
  ".js": "application/javascript; charset=utf-8",
  ".mjs": "application/javascript; charset=utf-8",
  ".json": "application/json; charset=utf-8",
  ".svg": "image/svg+xml",
  ".png": "image/png",
};

function openBrowser(url) {
  if (NO_OPEN) return;
  if (process.platform === "win32") {
    execFile("cmd.exe", ["/c", "start", "", url], { windowsHide: true }, () => {});
  } else if (process.platform === "darwin") {
    execFile("open", [url], () => {});
  } else {
    execFile("xdg-open", [url], () => {});
  }
}

export function createRadarServer() {
  return http.createServer((req, res) => {
    const reqPath = (req.url || "/").split("?")[0];
    const relPath = reqPath === "/" ? "index.html" : reqPath.replace(/^\/+/, "");
    const safePath = path.normalize(path.join(__dirname, relPath));

    if (!safePath.startsWith(__dirname)) {
      res.writeHead(403, { "Content-Type": "text/plain; charset=utf-8" });
      res.end("Forbidden");
      return;
    }

    fs.readFile(safePath, (err, content) => {
      if (err) {
        res.writeHead(404, { "Content-Type": "text/plain; charset=utf-8" });
        res.end("Not Found");
        return;
      }
      const ext = path.extname(safePath).toLowerCase();
      res.writeHead(200, {
        "Content-Type": MIME_TYPES[ext] || "application/octet-stream",
        "Cache-Control": "no-store",
      });
      res.end(content);
    });
  });
}

if (process.argv[1] && path.resolve(process.argv[1]) === fileURLToPath(import.meta.url)) {
  const server = createRadarServer();
  server.on("error", (err) => {
    if (err.code === "EADDRINUSE") {
      server.listen(0, "127.0.0.1");
      return;
    }
    console.error("Server failed:", err.message);
    process.exit(1);
  });

  server.listen(PORT, "127.0.0.1", () => {
    const addr = server.address();
    const url = `http://127.0.0.1:${addr.port}`;
    console.log(`Radar Scope live at ${url}`);
    console.log("Open in Chrome or Edge, click 'Connect STM32', and select STM32 Virtual ComPort.");
    console.log("Press Ctrl+C to stop.");
    openBrowser(url);
  });
}
