# SPDX-License-Identifier: LicenseRef-MITNC-1.0
"""Build the Android corresponding source archive with the shared release packager."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "windows"))
from package_sources import runPackaging

if __name__ == "__main__":
    runPackaging("android")
