"""Access to the active puzzle contract (Data/Spec/puzzles_v05.json)."""
import json
import os

with open(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'Data', 'Spec', 'puzzles_v05.json'), encoding='utf8') as f:
    PUZZLES = json.load(f)
FRAMES = {f['id']: f for f in PUZZLES['frames']}
KEYS = PUZZLES['keys']
