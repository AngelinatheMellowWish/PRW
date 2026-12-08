# Bundled examples

PRW ships two complete public-domain works, prepared from the PDMX public-domain
MusicXML dataset via ScoreBase.

| File | Work | Movement |
|---|---|---|
| `winter.mid` | Vivaldi, The Four Seasons, Op. 8 No. 4, RV 297 | I. Allegro non molto (complete, 63 bars) |
| `ruslan.mid` | Glinka, Ruslan and Lyudmila | Overture (complete, 402 bars) |

## Sources and licenses

- PDMX: *PDMX: A Large-Scale Public Domain MusicXML Dataset for Symbolic Music
  Processing* (Long, Novack, Berg-Kirkpatrick and McAuley, 2024),
  <https://github.com/pnlong/PDMX>.
- ScoreBase pages:
  - <https://scorebase.org/scores/120971> (Winter)
  - <https://scorebase.org/scores/35871> (Ruslan)
- The musical compositions are public domain. The PDMX dataset is a
  public-domain MusicXML collection; ScoreBase metadata attribution is
  CC BY 4.0. Source and prepared-file SHA-256 values are recorded in
  `manifest.json`.

## Reproduce

Requirements: Python 3 with `mido` and `music21`.

```powershell
python -m pip install mido music21
python scripts/prepare-example-midi.py
powershell -ExecutionPolicy Bypass -File scripts/verify-example-midi.ps1
```

`scripts/fetch-example-midi.ps1` downloads the pinned source files from
ScoreBase into `sources/`, verifies their SHA-256, regenerates the final MIDI,
and verifies the final SHA-256.

## Source files

- `sources/vivaldi-winter-pdmx.mid` — complete Winter concerto; the prepared
  `winter.mid` keeps only the 63-bar first movement.
- `sources/glinka-ruslan-pdmx.mxl` — complete Ruslan overture MusicXML.
