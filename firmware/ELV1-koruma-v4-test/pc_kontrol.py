#!/usr/bin/env python3
"""
ELV1-koruma-v4 PC Kontrol Paneli (Yerel Web Arayuzu - Termite + Canli Gosterge + Butonlar)
Harici paket gerektirmez (sadece Python 3 standart kutuphanesi).
"""

import collections
import glob
import json
import os
import re
import select
import sys
import termios
import threading
import time
import webbrowser
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.parse import urlparse


HOST = "127.0.0.1"
PORT = 8765

BAUD_MAP = {
    115200: termios.B115200,
    57600: termios.B57600,
    38400: termios.B38400,
    19200: termios.B19200,
    9600: termios.B9600,
}

STATUS_RE = re.compile(
    r"ST=(?P<st>\S+)\s+"
    r"VIN=(?P<vin>[0-9.]+V)\(PA7=(?P<pa7>\d+mV)\)\s+"
    r"POL=(?P<pol>[0-9.]+V)\((?P<pol_st>[^)]+)\)\s+"
    r"PA4_RLY=(?P<rly>[01])\s+"
    r"PA5_TPSI=(?P<tpsi>[01])\s+"
    r"VDDA=(?P<vdda>[0-9.]+V)\s+"
    r"PROT=(?P<prot>\S+)\s+"
    r"EV=(?P<ev>\S+)"
)


def list_serial_ports():
    patterns = [
        "/dev/cu.usbserial*",
        "/dev/cu.wchusbserial*",
        "/dev/cu.usbmodem*",
        "/dev/cu.SLAB_USBtoUART*",
    ]
    found = []
    for pat in patterns:
        found.extend(sorted(glob.glob(pat)))
    return found


class SerialManager:
    def __init__(self):
        self.lock = threading.Lock()
        self.fd = None
        self.port_name = ""
        self.baud = 115200
        self.stop_evt = threading.Event()
        self.thread = None
        self.seq = 0
        self.logs = collections.deque(maxlen=400)
        self.state = {
            "st": "IDLE",
            "vin": "--.---V",
            "pa7": "--mV",
            "pol": "--.---V",
            "pol_st": "?",
            "rly": "0",
            "tpsi": "0",
            "vdda": "--.---V",
            "prot": "ON",
            "ev": "NONE",
            "updated_at": 0,
        }

    def add_log(self, kind, text):
        with self.lock:
            self.seq += 1
            self.logs.append({
                "id": self.seq,
                "ts": time.strftime("%H:%M:%S"),
                "kind": kind,
                "text": text,
            })

    def snapshot(self, since_id=0):
        with self.lock:
            new_logs = [item for item in self.logs if item["id"] > since_id]
            return {
                "connected": self.fd is not None,
                "port": self.port_name,
                "baud": self.baud,
                "ports": list_serial_ports(),
                "state": dict(self.state),
                "seq": self.seq,
                "logs": new_logs,
            }

    def clear_logs(self):
        with self.lock:
            self.logs.clear()

    def connect(self, port, baud=115200):
        self.disconnect(silent=True)
        try:
            fd = os.open(port, os.O_RDWR | os.O_NOCTTY | os.O_NONBLOCK)
            attrs = termios.tcgetattr(fd)
            attrs[0] = 0
            attrs[1] = 0
            attrs[2] = termios.CS8 | termios.CREAD | termios.CLOCAL
            attrs[3] = 0
            b = BAUD_MAP.get(int(baud), termios.B115200)
            attrs[4] = b
            attrs[5] = b
            termios.tcsetattr(fd, termios.TCSANOW, attrs)
            termios.tcflush(fd, termios.TCIOFLUSH)
        except OSError as e:
            self.add_log("err", f"Port acilamadi ({port}): {e}")
            return False, str(e)

        with self.lock:
            self.fd = fd
            self.port_name = port
            self.baud = int(baud)
            self.stop_evt.clear()

        self.thread = threading.Thread(target=self._reader_loop, daemon=True)
        self.thread.start()
        self.add_log("sys", f"Baglandi: {port} @ {baud} 8N1")
        time.sleep(0.1)
        self.send_cmd("s", echo=False)
        return True, "OK"

    def disconnect(self, silent=False):
        self.stop_evt.set()
        if self.thread is not None:
            self.thread.join(timeout=0.5)
            self.thread = None
        was_open = False
        with self.lock:
            if self.fd is not None:
                was_open = True
                try:
                    os.close(self.fd)
                except OSError:
                    pass
                self.fd = None
        if was_open and not silent:
            self.add_log("sys", "Baglanti kesildi")

    def send_cmd(self, cmd, echo=True):
        cmd = cmd.strip()
        if not cmd:
            return False, "Bos komut"
        data = (cmd + "\r\n").encode("ascii", errors="ignore")
        with self.lock:
            if self.fd is None:
                return False, "Bagli degil"
            try:
                os.write(self.fd, data)
            except OSError as e:
                return False, str(e)
        if echo:
            self.add_log("tx", f">> {cmd}")
        return True, "OK"

    def _reader_loop(self):
        buf = bytearray()
        while not self.stop_evt.is_set():
            with self.lock:
                fd = self.fd
            if fd is None:
                break
            try:
                r, _, _ = select.select([fd], [], [], 0.1)
            except (OSError, ValueError):
                break
            if not r:
                continue
            try:
                chunk = os.read(fd, 4096)
            except BlockingIOError:
                continue
            except OSError as e:
                self.add_log("err", f"Baglanti koptu: {e}")
                with self.lock:
                    if self.fd is not None:
                        try:
                            os.close(self.fd)
                        except OSError:
                            pass
                        self.fd = None
                break
            if not chunk:
                time.sleep(0.05)
                continue
            buf.extend(chunk)
            while b"\n" in buf:
                idx = buf.index(b"\n")
                raw_line = bytes(buf[:idx]).rstrip(b"\r")
                del buf[: idx + 1]
                line = raw_line.decode("utf-8", errors="replace")
                self._process_line(line)

    def _process_line(self, line):
        kind = "rx"
        if line.startswith("[EV]"):
            kind = "ev"
        elif line.startswith("[ERR]") or line.startswith("[WARN]"):
            kind = "err"
        self.add_log(kind, line)

        m = STATUS_RE.search(line)
        if m:
            with self.lock:
                self.state.update(m.groupdict())
                self.state["updated_at"] = time.time()


SERIAL = SerialManager()


HTML_PAGE = """<!DOCTYPE html>
<html lang="tr">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>ELV1-koruma-v4 | PC Kontrol Paneli</title>
<style>
  :root {
    --bg: #0f1217;
    --panel: #171b22;
    --border: #2a313d;
    --text: #e6edf3;
    --muted: #8b949e;
    --blue: #2f81f7;
    --green: #238636;
    --red: #da3633;
    --amber: #d29922;
  }
  * { box-sizing: border-box; }
  body {
    margin: 0; padding: 16px;
    background: var(--bg); color: var(--text);
    font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, sans-serif;
  }
  .wrap { max-width: 1080px; margin: 0 auto; display: flex; flex-direction: column; gap: 12px; }
  .bar, .box {
    background: var(--panel); border: 1px solid var(--border);
    border-radius: 10px; padding: 12px 14px;
  }
  .bar { display: flex; align-items: center; gap: 10px; flex-wrap: wrap; }
  .bar h1 { font-size: 16px; margin: 0 auto 0 0; font-weight: 600; }
  select, input[type=text] {
    background: #0d1117; color: var(--text); border: 1px solid var(--border);
    border-radius: 7px; padding: 7px 10px; font-size: 13px;
  }
  button {
    background: #21262d; color: var(--text); border: 1px solid var(--border);
    border-radius: 7px; padding: 7px 13px; font-size: 13px; font-weight: 500;
    cursor: pointer; transition: filter .12s;
  }
  button:hover { filter: brightness(1.18); }
  button:active { transform: translateY(1px); }
  .btn-green { background: var(--green); border-color: #2ea043; }
  .btn-red { background: var(--red); border-color: #f85149; }
  .btn-blue { background: #1f6feb; border-color: #388bfd; }
  .btn-amber { background: #9e6a03; border-color: #d29922; }
  .badge {
    padding: 5px 10px; border-radius: 999px; font-size: 12px; font-weight: 600;
    background: #30363d; color: #c9d1d9;
  }
  .badge.ok { background: #165c33; color: #aff5b4; }
  .cards { display: grid; grid-template-columns: repeat(5, 1fr); gap: 10px; }
  @media (max-width: 820px) { .cards { grid-template-columns: repeat(2, 1fr); } }
  .card {
    background: var(--panel); border: 1px solid var(--border);
    border-radius: 10px; padding: 12px 14px; transition: background .2s, border-color .2s;
  }
  .card.ok { background: #10321f; border-color: #238636; }
  .card.danger { background: #3d1418; border-color: #da3633; }
  .card.warn { background: #3b2a08; border-color: #d29922; }
  .card.info { background: #102a46; border-color: #2f81f7; }
  .card .lbl { font-size: 11px; color: var(--muted); text-transform: uppercase; letter-spacing: .4px; }
  .card .val { font-family: ui-monospace, Menlo, monospace; font-size: 22px; font-weight: 700; margin: 4px 0; }
  .card .sub { font-family: ui-monospace, Menlo, monospace; font-size: 12px; color: #b1bac4; }
  .ctrl-row { display: flex; flex-wrap: wrap; gap: 8px; align-items: center; }
  .ctrl-row + .ctrl-row { margin-top: 9px; padding-top: 9px; border-top: 1px solid #222730; }
  .ctrl-lbl { font-size: 12px; color: var(--muted); min-width: 78px; }
  .term {
    background: #0b0e13; border: 1px solid var(--border); border-radius: 8px;
    height: 310px; overflow-y: auto; padding: 10px 12px;
    font-family: ui-monospace, Menlo, Consolas, monospace; font-size: 12.5px; line-height: 1.5;
  }
  .line { white-space: pre; }
  .line .ts { color: #545d68; margin-right: 8px; }
  .line.tx { color: #58a6ff; }
  .line.ev { color: #f2cc60; font-weight: 600; }
  .line.err { color: #ff7b72; font-weight: 600; }
  .line.sys { color: #8b949e; }
  .cmd-bar { display: flex; gap: 8px; margin-top: 8px; }
  .cmd-bar input { flex: 1; font-family: ui-monospace, Menlo, monospace; }
</style>
</head>
<body>
<div class="wrap">
  <div class="bar">
    <h1>ELV1-koruma-v4 | PC Kontrol Paneli</h1>
    <select id="portSel"></select>
    <select id="baudSel">
      <option value="115200" selected>115200</option>
      <option value="57600">57600</option>
      <option value="9600">9600</option>
    </select>
    <button id="btnConn" class="btn-blue" onclick="toggleConn()">Baglan</button>
    <button onclick="pollNow()">Port Yenile</button>
    <span id="connBadge" class="badge">BAGLI DEGIL</span>
  </div>

  <div class="cards">
    <div id="cVin" class="card">
      <div class="lbl">DUT Voltaj (PA7)</div>
      <div id="vVin" class="val">--.---V</div>
      <div id="sPa7" class="sub">PA7: --mV</div>
    </div>
    <div id="cPol" class="card">
      <div class="lbl">TLV1811 (PA6)</div>
      <div id="vPol" class="val">--.---V</div>
      <div id="sPol" class="sub">Bekleniyor</div>
    </div>
    <div id="cSt" class="card">
      <div class="lbl">Durum</div>
      <div id="vSt" class="val">IDLE</div>
      <div id="sEv" class="sub">EV: NONE</div>
    </div>
    <div id="cRly" class="card">
      <div class="lbl">PA4 Role</div>
      <div id="vRly" class="val">ACIK (0)</div>
      <div id="sVdda" class="sub">VDDA: --V</div>
    </div>
    <div id="cTpsi" class="card">
      <div class="lbl">PA5 TPSI3052</div>
      <div id="vTpsi" class="val">KAPALI (0)</div>
      <div id="sProt" class="sub">PROT: ON</div>
    </div>
  </div>

  <div class="box">
    <div class="ctrl-row">
      <span class="ctrl-lbl">Guvenli:</span>
      <button class="btn-green" onclick="sendCmd('on')">BASLAT (on)</button>
      <button class="btn-amber" onclick="sendCmd('off')">DURDUR (off)</button>
      <button class="btn-red" onclick="sendCmd('x')">ACIL DURDUR (x)</button>
      <button onclick="sendCmd('s')">Durum Oku (s)</button>
      <button onclick="sendCmd('help')">Yardim (help)</button>
    </div>
    <div class="ctrl-row">
      <span class="ctrl-lbl">Manuel Pin:</span>
      <button class="btn-blue" onclick="sendCmd('relay 1')">PA4 Role = 1</button>
      <button onclick="sendCmd('relay 0')">PA4 Role = 0</button>
      <button class="btn-green" onclick="sendCmd('tpsi 1')">PA5 TPSI = 1</button>
      <button onclick="sendCmd('tpsi 0')">PA5 TPSI = 0</button>
      <button onclick="sendCmd('prot on')">Koruma ON</button>
      <button onclick="sendCmd('prot off')">Koruma OFF</button>
    </div>
    <div class="ctrl-row">
      <span class="ctrl-lbl">Canli Akis:</span>
      <button onclick="sendCmd('stream 250')">250 ms</button>
      <button onclick="sendCmd('stream 500')">500 ms</button>
      <button onclick="sendCmd('stream 1000')">1000 ms</button>
      <button onclick="sendCmd('stream 0')">Akisi Durdur (0)</button>
      <button style="margin-left:auto" onclick="clearLog()">Ekrani Temizle</button>
    </div>
  </div>

  <div class="box">
    <div id="term" class="term"></div>
    <div class="cmd-bar">
      <input id="cmdIn" type="text" placeholder="Komut yaz (orn: on, off, relay 1, delay 500, vmax 40500, help) ve Enter'a bas...">
      <button class="btn-blue" onclick="sendInput()">Gonder</button>
    </div>
  </div>
</div>

<script>
let lastSeq = 0;
let isConnected = false;

async function api(path, body) {
  const opts = body ? { method: 'POST', headers: {'Content-Type': 'application/json'}, body: JSON.stringify(body) } : {};
  const r = await fetch(path, opts);
  return r.json();
}

function setCard(id, cls) {
  document.getElementById(id).className = 'card' + (cls ? ' ' + cls : '');
}

function renderState(d) {
  isConnected = d.connected;
  const sel = document.getElementById('portSel');
  const prev = sel.value;
  if (d.ports.join('|') !== Array.from(sel.options).map(o => o.value).join('|')) {
    sel.innerHTML = '';
    if (d.ports.length === 0) {
      sel.innerHTML = '<option value="">Port yok</option>';
    } else {
      for (const p of d.ports) {
        const opt = document.createElement('option');
        opt.value = p; opt.textContent = p;
        sel.appendChild(opt);
      }
      if (d.port && d.ports.includes(d.port)) sel.value = d.port;
      else if (prev && d.ports.includes(prev)) sel.value = prev;
    }
  }
  const badge = document.getElementById('connBadge');
  const btn = document.getElementById('btnConn');
  if (d.connected) {
    badge.textContent = 'BAGLI: ' + d.port.split('/').pop();
    badge.className = 'badge ok';
    btn.textContent = 'Baglantiyi Kes';
    btn.className = 'btn-red';
  } else {
    badge.textContent = 'BAGLI DEGIL';
    badge.className = 'badge';
    btn.textContent = 'Baglan';
    btn.className = 'btn-blue';
  }

  const s = d.state;
  document.getElementById('vVin').textContent = s.vin;
  document.getElementById('sPa7').textContent = 'PA7: ' + s.pa7;

  document.getElementById('vPol').textContent = s.pol;
  if ((s.pol_st || '').includes('REV')) {
    document.getElementById('sPol').textContent = 'TERS POLARITE!';
    setCard('cPol', 'danger');
  } else if (s.pol_st === 'OK') {
    document.getElementById('sPol').textContent = 'NORMAL (OK)';
    setCard('cPol', 'ok');
  } else {
    document.getElementById('sPol').textContent = 'Bekleniyor';
    setCard('cPol', '');
  }

  document.getElementById('vSt').textContent = s.st;
  document.getElementById('sEv').textContent = 'EV: ' + s.ev;
  if (s.st === 'REVERSE' || s.st === 'ADC_FAULT') setCard('cSt', 'danger');
  else if (s.st === 'ON') setCard('cSt', 'ok');
  else if (s.st === 'STARTING' || s.st === 'STOPPING' || s.st === 'MANUAL') setCard('cSt', 'warn');
  else setCard('cSt', '');

  const rlyOn = s.rly === '1';
  document.getElementById('vRly').textContent = rlyOn ? 'CEKILI (1)' : 'ACIK (0)';
  document.getElementById('sVdda').textContent = 'VDDA: ' + s.vdda;
  setCard('cRly', rlyOn ? 'info' : '');

  const tpsiOn = s.tpsi === '1';
  document.getElementById('vTpsi').textContent = tpsiOn ? 'AKTIF (1)' : 'KAPALI (0)';
  document.getElementById('sProt').textContent = 'PROT: ' + s.prot;
  setCard('cTpsi', tpsiOn ? 'ok' : '');

  if (d.logs && d.logs.length) {
    const term = document.getElementById('term');
    const nearBottom = term.scrollHeight - term.scrollTop - term.clientHeight < 40;
    for (const item of d.logs) {
      const div = document.createElement('div');
      div.className = 'line ' + item.kind;
      const ts = document.createElement('span');
      ts.className = 'ts';
      ts.textContent = item.ts;
      div.appendChild(ts);
      div.appendChild(document.createTextNode(item.text));
      term.appendChild(div);
      lastSeq = Math.max(lastSeq, item.id);
    }
    while (term.children.length > 500) term.removeChild(term.firstChild);
    if (nearBottom) term.scrollTop = term.scrollHeight;
  }
}

async function pollNow() {
  try {
    const d = await api('/api/state?since=' + lastSeq);
    renderState(d);
  } catch (e) {}
}

async function toggleConn() {
  if (isConnected) {
    await api('/api/disconnect', {});
  } else {
    const port = document.getElementById('portSel').value;
    const baud = parseInt(document.getElementById('baudSel').value, 10);
    await api('/api/connect', { port, baud });
  }
  await pollNow();
}

async function sendCmd(cmd) {
  await api('/api/cmd', { cmd });
  await pollNow();
}

function sendInput() {
  const el = document.getElementById('cmdIn');
  const v = el.value.trim();
  if (!v) return;
  el.value = '';
  sendCmd(v);
}

async function clearLog() {
  document.getElementById('term').innerHTML = '';
  await api('/api/clear', {});
}

document.getElementById('cmdIn').addEventListener('keydown', (e) => {
  if (e.key === 'Enter') sendInput();
});

pollNow();
setInterval(pollNow, 250);
</script>
</body>
</html>
"""


class Handler(BaseHTTPRequestHandler):
    def log_message(self, fmt, *args):
        return

    def _send_json(self, obj, code=200):
        raw = json.dumps(obj).encode("utf-8")
        self.send_response(code)
        self.send_header("Content-Type", "application/json; charset=utf-8")
        self.send_header("Content-Length", str(len(raw)))
        self.end_headers()
        self.wfile.write(raw)

    def _read_json(self):
        n = int(self.headers.get("Content-Length", "0"))
        if n <= 0:
            return {}
        return json.loads(self.rfile.read(n).decode("utf-8"))

    def do_GET(self):
        u = urlparse(self.path)
        if u.path == "/" or u.path == "/index.html":
            raw = HTML_PAGE.encode("utf-8")
            self.send_response(200)
            self.send_header("Content-Type", "text/html; charset=utf-8")
            self.send_header("Content-Length", str(len(raw)))
            self.end_headers()
            self.wfile.write(raw)
            return
        if u.path == "/api/state":
            since = 0
            if "since=" in u.query:
                try:
                    since = int(u.query.split("since=")[1].split("&")[0])
                except ValueError:
                    since = 0
            self._send_json(SERIAL.snapshot(since_id=since))
            return
        self.send_response(404)
        self.end_headers()

    def do_POST(self):
        u = urlparse(self.path)
        body = self._read_json()
        if u.path == "/api/connect":
            ok, msg = SERIAL.connect(body.get("port", ""), body.get("baud", 115200))
            self._send_json({"ok": ok, "msg": msg})
            return
        if u.path == "/api/disconnect":
            SERIAL.disconnect()
            self._send_json({"ok": True})
            return
        if u.path == "/api/cmd":
            ok, msg = SERIAL.send_cmd(body.get("cmd", ""))
            self._send_json({"ok": ok, "msg": msg})
            return
        if u.path == "/api/clear":
            SERIAL.clear_logs()
            self._send_json({"ok": True})
            return
        self.send_response(404)
        self.end_headers()


def main():
    ports = list_serial_ports()
    if ports:
        SERIAL.connect(ports[0], 115200)

    ThreadingHTTPServer.allow_reuse_address = True
    server = ThreadingHTTPServer((HOST, PORT), Handler)
    url = f"http://{HOST}:{PORT}"
    print(f"ELV1 Kontrol Paneli calisiyor: {url}", flush=True)
    if "--no-browser" not in sys.argv:
        threading.Timer(0.4, lambda: webbrowser.open(url)).start()
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        pass
    finally:
        SERIAL.disconnect()
        server.server_close()


if __name__ == "__main__":
    main()
