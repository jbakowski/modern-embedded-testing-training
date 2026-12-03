# Modern embedded testing: firmware as a Linux process

Training material for the firmware team: two talks and four hands-on labs on
testing MCU firmware by building it for a second target, a Linux process,
and testing it like ordinary software.

| Part | What it is | Where |
| --- | --- | --- |
| Talk 1 | **Firmware as a Linux process**: the why, the philosophy, the tooling, and an 802.1X case study (22 slides) | [presentations/01-firmware-as-a-linux-process](presentations/01-firmware-as-a-linux-process) |
| Talk 2 | **Under the hood**: how our 802.1X tests actually work: the Linux target, the environment, the YAML runner (25 slides) | [presentations/02-under-the-hood](presentations/02-under-the-hood) |
| Labs | Four self-paced labs on a small toy firmware, no 802.1X needed | [labs](labs) |

## Repository layout

```text
presentations/
  01-firmware-as-a-linux-process/
    slides.pdf            the deck, ready to present or share
    speaker-notes.md      notes for every slide
    source/               the deck's source (Claude Slides format)
  02-under-the-hood/      same layout
labs/
  README.md               start here: prerequisites and the toy device
  lab-1-a-second-target/
    README.md             the reading sheet for this lab
    starter/              what you download and work in
    solution/             the reference solution, for afterwards
  lab-2-drive-it-from-outside/
  lab-3-put-it-in-a-box/
  lab-4-break-it-on-purpose/
```

Each lab's `starter/` already contains the reference solution of the lab
before it, so any lab can be started fresh. To see exactly what a lab asks
for, compare its two folders:

```bash
diff -ru labs/lab-2-drive-it-from-outside/starter labs/lab-2-drive-it-from-outside/solution
```

## Suggested session

1. Talk 1 (45 to 60 minutes).
2. Labs 1 and 2, on your own or in pairs.
3. Talk 2, once people have felt the problems it solves.
4. Labs 3 and 4.
