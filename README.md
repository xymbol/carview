# Carview

![carview in demo mode at the 1060x480 of a car screen](docs/demo.png)

The car seen from behind, heading-up, for the car screen: a dark grey hatchback on a ground
grid that streams past, the road driven so far as a ribbon in the Omarchy accent, compass
points on the horizon, and speed, gear and heading on top. Day and night follow the car's
night mode; at night the headlights light the road. Data comes from carscreen's events socket
([carscreen](https://github.com/xymbol/carscreen), `libs/events/SPEC.md`). No map tiles yet.

Built like Omarchy's own apps: C++ and Qt Quick 3D, qmake6 and make. Needs `qt6-quick3d`.

    bin/build
    build/carview            # reads $XDG_RUNTIME_DIR/carscreen/events.sock
    build/carview --demo     # a made-up drive around a block, night after a minute
    bin/test

Colours come from the Omarchy theme with the same roles as
[gauges](https://github.com/xymbol/gauges) and [cartop](https://github.com/xymbol/cartop)
(gauges' README, "Look"); `src/theme.{h,cpp}` is the same file in carview and gauges. The sky
follows the car's night mode; the text over it takes the theme's colours when the theme agrees
with the car (night sync keeps it that way), its own otherwise.

The keys match gauges' for the same jobs.

| Key | Does |
| --- | --- |
| `U` | Switch between km/h and mph (or tap the speed) |
| `T` | Start the trail over |
| `F` | Full screen |
| `?` | Show or hide the keys (`Esc` closes them) |
| `Q` | Quit |

## License

MIT, see LICENSE. The theme and translator code and the project layout follow Omacut and
Monologue (MIT, David Heinemeier Hansson), as in gauges.
