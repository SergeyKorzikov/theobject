#!/usr/bin/env python3
"""Turns the action list of UnrealBuildTool into a ninja file and checks that every input exists.

plan.py ACTIONS.json OUT.ninja
"""
import collections
import json
import os
import sys


def quote(path):
    return path.replace("$", "$$").replace(" ", "$ ").replace(":", "$:")


def main():
    actions = json.load(open(sys.argv[1]))["Actions"]
    produced = {p for a in actions for p in a["ProducedItems"]}
    missing = collections.Counter()
    kinds = collections.Counter()
    lines = ["ninja_required_version = 1.8", "rule run", "  command = cd $dir && $cmd", "  description = $what", "  depfile = $dep", "  deps = gcc",
             "rule sh", "  command = cd $dir && $cmd", "  description = $what", ""]
    seen = set()
    for a in actions:
        kinds[a["Type"]] += 1
        if a["Type"] == "WriteMetadata":
            continue  # a step of the planner itself, the packaged game does not read it
        for p in a["PrerequisiteItems"]:
            if p not in produced and not os.path.exists(p):
                missing[p] += 1
        out = [p for p in a["ProducedItems"] if not p.endswith((".d", ".txt")) or len(a["ProducedItems"]) == 1]
        dep = a.get("DependencyListFile") or next((p for p in a["ProducedItems"] if p.endswith(".d")), None)
        out = [p for p in out if p != dep and p not in seen]
        if not out:
            continue
        seen.update(out)
        args = a["CommandArguments"]
        lines.append("build %s: %s %s" % (" ".join(map(quote, out)), "run" if dep else "sh", " ".join(quote(p) for p in a["PrerequisiteItems"] if not p.endswith(".d"))))
        lines.append("  dir = %s" % a["WorkingDirectory"].replace("$", "$$"))
        lines.append("  cmd = \"%s\" %s" % (a["CommandPath"].replace("$", "$$"), args.replace("$", "$$").replace("\n", " ")))
        lines.append("  what = %s %s" % (a["CommandDescription"], a["StatusDescription"]))
        if dep:
            lines.append("  dep = %s" % dep.replace("$", "$$"))
    open(sys.argv[2], "w").write("\n".join(lines) + "\n")
    print("actions %d: %s" % (len(actions), dict(kinds)))
    modules = collections.Counter(os.path.basename(os.path.dirname(a["ProducedItems"][0])) for a in actions if a["Type"] == "Compile")
    print("compile actions by module:", ", ".join("%s %d" % m for m in modules.most_common(140)))
    print("missing inputs: %d" % len(missing))
    for p in list(missing)[:60]:
        print("  MISSING", p)
    return 1 if missing else 0


if __name__ == "__main__":
    sys.exit(main())
