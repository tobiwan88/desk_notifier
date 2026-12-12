"""Record air-quality traces from the boards' /api/sensor into CSV files (for tuning the VOC index offline).

A plain Python process: start it yourself, it needs nothing else running.

  uv run python tools/iaq_log.py --discover --dir DIR [--only cat,bunny] [--hours 168]
  uv run python tools/iaq_log.py --hosts cat-ab12cd.local,bunny-ef34ab.local --dir DIR [--hours 168]
  uv run python tools/iaq_log.py HOST [out.csv] [--hours N]            (one device, as before)

--discover finds every board that announces _desk._tcp on the LAN (and looks again every 10 minutes, so a board
that was off or got a new address joins later). One CSV per board: DIR/<host name>.csv, rows are appended, so
a run can be stopped and resumed. --only keeps boards whose name contains one of the given words.
Device names and addresses are never written into the repository: pass them here or let --discover find them.

Mark events by appending a line to DIR/labels.txt (any editor, or `echo "cooking" >> DIR/labels.txt`):
  cooking                    a label for every board
  cat: window open           a label for boards whose name contains "cat"
  bunny: moved bedroom       a label when you carry a board to another room (its baseline shifts: fit per room)
The label is stored on the next row of the matching board(s). Use the time you start the event, not the end.
Columns: unix_s, temp_c, humidity, pressure_hpa, gas_ohm, gas_valid, score, level, temp_src, bme_temp_c,
voc_index, voc_learning, label.
"""
import csv
import json
import sys
import threading
import time
import urllib.request
from pathlib import Path

FIELDS = ["unix_s", "temp_c", "humidity", "pressure_hpa", "gas_ohm", "gas_valid", "score", "level", "temp_src", "bme_temp_c",
          "voc_index", "voc_learning", "label"]
GAS_PERIOD_S = 10.8
REDISCOVER_S = 600


def fetch(host: str) -> dict | None:
    try:
        with urllib.request.urlopen(f"http://{host}/api/sensor", timeout=5) as r:
            return json.load(r)
    except (OSError, ValueError):
        return None


def row_from(s: dict, now: float, label: str = "") -> dict:
    """One CSV row for a /api/sensor reply taken at time `now` (the sample's own age is subtracted)."""
    return {"unix_s": f"{now - s['age_ms'] / 1000:.1f}", "temp_c": s["temp_c"], "humidity": s["humidity"],
            "pressure_hpa": s["pressure_hpa"], "gas_ohm": s["gas_ohm"], "gas_valid": int(s["gas_valid"]),
            "score": s["score"], "level": s["level"], "temp_src": s["temp_src"], "bme_temp_c": s["bme_temp_c"],
            "voc_index": s.get("voc_index", ""), "voc_learning": int(bool(s.get("voc_learning", False))) if "voc_learning" in s else "",
            "label": label}


def label_for(line: str, name: str) -> str | None:
    """The label text of one labels.txt line if it applies to board `name`, else None."""
    line = line.strip()
    if not line or line.startswith("#"):
        return None
    head, sep, rest = line.partition(":")
    if sep and " " not in head.strip() and rest.strip():  # "cat: window open"
        return rest.strip() if head.strip().lower() in name.lower() else None
    return line


class LabelTail:
    """Follows DIR/labels.txt from the end (labels written before the start are not replayed)."""

    def __init__(self, path: Path) -> None:
        self.path = path
        try:
            self.offset = path.stat().st_size
        except OSError:
            self.offset = 0

    def pull(self, name: str) -> list[str]:
        try:
            size = self.path.stat().st_size
            if size < self.offset:
                self.offset = 0  # the file was replaced
            with open(self.path, encoding="utf-8", errors="replace") as f:
                f.seek(self.offset)
                text = f.read()
                self.offset = f.tell()
        except OSError:
            return []
        return [lab for lab in (label_for(line, name) for line in text.splitlines()) if lab]


def record(host: str, name: str, out: Path, labels_path: Path, end: float | None, stop: threading.Event) -> None:
    tail = LabelTail(labels_path)
    poll = GAS_PERIOD_S / 3  # poll faster than the board samples, keep each sample once (by its own timestamp)
    last_ts = 0.0
    held: list[str] = []  # labels waiting for the next stored row (the board may not answer right away)
    with open(out, "a", newline="") as f:
        w = csv.DictWriter(f, FIELDS)
        if f.tell() == 0:
            w.writeheader()
        while not stop.is_set() and (end is None or time.time() < end):
            t0 = time.time()
            s = fetch(host)
            held += tail.pull(name)
            ts = t0 - s["age_ms"] / 1000 if s else 0.0
            if s and s.get("ok") and ts - last_ts > GAS_PERIOD_S * 0.5:
                last_ts = ts
                w.writerow(row_from(s, t0, ";".join(held)))
                held.clear()
                f.flush()
            stop.wait(max(0.5, poll - (time.time() - t0)))


def discover(seconds: float = 5.0) -> dict[str, str]:
    """name -> host for every board announcing _desk._tcp (needs the zeroconf package of this project)."""
    from zeroconf import ServiceBrowser, Zeroconf

    found: dict[str, str] = {}

    class Listener:
        def add_service(self, zc, type_, name):
            info = zc.get_service_info(type_, name, 3000)
            if info and info.server:
                host = info.server.rstrip(".")
                found[host.removesuffix(".local")] = host

        def update_service(self, *a):
            pass

        def remove_service(self, *a):
            pass

    zc = Zeroconf()
    ServiceBrowser(zc, "_desk._tcp.local.", Listener())
    time.sleep(seconds)
    zc.close()
    return found


def opt(name: str, default: str | None = None) -> str | None:
    if name in sys.argv:
        i = sys.argv.index(name)
        if i + 1 < len(sys.argv):
            return sys.argv[i + 1]
    return default


def main() -> int:
    flags_with_value = {"--dir", "--hosts", "--only", "--hours"}
    skip = {sys.argv[i + 1] for i, a in enumerate(sys.argv[:-1]) if a in flags_with_value}
    positional = [a for a in sys.argv[1:] if not a.startswith("--") and a not in skip]
    hours = opt("--hours")
    end = time.time() + float(hours) * 3600 if hours else None
    stop = threading.Event()

    if "--discover" in sys.argv or opt("--hosts"):
        d = opt("--dir")
        if not d:
            print(__doc__)
            return 2
        out_dir = Path(d).expanduser()
        out_dir.mkdir(parents=True, exist_ok=True)
        labels_path = out_dir / "labels.txt"
        labels_path.touch()
        only = [w.strip().lower() for w in (opt("--only") or "").split(",") if w.strip()]
        static = {h.removesuffix(".local"): h for h in (opt("--hosts") or "").split(",") if h}
        running: dict[str, threading.Thread] = {}
        print(f"logging into {out_dir}; labels: append lines to {labels_path}; Ctrl-C to stop", flush=True)
        try:
            while end is None or time.time() < end:
                boards = dict(static)
                if "--discover" in sys.argv:
                    boards.update(discover())
                for name, host in sorted(boards.items()):
                    if only and not any(w in name.lower() for w in only):
                        continue
                    if name in running and running[name].is_alive():
                        continue
                    th = threading.Thread(target=record, args=(host, name, out_dir / f"{name}.csv", labels_path, end, stop), daemon=True)
                    th.start()
                    running[name] = th
                    print(f"{time.strftime('%F %T')} logging {name} ({host})", flush=True)
                wait = REDISCOVER_S if "--discover" in sys.argv else 60
                stop.wait(min(wait, max(0.5, end - time.time())) if end else wait)
        except KeyboardInterrupt:
            pass
        stop.set()
        for th in running.values():
            th.join(timeout=10)
        return 0

    if not positional:
        print(__doc__)
        return 2
    host = positional[0]
    out = Path(positional[1] if len(positional) > 1 else "iaq_trace.csv")
    labels_path = out.with_suffix(".labels.txt")
    labels_path.touch()
    print(f"logging {host} into {out}; labels: append lines to {labels_path}", flush=True)
    try:
        record(host, host.removesuffix(".local"), out, labels_path, end, stop)
    except KeyboardInterrupt:
        pass
    return 0


if __name__ == "__main__":
    sys.exit(main())
