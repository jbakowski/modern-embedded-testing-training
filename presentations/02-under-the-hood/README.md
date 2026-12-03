# Talk 2: Under the hood

![Cover](cover.png)

Testing 802.1X on the panel’s Linux target: the environment, the runner, the
YAML suites, and what broke along the way. 25 slides, about 60 minutes.

- [slides.pdf](slides.pdf)
- [speaker-notes.md](speaker-notes.md)
- [source/](source): the editable deck (Claude Slides format)

## Outline

| Slides | Section |
| --- | --- |
| 1 to 3 | What exists today, stated honestly |
| 4 to 6 | The device under test: the real firmware built for a Linux host |
| 7 to 10 | The environment: one network namespace, six services, no bridge |
| 11 to 13 | Driving the panel through the shipping console client |
| 14 to 19 | The YAML suites, the runner, the pytest mapping, the PKI |
| 20 to 22 | Running it and reading the results |
| 23 to 25 | Lessons learned and what comes next |
