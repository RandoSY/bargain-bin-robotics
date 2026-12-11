"""pySerial console with a timestamped USB capture; Ctrl+] exits."""
from datetime import datetime
from pathlib import Path
import sys
from serial.tools import miniterm


def main():
    if len(sys.argv) != 2:
        raise SystemExit("Usage: python tools/monitor.py COM5")
    port = sys.argv[1]
    folder = Path(__file__).resolve().parents[1] / "logs"
    folder.mkdir(exist_ok=True)
    path = folder / ("usb-" + datetime.now().strftime("%Y%m%d-%H%M%S") + ".log")
    with path.open("w", encoding="utf-8", buffering=1) as capture:
        class Capture(miniterm.Transform):
            def rx(self, text):
                capture.write(text)
                capture.flush()
                return text
        miniterm.TRANSFORMATIONS["atlas-capture"] = Capture
        print(f"USB log: {path}")
        sys.argv = ["atlas-monitor", "--filter", "atlas-capture", "--dtr", "0", "--rts", "0", port, "115200"]
        miniterm.main()


if __name__ == "__main__":
    main()
