# recompiler

## add Functional

- [Player](../../../core/recompiler/player/Player.mm) and [DisplayMode](../../../core/recompiler/player/DisplayMode.hpp) (iOS player) - Fill, Stretch and Zoom scale the Metal view after the AGC driver has letterboxed the picture into a drawable the size of the window, so zooming enlarges those pixels instead of rendering more, and the scale assumes the PS5's 16:9 output rather than reading the title's video-out size. Mouse positions from libSceVideoOut still map to the unscaled picture. Closes when: the presentation pass crops and scales from the display buffer for the chosen mode and reads the output size.
