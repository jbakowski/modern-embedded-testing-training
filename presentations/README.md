# Presentations

| | Talk | Slides | Length |
| --- | --- | --- | --- |
| 1 | [Firmware as a Linux process](01-firmware-as-a-linux-process) | 22 | 45 to 60 min |
| 2 | [Under the hood](02-under-the-hood) | 25 | about 60 min |

Talk 1 is general: why and how to test MCU firmware as a Linux process, with
802.1X as the case study. Talk 2 is technical: how our 802.1X tests work,
from the Linux target to the YAML runner.

Each folder holds:

- `slides.pdf`: the deck, ready to present or share.
- `speaker-notes.md`: the notes for every slide, in order.
- `source/`: the deck's source in Claude Slides format: `deck.json` (order and
  sections), `deck.css` (shared styles) and one HTML file per slide. Edit the
  live deck in Claude and re-export rather than editing these by hand.
