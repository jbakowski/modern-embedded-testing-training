# Talk 1: Firmware as a Linux process

![Cover](cover.png)

Modern testing for STM32 + FreeRTOS firmware: philosophy, tooling, and a real
802.1X case study. 22 slides, 45 to 60 minutes.

- [slides.pdf](slides.pdf)
- [speaker-notes.md](speaker-notes.md)
- [source/](source): the editable deck (Claude Slides format)

## Outline

| Slides | Section |
| --- | --- |
| 1 to 4 | Why testing only on the board doesn’t scale |
| 5 to 7 | One codebase, two targets: the Linux build as a test vehicle, and its honest limits |
| 8 to 10 | Method: the test ladder, six principles, abstracting over the device under test |
| 11 to 13 | Modern tooling, layer by layer, and treating every test run as data |
| 14 to 20 | Case study: 802.1X, the testbed, the traps, the negative matrix, how it runs today |
| 21 to 22 | The labs, and three takeaways |
