# Ideas

## Motion commands

The watch's motion sensor already counts steps. It can also detect double taps and wrist tilts, and its signal is wired to a pin that can wake the watch. The Watchy library does not wake on it, so that part needs a workaround and a trial on the wrist. Nothing here is built yet.

| Idea | Works while asleep? | Battery cost | Risk |
|---|---|---|---|
| Skip screen updates when face down or off the wrist | Checked at each minute | May save power | Low |
| Tilt + button: how you hold your wrist changes what a press does | Yes, the button wakes it | Almost none | Low |
| Double tap for next face or launch details | Yes | Low, plus false taps | Medium |
| Wrist flick to show details for a few seconds | Yes | Higher; normal movement can trigger it | High |
| Tilt to scroll long details or a menu | Only while open | Low in short use | Medium |
| Tilt maze or level tool | Only while open | High while open | Medium |

First step: a hidden Motion Test screen that shows taps and tilts as they happen. Wear it for a day and count false triggers before giving a gesture a real job. Then try double tap for launch details.

## Faces

ISS overhead passes, Mars time, tides, orrery, generative patterns. The guide linked from the README has the full list.
