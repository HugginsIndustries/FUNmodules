# The plugin's own component SVGs

`make_parts.py` writes the plugin's own knob, its still background, the jack and the screw into `res/components/`, as `<part>-<colour>.svg`, such as `knob-bg-indigo.svg`. This is the method they're made by, so a later part, such as a light, a switch or a button, gets the same look.

## Making them

- `python3 helpers/components/make_parts.py` writes every part in every colour, and prints each file's path. It needs only Python 3.
- `make -C tests/harness preview PREVIEW_DIR=<folder>` then draws them, as `docs/dev-setup.md`'s preview bullet says:
  - `Parts.svg` and its PNG: each part in each colour on a panel of each colour, at Rack's 400%, 200% and 100% zoom, drawn by `rsvg-convert`;
  - `Parts-rack.png`: the same sheet as Rack draws it, each part parsed by Rack's nanosvg and drawn by its `svgDraw` and nanovg, through `tests/harness/rack_raster.hpp`, each part in the same place as in `Parts.svg`. Judge a part's look here: it shows what Rack draws differently from an SVG renderer.
- `make -C tests/harness module-check` checks every file in `res/components/` against the rules in [What Rack draws](#what-rack-draws).

## Sizes

- Each part is its Rack counterpart's size, so it fits wherever the counterpart does: the knob Rack's Trimpot, the jack its PJ301M, the screw its ScrewBlack.
- Each file repeats its counterpart's `width` and `height` attributes as they are, in px, such as the Trimpot's `17.85552px` by `17.85938px`, so nanovg sizes the two alike to the last float bit. Rack reads an SVG's px at 75 per inch.
- The `viewBox` is in mm, so the drawing is in mm: 6.05 mm for the knob, 8.03 mm for the jack and 5.08 mm for the screw.

## The look

- Light comes from the top, as it does on Rack's own components.
  - A raised surface, such as the knob's chamfer, the jack's nut or the screw's head, is a linear gradient from a lit top to a shaded bottom.
  - A flat face on top of it has a faint gradient the other way, so it reads as flat against the curve round it.
  - A step down into a face is shaded at its top and lit at its bottom; a step up is the reverse.
  - A soft white radial highlight sits on a face's top left.
- Each part reads on a panel of its own colour, an orange knob on an orange panel, through its outline:
  - a dark edge round the outline, black at 45% to 60% opacity by palette, which separates it from a light or coloured panel;
  - a light rim just inside the edge, white along the top fading toward the bottom, which separates it from a black one;
  - Rack's shadow under a knob and a jack, a 15% black disc 10% lower, which Rack draws under every knob and port. Rack draws none under a screw, so the screw draws a soft one of its own inside its box.
- The knurl is short radial ribs, even all round: 24 on the knob's chamfer and 40 round the jack's nut.
  - They're faint, dark grooves on a light or coloured part and light ridges on a black one, so they read as texture rather than lines.
  - Rack's nanovg fades a stroke thinner than a pixel by the square of its width, so the ribs show as a light texture at 100% zoom and as grooves from 200%.
- The knob is two files, as Rack's Trimpot is: `knob-bg`, its still shading, edges and highlight, under `knob`, its ribs and pointer, which turns. So the light stays at the top while the knob turns.
  - The pointer stays on the knob's cap, from 0.3 mm to 1.75 mm from the centre of a cap 2.2 mm in radius, so it never crosses the knurl.
- The jack is a knurled nut round a flat face, the bushing's end a shade darker in the gap round it, and the hole, its lower inner wall lit.
- The screw is a pan head round a flatter top, with a Pozidriv recess: a cross with four ticks between its arms, its lower lip lit.

## Colours

- Black and white have palettes tuned by eye, in `TUNED`.
- Every other colour is worked out from its base colour, in `COLOURS`, by rules fitted to the approved orange, `ORANGE`:
  - each of orange's shades keeps its offset from orange's base colour in Oklab lightness and hue, and its share of the base's chroma, so a shade lit 0.12 lighter than orange is lit 0.12 lighter than any colour;
  - a shade sRGB can't hold keeps its lightness and hue and loses chroma, as CSS maps a colour into its gamut, https://www.w3.org/TR/css-color-4/#gamut-mapping;
  - the pointer, the ribs, the edge, the rim and the highlight are orange's.
- The script stops if orange doesn't come out exactly as approved, so the rules stay fitted to it.
- A new colour is one line in `COLOURS`. Its colours are the seven panel colours, so each part comes in each panel's colour.
- The rules suit a light or mid base colour, as the seven are. A dark one would need black's light pointer and ribs.
- Oklab is Björn Ottosson's perceptual colour space, https://bottosson.github.io/posts/oklab/: equal steps in it look equal across hues, so a rule fitted on orange shades yellow and indigo alike.

## What Rack draws

Rack draws an SVG with nanosvg, which parses it at 75 px per inch, and its own `svgDraw`, which draws nanosvg's shapes with nanovg (https://github.com/VCVRack/Rack/blob/v2.6.6/src/window/Svg.cpp). Both draw less than an SVG renderer such as `rsvg-convert`, and some of it differently. `module_check`'s `checkComponentSvgsDrawable` holds every file in `res/components/` to these rules, so the preview shows what Rack shows:

- Only the elements nanosvg reads: `svg`, `defs`, `g`, `path`, `rect`, `circle`, `ellipse`, `line`, `polyline`, `polygon`, `linearGradient`, `radialGradient` and `stop`. No text, filter, mask, clip path, `use`, image or pattern, so a shadow or a glow is a gradient, never a blur.
- Only the attributes the parts need among those nanosvg reads: no `class`, `filter`, `mask` or `clip-path`, which nanosvg skips, no `style`, which nanosvg reads but the check doesn't, so no fill or stroke hides from it there, and no `fx`, `fy`, `spreadMethod` or dashes, which `svgDraw` skips.
- Two stops at most in a gradient, since `svgDraw` paints a gradient's first and last stops only.
- No gradient on a stroke, which `svgDraw` doesn't paint.
- `fill-rule="evenodd"` on a path of more than one sub-path, such as a ring, since `svgDraw` makes an inner sub-path a hole by crossing parity whatever the rule says, as `evenodd` does.
- `fill="none"` on every line. nanosvg gives every shape a black fill unless it says otherwise, a line included, and `svgDraw` fills any shape with a fill, open or not, so nanovg draws its antialiased fringe along the line, a solid black band about a pixel wide, over what its stroke draws. No SVG renderer fills a line, so only Rack's path shows it.
- Thin strokes fade more in Rack than in an SVG renderer, as the knurl's ribs do, which no rule checks: judge thin detail in `Parts-rack.png`.

## A new part

- Its maker goes in `MAKERS`, drawn with the `Svg` class's shapes, which write only what Rack draws, and its counterpart's `width` and `height` in `RACK_SIZES`.
- It takes its colours from the palettes, so it comes in every colour, and the shared outline, `edges`, so it reads on a panel of its own colour.
- A part that moves, as the knob turns, splits into a still file for its shading and a moving one for what turns, so the light stays put.
