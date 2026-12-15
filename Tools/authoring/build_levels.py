"""Writes Data/Production/<id>.json for the requested levels (all by default)."""
import importlib
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, 'levels'))

if __name__ == '__main__':
    out = os.path.join(HERE, '..', '..', 'Data', 'Production')
    os.makedirs(out, exist_ok=True)
    ids = sys.argv[1:] or ['L%02d' % i for i in range(13)]
    for lid in ids:
        lv = importlib.import_module(lid).build()
        p = os.path.join(out, lid + '.json')
        lv.write(p)
        print(lid, 'free', len(lv.cells), 'solids', len(lv.solids), 'json %.2f MB' % (os.path.getsize(p) / 1e6))
