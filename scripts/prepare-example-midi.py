"""Prepare the bundled public-domain example MIDI files.

Sources:
  - sources/vivaldi-winter-pdmx.mid: PDMX/ScoreBase complete Winter concerto
  - sources/glinka-ruslan-pdmx.mxl: PDMX/ScoreBase complete Ruslan overture

Outputs:
  - Assets/examples/winter.mid: first movement only (63 bars, 120960 ticks)
  - Assets/examples/ruslan.mid: full overture rendered from the MXL

Requires:
  python -m pip install mido music21
"""

import os
import sys

import mido


ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SOURCES = os.path.join(ROOT, "Assets", "examples", "sources")
OUTPUT = os.path.join(ROOT, "Assets", "examples")


def clean_track_names(midi):
    for track in midi.tracks:
        for msg in track:
            if msg.is_meta and msg.type == "track_name":
                msg.name = msg.name.replace("\x00", "").strip()
    return midi


def save(midi, path):
    clean_track_names(midi)
    midi.save(path)
    print("wrote", path)


def clip_midi(src_path, dst_path, end_tick):
    mid = mido.MidiFile(src_path)
    out = mido.MidiFile(type=mid.type, ticks_per_beat=mid.ticks_per_beat)

    for track in mid.tracks:
        events = []
        active = set()
        tick = 0

        for msg in track:
            tick += msg.time

            if msg.type in ("note_on", "note_off"):
                key = (msg.channel, msg.note)

                if msg.type == "note_on" and msg.velocity > 0:
                    if tick < end_tick:
                        events.append((tick, 1, msg))
                        active.add(key)
                else:
                    if key in active:
                        events.append((min(tick, end_tick), 0, msg))
                        active.discard(key)
            elif tick < end_tick:
                events.append((tick, 2, msg))

        for channel, note in sorted(active):
            events.append((end_tick, 0,
                           mido.Message("note_off", channel=channel, note=note, velocity=0)))

        events.sort(key=lambda item: (item[0], item[1]))
        new_track = mido.MidiTrack()
        out.tracks.append(new_track)

        last = 0
        for abs_tick, _, msg in events:
            msg.time = abs_tick - last
            last = abs_tick
            new_track.append(msg)

        new_track.append(mido.MetaMessage("end_of_track", time=max(0, end_tick - last)))

    save(out, dst_path)


def mxl_to_midi(src_path, dst_path):
    from music21 import converter

    score = converter.parse(src_path)
    score.write("midi", fp=dst_path)
    print("rendered", dst_path)


def main():
    winter_src = os.path.join(SOURCES, "vivaldi-winter-pdmx.mid")
    ruslan_src = os.path.join(SOURCES, "glinka-ruslan-pdmx.mxl")
    winter_out = os.path.join(OUTPUT, "winter.mid")
    ruslan_out = os.path.join(OUTPUT, "ruslan.mid")

    clip_midi(winter_src, winter_out, 120960)
    mxl_to_midi(ruslan_src, ruslan_out)

    # Clean the names in the music21 output as well.
    save(mido.MidiFile(ruslan_out), ruslan_out)


if __name__ == "__main__":
    sys.exit(main())
