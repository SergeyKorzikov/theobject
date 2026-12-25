#!/usr/bin/env python3
"""Writes Docs/STATUS.md from Tests/acceptance_results.json and Docs/status_notes.md.  status_doc.py [ROOT]"""
import json
import sys
from pathlib import Path

root = Path(sys.argv[1] if len(sys.argv) > 1 else ".")
data = json.loads((root / "Tests/acceptance_results.json").read_text(encoding="utf-8"))
names = {"PASS": "проверено", "PARTIAL": "частично", "NOT RUN": "не проверено", "FAIL": "не прошло"}
day = ".".join(reversed(data["date"].split("-")))
out = ["# Что проверено", "", "Состояние на %s, версия %s. «Проверено» значит, что проверка действительно запускалась и прошла." % (day, data["version"]), "",
       "| Тест | Итог | Что именно |", "|---|---|---|"]
out += ["| %s | %s | %s |" % (t["id"], names[t["status"]], t["observed"]) for t in data["tests"]]
out += ["", (root / "Docs/status_notes.md").read_text(encoding="utf-8").strip(), ""]
(root / "Docs/STATUS.md").write_text("\n".join(out), encoding="utf-8")
print("%d tests: " % len(data["tests"]) + ", ".join("%s %d" % (names[k], sum(t["status"] == k for t in data["tests"])) for k in names))
