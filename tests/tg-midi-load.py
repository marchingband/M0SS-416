#!/usr/bin/env python3
"""Drive 16 simultaneous notes per part on a user-selected USB MIDI output."""
import argparse
import time

import mido

p = argparse.ArgumentParser(description=__doc__)
p.add_argument("--list", action="store_true")
p.add_argument("--port", help="exact MIDI output name")
p.add_argument("--parts", type=int, choices=(1, 4, 5, 6), default=4)
p.add_argument("--seconds", type=int, default=60)
a = p.parse_args()
if a.list:
    print("\n".join(mido.get_output_names()))
    raise SystemExit()
if a.port not in mido.get_output_names() or not 1 <= a.seconds <= 1800:
    p.error("choose an exact --port from --list and --seconds in 1..1800")

notes = list(range(40, 72, 2))
with mido.open_output(a.port) as output:
    def send(kind, velocity):
        for c in range(a.parts):
            for note in notes:
                output.send(mido.Message(kind, channel=c, note=note, velocity=velocity))

    start = time.monotonic()
    try:
        while time.monotonic() - start < a.seconds:
            send("note_on", 120)
            time.sleep(.5)
            send("note_off", 0)
            time.sleep(.02)
    finally:
        send("note_off", 0)
