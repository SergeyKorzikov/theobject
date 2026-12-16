#!/usr/bin/env python3
"""Decodes the untouched music files with one fixed attenuation for the import into the engine.

prepare_music.py [FFMPEG]   writes Intermediate/Music/<track>.wav, 44.1 kHz stereo PCM16
"""
import hashlib
import json
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]


def main():
    ffmpeg = sys.argv[1] if len(sys.argv) > 1 else "ffmpeg"
    source, target = ROOT / "SourceAssets/Music", ROOT / "Intermediate/Music"
    target.mkdir(parents=True, exist_ok=True)
    jobs = []
    for track in json.loads((source / "music.json").read_text())["tracks"]:
        path = source / track["file"]
        assert hashlib.sha256(path.read_bytes()).hexdigest() == track["sha256"], path
        jobs.append((track["id"], subprocess.Popen([
            ffmpeg, "-nostdin", "-v", "error", "-y", "-i", str(path), "-af", "volume=%sdB" % track["gain_db"],
            "-ar", "44100", "-ac", "2", "-map_metadata", "-1", "-fflags", "+bitexact", "-flags:a", "+bitexact", "-c:a", "pcm_s16le", str(target / (track["id"] + ".wav"))])))
    for name, job in jobs:
        assert job.wait() == 0, name
        print(name, "%.1f MB" % ((target / (name + ".wav")).stat().st_size / 1e6))


if __name__ == "__main__":
    main()
