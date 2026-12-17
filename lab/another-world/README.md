# Another World patches

rawgl, Gregory Montoir's engine for Another World, states no license, so a port of it is not published here. Only its patch is:

- `0001-tinylogic-video.patch`: with `TINYLOGIC` defined, each frame's page is copied to the guide's 320x200 pixel screen, and its 16 colors to the screen's palette. It includes `tl.h` from the port's platform layer, which is not published, so it does not build on its own.

## Source and applying the patch

rawgl is at https://github.com/cyxx/rawgl, commit `049e4ade49543a12414f68a7838a94ec0a6c149d`. `fetch.sh` clones it into `src/` and applies the patch:

```
git clone https://github.com/cyxx/rawgl src
git -C src checkout 049e4ade49543a12414f68a7838a94ec0a6c149d
git -C src apply ../patches/0001-tinylogic-video.patch
```

The game's data is not included or fetched.
