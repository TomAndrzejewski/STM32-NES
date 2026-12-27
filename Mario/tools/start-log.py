#!/usr/bin/env python3
"""Save the SWO output of the running target to build/Debug/swo_<date>.log.

Usage: python tools/start-log.py
"""

import subprocess
import sys
from datetime import datetime
from pathlib import Path


def main():
    log_dir = Path(__file__).resolve().parents[1] / "build" / "Debug"
    log_dir.mkdir(parents=True, exist_ok=True)
    log_path = log_dir / f"swo_{datetime.now():%Y-%m-%d_%H-%M-%S}.log"

    # Receive ITM port 0 over SWO without resetting the running target
    try:
        return subprocess.call(["STM32_Programmer_CLI", "-c", "port=SWD", "mode=HOTPLUG",
                                "-swv", "freq=144", "portnumber=0", str(log_path), "-RA"])
    except FileNotFoundError:
        print("STM32_Programmer_CLI not found: add STM32CubeProgrammer/bin to PATH", file=sys.stderr)
        return 1
    except KeyboardInterrupt:
        return 0


if __name__ == "__main__":
    sys.exit(main())
