# Imperium Borealis

The design behind madebykapec: Roman gold, Norse ice and a bit of cyberpunk neon over a dark field of hexagons. I keep these notes so I can build new pages in the same style, use it in other projects later, and regenerate the emblem and the background when I need to.

The code is the real reference. Colours and components live in `assets/site.css`, the emblem and the runes in `tools/hexfield/emblem.py`, the background in `tools/hexfield/hexfield2.c` and `render.sh`. If these notes and the code ever disagree, the code is right and the notes need fixing.

Older looks: the neon synthwave design is commit `96bc60b`, and the circuit K emblem is the tag `emblem-k`.

Version 3.1, 22 December 2026.

Quick links:

- A new page on this site: 14.1, then the snippets in 13.
- Using the style somewhere else: 14.2.
- Writing a name in runes, or a new emblem: 5.1 and 8.
- Changing the background: 9.
- Things that already went wrong once: 14.3.
- Before pushing: 14.4 and 14.5.

## 1. The idea

Three layers, each with its own job:

| Layer | What it stands for | Where you see it |
|---|---|---|
| Roman | order and craft, things built to last | gold, Cardo capitals, Roman numerals, the laurel, inscriptions like `KAPEC · FECIT`, the year as `MMXXVI` |
| Norse | grit and watchfulness | ice blue, Elder Futhark runes, the round shield, the North Star, Yggdrasil and Asgard in the footer |
| Cyberpunk | the present: code, systems, neon | scanlines, the glitching title, monospace labels, the targeting reticle, crimson accents, glow |

The hexagon is the basic shape: the background prisms, the emblem's frame, the icon frames. Each screen gets one focal light. On the home page that's the glowing gold prism in the background, and everything else stays dark. The starting point was the hero on hiddenlayer.com, a dark field of beveled blocks with one glowing block, done here with hexagons.

## 2. Ground rules

1. Static HTML and CSS. No scripts.
2. Nothing loads from outside: fonts and images live in the repo, no CDNs.
3. Dark only (`color-scheme: dark`).
4. Motion is decoration. Nothing depends on it, and all of it stops with `prefers-reduced-motion: reduce`.
5. Colours keep their jobs. Gold is the brand and the main action. Ice is information, status and links. Crimson is for small accents only (separators, prompts, the glitch), never for body text.
6. Text always sits on a darkened part of the background: the left side on landscape screens, around the centred text column on ultrawide screens, the bottom on phones.
7. None of the symbols that extremists have taken over (5.3).
8. The repo is public, so no personal details, account or service setup, security details or anything else exploitable goes into files, comments or commit messages.

## 3. Colours

Contrast is measured against `--bg` (WCAG 2.1, where 4.5 is the minimum for body text).

| Token | Value | Role | Contrast |
|---|---|---|---|
| `--bg` | `#05080c` | page ground | |
| `--bg-2` | `#0a1118` | raised ground | |
| `--text` | `#e4ebf1` | body text | 16.7 |
| `--muted` | `#95a4b1` | secondary text, HUD | 7.9 |
| `--gold` | `#f0b54a` | brand, numerals, primary button | 10.9 |
| `--gold-hi` | `#ffe6a6` | headings, highlights, hover | 16.4 |
| `--gold-lo` | `#a8701f` | bottom of gold gradients | |
| `--ice` | `#46e6ff` | links, status, runes, kickers | 13.4 |
| `--ice-hi` | `#c8fbff` | rune strokes, emphasis | 17.9 |
| `--crimson` | `#ff2d55` | `//` separators, `>` prompt, glitch, emblem boss | 5.5 (accents only) |
| `--panel` | `rgba(7,12,18,.8)` | glass panels | |
| `--line` | `rgba(240,181,74,.26)` | gold hairlines | |
| `--line-ice` | `rgba(70,230,255,.26)` | ice hairlines | |
| `--band` | `116px` (`92px` on phones and phones held sideways) | height of the sticky header band; the hero subtracts it | |

A few fixed colours live outside the tokens: button text `#1a1206` on gold (contrast 10.1), the lede `#c9d4dd` and card text `#b9c5cf`.

Glows use the same colours at 35 to 60% opacity in `text-shadow`, `box-shadow` or `drop-shadow`, for example `0 0 18px rgba(240,181,74,.42)` for gold and `0 0 8px rgba(70,230,255,.55)` for ice.

Here's the CSS version, the `tokens` layer in `site.css`:

```css
:root {
  --bg: #05080c; --bg-2: #0a1118;
  --gold: #f0b54a; --gold-hi: #ffe6a6; --gold-lo: #a8701f;
  --ice: #46e6ff; --ice-hi: #c8fbff; --crimson: #ff2d55;
  --text: #e4ebf1; --muted: #95a4b1;
  --panel: rgba(7, 12, 18, 0.8);
  --line: rgba(240, 181, 74, 0.26); --line-ice: rgba(70, 230, 255, 0.26);
  --serif: "Cardo", "Palatino Linotype", Palatino, "Book Antiqua", Georgia, serif;
  --mono: ui-monospace, "Cascadia Code", "JetBrains Mono", "SFMono-Regular", Menlo, Consolas, monospace;
  --sans: system-ui, -apple-system, "Segoe UI", Roboto, sans-serif;
  --wrap: min(1240px, 100% - 40px);
  --band: 116px; /* 92px on phones and phones held sideways */
  color-scheme: dark;
}
```

And the same set in the W3C design tokens format, for apps and other tools (alpha is the last two hex digits):

```json
{
  "color": {
    "bg":       { "$type": "color", "$value": "#05080c", "$description": "page ground" },
    "bg-2":     { "$type": "color", "$value": "#0a1118", "$description": "raised ground" },
    "text":     { "$type": "color", "$value": "#e4ebf1", "$description": "body text" },
    "muted":    { "$type": "color", "$value": "#95a4b1", "$description": "secondary text, HUD" },
    "gold":     { "$type": "color", "$value": "#f0b54a", "$description": "brand, primary action" },
    "gold-hi":  { "$type": "color", "$value": "#ffe6a6", "$description": "headings, highlights, hover" },
    "gold-lo":  { "$type": "color", "$value": "#a8701f", "$description": "bottom of gold gradients" },
    "ice":      { "$type": "color", "$value": "#46e6ff", "$description": "links, status, runes" },
    "ice-hi":   { "$type": "color", "$value": "#c8fbff", "$description": "rune strokes, emphasis" },
    "crimson":  { "$type": "color", "$value": "#ff2d55", "$description": "small accents only" },
    "panel":    { "$type": "color", "$value": "#070c12cc", "$description": "glass panels" },
    "line":     { "$type": "color", "$value": "#f0b54a42", "$description": "gold hairlines" },
    "line-ice": { "$type": "color", "$value": "#46e6ff42", "$description": "ice hairlines" }
  },
  "font": {
    "serif": { "$type": "fontFamily", "$value": ["Cardo", "Palatino Linotype", "Palatino", "Book Antiqua", "Georgia", "serif"] },
    "mono":  { "$type": "fontFamily", "$value": ["ui-monospace", "Cascadia Code", "JetBrains Mono", "SFMono-Regular", "Menlo", "Consolas", "monospace"] },
    "sans":  { "$type": "fontFamily", "$value": ["system-ui", "-apple-system", "Segoe UI", "Roboto", "sans-serif"] }
  },
  "size": {
    "content-max": { "$type": "dimension", "$value": "1240px" },
    "header-band": { "$type": "dimension", "$value": "116px", "$description": "92px on phones" }
  }
}
```

If a token changes in `site.css`, update both blocks.

## 4. Type

| Use | Font | Size | Style |
|---|---|---|---|
| Title (`.brand`) | Cardo 400 | `clamp(2.15rem, 6.4vw, 5.1rem)`; `9.4vw` on phones; `5.2vw` on phones held sideways | uppercase, tracking .07em, gold gradient, one line |
| Logo text | Cardo 700 | 1.05rem; 0.88rem on phones; 0.8rem at 400 px and below | uppercase, tracking .22em (.16em on phones, .12em at 400 px and below) |
| Card heading | Cardo 700 | 1.25rem | uppercase, tracking .16em, `--gold-hi` |
| Roman numeral (`.card__num`) | Cardo 400 | 2.6rem | `--gold` with glow |
| Panel heading (`h1` in `.panel`) | Cardo 700 | `clamp(1.6rem, 6vw, 2.3rem)` | `--gold-hi` |
| Panel section (`h2` in `.panel`) | monospace 600 | 0.9rem | uppercase, `--ice`, a crimson `//` before it |
| Kicker, status, nav links, buttons, section titles, HUD, sigils | monospace 500 to 700 | 0.68 to 0.82rem | uppercase, tracking .14 to .32em |
| Breadcrumbs | monospace 600 | 0.9rem (0.84rem on phones) | |
| Body | system-ui | 17px / 1.65 | `--text` |
| Lede | system-ui | `clamp(1rem, 2.4vw, 1.14rem)` | `#c9d4dd`; `<em>` gold, `<strong>` ice |

Cardo (SIL Open Font License, `assets/fonts/OFL.txt`) is self-hosted as a WOFF subset with Latin and Latin Extended letters, about 50 KB for both weights. Its wide-tracked capitals give the look of a Roman inscription. Keep `OFL.txt` next to the fonts wherever they go. Monospace and sans use the system fonts, so nothing else gets downloaded.

Runes are never set in a font. Support for the Runic block varies too much between devices, so they're drawn as strokes (5.1). Words like the brand name are written in lowercase in the HTML and uppercased by the CSS, so screen readers read them as words.

## 5. Motifs

### 5.1 Runes

Runes are drawn as polylines with round caps. `tools/hexfield/emblem.py` has all of them and prints SVG you can paste straight in:

```sh
python3 tools/hexfield/emblem.py list                                  # every rune it can draw
python3 tools/hexfield/emblem.py rune raidho                           # a card sigil glyph (48x48 icon, 22 tall)
python3 tools/hexfield/emblem.py runeline kaun ansuz perthro ehwaz kaun   # a name for .runeline (18 tall, dots between)
```

| Rune | Name | Sound | Used for |
|---|---|---|---|
| ᚠ | fehu | f | background tiles |
| ᚢ | uruz | u, v | background tiles |
| ᚦ | thurisaz (thorn, defence) | th | the "Security" card; background tiles |
| ᚨ | ansuz | a | KAPEC; background tiles |
| ᚱ | raidho (journey) | r | the "Automation" card; background tiles |
| ᚲ | kaun (torch, craft) | k, c | KAPEC; the "Software" card; background tiles |
| ᚷ | gebo | g | background tiles |
| ᚹ | wunjo | w | background tiles |
| ᚺ | hagalaz | h | background tiles |
| ᚾ | naudiz | n | background tiles |
| ᛁ | isa | i | background tiles |
| ᛃ | jera | j, y | background tiles |
| ᛇ | eihwaz | ei | background tiles |
| ᛈ | perthro | p | KAPEC; background tiles |
| ᛒ | berkano | b | background tiles |
| ᛖ | ehwaz | e | KAPEC; background tiles |
| ᛗ | mannaz | m | background tiles |
| ᛞ | dagaz | d | background tiles |
| ᛚ | laguz | l | available for names; not on the background tiles |

The background tiles use the first 18. `build_glyphs()` in `hexfield2.c` has exactly the same shapes.

To write a name, use one rune per sound. C and K are both kaun, Q is kaun + wunjo, X is kaun + gebo. KAPEC is `ᚲᚨᛈᛖᚲ`. There's deliberately no rune for T, O, S or Z: tiwaz, othala and algiz are left out (5.3), and so is sowilo, so it can never end up doubled. Spell around those letters, or let a dot stand in.

Runes are separated by dots, and a line of runes ends with a short gold rule and a diamond. New shapes go into `RUNES` in `emblem.py` as polylines (y up, inside -0.5 to 0.5). Only add them to `build_glyphs()` as well if they should show up on the background tiles, because that changes the render.

### 5.2 Roman touches

Numerals are for years (`MMXXVI`) and for order (I, II, III), never 01, 02, 03. The background's numeral tiles show I, III, IV, VII, IX, XII, XIV and XX. Inscriptions use interpuncts: `KAPEC · FECIT` is Latin for "Kapec made it", the old maker's signature, and the pattern is `<NAME> · FECIT // <year in numerals>`. The laurel (victory) and the North Star are in the emblem.

### 5.3 Symbols I never use

Othala ᛟ, algiz ᛉ, tiwaz ᛏ, sowilo ᛊ (above all doubled, ᛊᛊ), the valknut, the wolfsangel and the black sun. Extremist groups have taken them over, so they stay out, even as decoration.

### 5.4 Footer lines

Short monospace lines in capitals:

- `SYS // YGGDRASIL NODE IX`
- `ROMA ↔ ASGARD`
- `● ONLINE`
- `> WORK IN PROGRESS ▌`
- `◆ KAPEC · FECIT // MMXXVI`

Keep them fictional. No real places, addresses or personal data.

## 6. Light and motion

These came out of going through the background frame by frame, and they hold for anything that glows or moves:

- One focal light. Everything else is dark or dim.
- Light wakes in order. Nothing glows until the scan reaches it: the runes as the line crosses them, the crosshair when it's found. At the end everything goes out again. That gives the scan a reason and the loop a small story.
- A glow is never cut off. It fades with distance from its source and never stops at a straight edge, an angle or a mask boundary, because that looks like an invisible wall.
- No lingering dotted or dashed light. A scan's trail is gone within a second.
- Sparks are round, soft dots. Squares read as pixels, not light.
- One running light traces the hexagon's outline, starting at the front and going round once. Two lights from one spot looked busy.
- Keep the glow tight around each light, with only a little wide bloom. Wide bloom on its own makes everything look blurry.
- A very dim light sits in the seams between the hexagons, always on, so the grid stays readable while the loop is dark.

The CSS motion on the pages:

| Name | Element | Timing | What it does |
|---|---|---|---|
| hero loop | `.bg__video` | 18 s, looping | the scan wakes the runes and finds the hexagon; it lights up, rises, hovers, sinks back and everything goes dark (see 9.2) |
| `glitch-a/-b` | `.brand::before/::after` | 8 s steps, active about 90 to 96% of the cycle | crimson and ice slices jump sideways |
| `blink` | `.status__cursor`, `.hud__status` | 1.1 s / 2.4 s steps | terminal cursor, status dot |

The scanlines (`body::after`) don't move. With `prefers-reduced-motion: reduce`, every CSS animation and transition stops and the video is swapped for a still of the risen hexagon.

## 7. Accessibility

- Contrast: see section 3. Body and secondary text are 7.9 or more.
- Decorative things (the background, the video, runes, icons) are `aria-hidden="true"`. The video has no sound, plays muted and can't be focused (`tabindex="-1"`). The glitch copies use `content: attr(data-text) / ""`, so they're not read twice.
- Focus: a 2 px gold outline with a 3 px offset on links and buttons.
- Reduced motion: see section 6.
- Language: the pages are `lang="en"`. Set `lang` per page if one is in another language.

## 8. The emblem

The emblem comes in three files, all with viewBox 240:

- `assets/mark.svg`, the full emblem, for 2x and 3x screens.
- `assets/mark-1x.svg`, the same drawing for ordinary screens, up to 1.5x (desktop monitors, and laptops set to 125% or 150%). On a 1x screen the header's 64 px are only 64 real pixels, so this copy has one tight glow instead of a doubled one, lines about 50% heavier and a fainter dashed hexagon. The hexagon is 1.5% larger, so its upright sides land on whole pixels at 64 and 48 px, and the crosshair arms are wide enough to fill the two pixels they straddle. Never use it on its own: it only looks right small, on those screens.
- `assets/favicon.svg`, the simplified version for the browser tab and anything under 32 px.

Pages load the emblem with `srcset`, so each screen picks its file and no script is needed: `src="mark-1x.svg" srcset="mark-1x.svg 1.5x, mark.svg 2x"` (the full tags are in 13). Browsers count `src` as the 1x choice, so it has to be the small copy too; with the `1.5x` they use it up to 1.5x, and from about 1.75x they take the full one.

Give it at least 48 px on desktop screens; on 2x and 3x screens 34 px is fine. The header shows it at 64 px with 10 px of space above and below (52 px with 8 px on phones and phones held sideways). The breadcrumb bar on the text pages uses 48 px with 12 px around it, and 34 px on phones.

All three files are generated, so edit the script rather than the SVGs: `python3 tools/hexfield/emblem.py assets`. The two sets of line weights are `FULL` and `SMALL` at the top of `emblem.py`. For another name, change `SHIELD_WORD` (rune names from 5.1) and run it again.

From the outside in:

1. A pointy-top hexagon in a gold gradient, stroke 3, with gold nodes at its six corners.
2. A dashed ice hexagon inside it, at 40% opacity, with nine dashes per side and a dash centred on every corner.
3. A gold laurel wreath, open at the top, with a crimson ribbon where the branches meet. The outer leaves stay inside the dashed hexagon.
4. A gold four-point North Star in the opening of the laurel.
5. A Norse round shield: an ice rim (stroke 4) and an inner ring, with the name in runes (`SHIELD_WORD`, 13 units tall, stroke 2.2) between them, upright towards the outside and separated by dots.
6. In the middle, an ice targeting reticle with four ticks, a crimson boss ring and a gold centre.

All strokes have round caps and joins, and everything uses the `#glow` filter.

In December 2026 I tried simpler small versions and a cleaned-up variant (upright runes, a crimson diamond instead of the ribbon, a solid inner hexagon) and decided against them. The emblem stays as it is; it needs enough room, and a tuned copy for ordinary screens. Later the runes grew so they read as runes on a phone, and a ribbon with notched tails was tried and left out.

## 9. The background

A ray-marched scene of beveled hexagonal prisms, rendered as an 18-second loop that plays muted behind the first screen, plus still frames of the same scene. It's brand-neutral (the crosshair on the focal prism is a generic reticle), so another project can use the files as they are.

### 9.1 The scene

- Tiles: hexagons with large rounded corners (`RC`), a thin bevel on the top edge (`RE`) and narrow gaps (`GAP`), at three heights.
- Lighting: three softboxes over a dark sky. The tops stay almost black with a soft sheen, and each bevel catches a thin bright line. The main light comes from the side, so the tops don't reflect it head-on.
- The focal prism (`hero` in the code): a dark cap with an engraved crosshair on a frosted glass body with a gold light inside. Its six neighbours sit level with it, so it can rise out of a flat platform, and its gold light falls on them and into the gaps.
- Glowing tiles: about 4% of the tops carry an ice rune and about 2% a gold Roman numeral (5.1, 5.2). They're only engravings until the scan reaches them.
- Seam light: a very dim ice light just below the lips of the gaps, always on. It fades with depth, so the wider holes where three tiles meet don't turn into dots.

### 9.2 The loop

18 seconds at 24 fps: dark, a scan that wakes the runes, lock-on, light, rise, hover, sink, light out, dark again.

| Time | What happens |
|---|---|
| 0.0 to 0.6 s | dark: only the seam light; the prism sits flush and unlit, the crosshair and the runes are only engravings |
| 0.6 to 2.5 s | one scan: a thin ice line sweeps the field away from the camera and the bevels behind it light up; each rune and numeral flickers on as the line crosses its tile and stays lit |
| when the line crosses the prism (about 1.5 s) | lock-on: the crosshair flickers on like neon, flashes ice and settles to gold |
| right after | one gold light runs round the cap's outline, from the point nearest the camera round the right side first, until it closes the loop; its start is a soft round end and its head has a comet-like flare; the glass light comes on and a hint of it leaks from the gaps |
| 2.5 to 3.5 s | the scan's trail fades out completely |
| 3.0 to 4.6 s | the prism pops up (ease-out with a 2% overshoot); the light spreads over its neighbours |
| 4.6 to 12.4 s | it hovers with a slight bob and a breathing glow; sparks rise around the cap |
| 12.4 to 14.6 s | it sinks back (ease-in-out) |
| 14.5 to 16.5 s | the light goes out: first the glass, then the crosshair; the runes and numerals go out one by one, each with a stutter |
| 16.5 to 18.0 s | dark; the last frame matches the first, so the loop is seamless |

The times are `#define`s at the top of the timeline in `hexfield2.c` (`T_SCAN`, `T_RISE`, `T_SINK`, `T_OFF`). The lock-on time follows from where the prism sits in the scan's path.

### 9.3 Files and crops

Each screen shape gets its own render, at the size it's shown, so the browser doesn't have to crop it hard or upscale it.

| Framing | Served when | Resolution | Camera (yaw, pitch, dist, fov, hx, hy) |
|---|---|---|---|
| wide | landscape windows up to 2.1:1 | 2560×1440 | 20, 50, 19, 32, 0.66, 0.43 |
| ultra | windows wider than 2.1:1 (`min-aspect-ratio: 21/10`, ultrawide monitors) | 3440×1434 | 20, 50, 19, 30, 0.64, 0.44 |
| tall | `max-aspect-ratio: 4/5` (phones) | 1080×1920 | 20, 56, 21, 46, 0.64, 0.27 |

| File | Size | What it is |
|---|---|---|
| `assets/bg/hero-wide.mp4` | 4.2 MB | the loop, wide framing (H.264) |
| `assets/bg/hero-ultra.mp4` | 5.1 MB | the loop, ultra framing |
| `assets/bg/hero-tall.mp4` | 2.4 MB | the loop, tall framing |
| `assets/bg/poster-{wide,ultra,tall}.webp` | 89, 110, 45 KB | the loop's first frame (the dark field with its seam light), shown until the video plays, or instead of it if the browser blocks autoplay (iOS Low Power Mode) |
| `assets/bg/still-{wide,ultra,tall}.webp` | 124, 149, 65 KB | the prism risen (9 s), for reduced motion and the text pages |

The camera stands far enough back that the prism is one block among many, with a few runes and numerals in view.

### 9.4 On the page

`.bg` covers only the first screen (`position: absolute`). It scrolls away with the hero section, so text never slides over the prism, and its bottom fades into `--bg`.

- Video over poster: `.bg__video` (`object-fit: cover`) sits on top of the poster, which is the `.bg` background with the same framing. The page looks the same before the video starts, or if it never does, and browsers that block autoplay don't show a play button.
- One file per screen shape: each `<source>` has a `media` attribute, so phones load only the tall file, ultrawide windows only the ultra one and everything else only the wide one. The tall and ultra sources come first; the wide one has no `media` and catches the rest.
- Stable heights: the box uses `max(560px, 100vh)` on landscape screens and `min(177.78vw, 100vh)` in portrait (the tall video's own shape). Never `svh` or `dvh` (14.3).

On top of the image:

- `.bg::before` holds the gradients that keep text readable: dark from the left on landscape screens and from the bottom on portrait ones. On ultrawide windows the text column sits mid-screen, so the gradient darkens around it (stops at `calc(50% ± …px)`) and stays light on the far left, where the field shows.
- `.bg--dim`: the text pages show the risen still, with `.bg__veil` covering it at 62%.
- With reduced motion, the video is hidden and the risen still shows instead.

### 9.5 Rendering it again

`tools/hexfield/render.sh` rebuilds all nine files in about 35 minutes on two cores. It needs gcc with OpenMP, ffmpeg with libx264 and Python 3 with Pillow.

`hexfield2.c` works in two passes, so an animated loop takes minutes instead of hours:

- `static` renders the scene once with the prism's cell left empty, in layers. `L0` is the lit stone without any glow, `L1` the prism's light at full strength. It also keeps each pixel's surface position, bevel factor, glyph mask (with its brightness) and seam light for the effects, and inside the prism's screen box it keeps all of that per sample, for clean edges.
- `frames` draws the prism at its height for each moment, mixes in `L0 + k·L1` and the seam light, switches each rune and numeral on or off, adds the scan, the rune flares and the sparks, then applies bloom, a filmic tone map, the vignette and dithering, and writes 8-bit frames to ffmpeg.

```sh
cd tools/hexfield && gcc -O3 -march=native -ffast-math -fopenmp hexfield2.c -o hexfield2 -lm
./hexfield2 static 640 360 1 20 50 19 32 0.66 0.43 /tmp/test   # seconds: a quick preview of the layers
./hexfield2 frames /tmp/test 24 9.0 1 test.ppm                 # one frame at 9 s
```

| Argument | Meaning |
|---|---|
| `SPP` | samples per pixel, a square number (1 for tests, 9 for final) |
| `yaw`, `pitch` | camera angle in degrees around the prism and downwards |
| `dist`, `fov` | camera distance and vertical field of view (more distance means more, smaller hexagons) |
| `hx`, `hy` | where the prism lands in the image, as fractions from the left and the top (lens shift, no rotation) |

| Knob in `hexfield2.c` | What it changes |
|---|---|
| `GAP`, `RC`, `RE` | gap, corner rounding, bevel |
| `RING_TOP`, `HERO_UP`, `CAP_T` | the prism's flush height, risen height and cap thickness |
| `cell_top()`, `cell_kind()` | the height levels; how many tiles carry a rune or a numeral |
| `build_glyphs()` | the rune and numeral shapes on the tiles |
| `SEAM_COL`, `SEAM_K`, `seam_light()` | the seam light: colour, strength (0.055) and how it fades with depth |
| `glyph_on()` | when each rune and numeral switches on and off |
| `trace_setup()`, `tr_dist()`, `TR_START` | the running light on the outline: where it starts, how far it has run, its glow as a distance to the lit part, and the head's flare |
| `BLOOM_T`, `BLOOM_W` in `post()` | the tight glow (0.22) and the wide glow (0.44); more tight glow means crisper lights, more wide glow means more haze |
| `S1`, `S2`, `S3` in `setup_camera()`, `env_spec()` | the softboxes: direction, size and strength (the bevel lines) |
| `alb` and the diffuse factors in `shade_satin()` | the darkness of the stone |
| `rim`, `hot` in `shade_hero()` | the glass colour |
| `emblem_dist()` | the crosshair on the cap |
| `state_at()`, `T_SCAN`, `T_RISE`, `T_SINK`, `T_OFF` | the whole timeline |
| `scan_fx()` | the scan line, its trail and the rune flares |

The environment variables `SEAM_K`, `SEAM_GOLD`, `BLOOM_T` and `BLOOM_W` let you try values in the `frames` pass without recompiling.

Some variants:

- A cold version: change every gold light to an ice tone. That's `g` in `shade_satin()` (the prism's light on its neighbours, stored by the `static` pass, so run that again), `rim`, `hot` and the cap's under-light in `shade_hero()`, and the spark colour `ec` in the `frames` pass.
- Another framing: add a line to `render.sh` with its own resolution and camera, a `<source>` with its `media` query in the HTML, and the poster and still in `site.css`.
- Another rhythm: change the `T_*` times. Keep every channel at zero at 0 s and 18 s, so the loop stays seamless.

For quality: render each framing at the size it's shown, never smaller. Encode with H.264 CRF 18, `aq-mode=3`, `deblock=-1,-1`, `yuv420p` and `+faststart`, and save stills as WebP at quality 90. Then check the loop seam (first and last frame within 1 of 255 per channel) and that the poster matches the first frame.

## 10. How the CSS is organised

`assets/site.css` is one file, organised with cascade layers in ITCSS order (generic to specific), BEM-lite names, and layout classes kept apart from components (the CUBE CSS idea).

```css
@layer reset, tokens, base, layout, components, utilities;
```

| Layer | Holds | Rule |
|---|---|---|
| `reset` | `box-sizing` | nothing else |
| `tokens` | every colour, font and width (`:root`) | the only place for raw values that repeat |
| `base` | plain elements: `html`, `body`, `a`, `code`, focus rings, the scanlines, the global reduced-motion switch | no classes |
| `layout` | `.wrap`, `.grid-3`, `.reading` | where things sit: width, columns, centring |
| `components` | everything in section 11 | how things look; a component never sets its own outer width or side margins |
| `utilities` | `.sr-only` | single-purpose helpers |

A later layer always wins over an earlier one, whatever the selector. So a utility beats any component, a component beats any base style, and nothing needs `!important` (the one exception is the reduced-motion switch in `base`).

| Kind | Pattern | Example |
|---|---|---|
| Component | one word | `.card`, `.btn`, `.panel` |
| Part | `block__part` | `.card__num`, `.sigil__glyph`, `.btn__icon` |
| Variant | `block--variant`, added next to the block class | `class="btn btn--small"`, `class="bg bg--dim"` |
| State | an ARIA attribute, not a class | `[aria-current="page"]`, `[aria-expanded="true"]` |
| Layout | a plain word in `layout` | `class="hero wrap"` |

A few more habits:

- Media queries sit right after the rules they change, in the same layer, never collected at the end of the file.
- Text inside `.panel` is styled by element (`h1`, `h2`, `p`, `ul`, `li`) through `:where()`. That has zero specificity, so any class on such an element still wins.
- Every class in the HTML exists in the CSS.
- URLs in `site.css` are relative to `assets/` (`fonts/…`, `bg/…`), so the folder can move as a whole.
- Cascade layers need a browser from 2022 or later (Chrome 99, Safari 15.4, Firefox 97). Older ones show the page unstyled.
- It stays one file until it passes about 800 lines. Then it gets split into `tokens.css`, `base.css`, `layout.css` and `components.css`, linked in that order with `<link>` tags (not `@import`, which loads one file after the other), with the `@layer` statement at the top of the first one.
- A refactor shouldn't change the look. Check it with `tools/vrt/` (14.5).

## 11. Components

"Any" means the component works on any page. "Home" and "text" mean it was made for that kind of page.

| Class | Scope | What | Parts and variants |
|---|---|---|---|
| `.bg` | any | the hexagon field behind the first screen (9.4) | `.bg__video` (the loop), `.bg__veil`; `.bg--dim` for text pages |
| `.masthead` | home | sticky full-width band around the bar | solid `--bg` above the bar (`--gap`: 14 px, 10 px on phones), fading out below it, so nothing scrolling past shows around the bar; 116 px tall (92 px on phones and phones held sideways), stored as `--band`, which the hero's height subtracts |
| `.nav` | home | floating glass bar inside `.masthead` (with `.wrap`) | `.nav__list`, `.nav__item` (a flex box, 14.3), `.nav__link`; `.nav__item--optional` is hidden at 720 px and below |
| `.logo` | any | emblem and wordmark | `.logo__mark`: 64 px with the bar's padding around it (bar 86 px); 52 px on phones (bar 70 px). `.logo__text`: smaller at 400 px and below, hidden at 380 px and below |
| `.btn` | any | gold "forged plate" with a dark icon cell | `.btn__label`, `.btn__icon`; `.btn--small` (nav), `.btn--large` (hero) |
| `.hero` | home | the first screen (with `.wrap`) | `.hero__inner` holds the text |
| `.kicker` | any | `◆ TEXT // TEXT` above a title | `.kicker__diamond`, `.kicker__sep` (crimson); `.kicker--small` on text pages |
| `.brand` | home | the gold title with the glitch | **needs `data-text` equal to its text**; one line (`white-space: nowrap`, `width: fit-content`) |
| `.runeline` | any | a name in runes, then a gold rule with a diamond | `.runeline__runes` (from `emblem.py runeline`), `.runeline__rule` |
| `.lede` | any | intro paragraph | `<em>` is gold, `<strong>` is ice |
| `.status` | any | `> text ▌` | `.status__prompt` (crimson), `.status__cursor` (blinking gold block) |
| `.pillars` | home | a section of cards (with `.wrap`) | |
| `.section-title` | any | `// TITLE ─────` | |
| `.card` | any | glass card with 16 px cut corners and a gold-to-ice hairline | `.card__top`, `.card__num` (Roman numeral), `.card__title`, `.card__text` |
| `.sigil` | any | a label and a rune in a hexagon | `.sigil__icon` (the SVG), `.sigil__hex`, `.sigil__glyph` (from `emblem.py rune`) |
| `.hud` | any | footer status bar (with `.wrap`) | `.hud__status` (blinking ice dot), `.hud__copyright` (gold) |
| `.crumbs` | text | breadcrumb bar | `.crumbs__mark` (48 px; 34 px on phones, where a bigger one would wrap the crumbs), `.crumbs__link`, `.crumbs__sep`, `.crumbs__here` |
| `.panel` | text | glass panel with a gold bracket top left and an ice one bottom right | prose inside it (`h2` gets a crimson `//`), `.panel__meta` (date line), `.panel__foot` (links) |

Layout classes: `.wrap` (the shared 1240 px content width), `.grid-3` (three columns, one at 900 px and below) and `.reading` (the 46rem column of the text pages).

## 12. Layout and breakpoints

- Container: `--wrap: min(1240px, 100% - 40px)`, applied with the `.wrap` class. The nav, hero, sections and footer all share it.
- Scrolling: the background belongs to the first screen and scrolls away with the hero, while the header band stays. Sections below sit on `--bg`, and a faint gold glow (on `body`) closes the page. Anchor targets get `scroll-margin-top` (`--band` minus 8 px), so they land just below the bar. The page uses `overflow-x: clip`, not `hidden`.
- Hero: as tall as `.bg` minus the band (`--band`). On landscape screens the text is vertically centred on the left and at most 760 px wide (the lede 34rem). On portrait screens it sits at the bottom, with `6vh` padding.

| Condition | Change |
|---|---|
| `max-width: 900px` | `.grid-3` in one column |
| `max-width: 720px` | compact header (bar 70 px, emblem 52 px, `--band` 92 px), `.nav__item--optional` links hidden, title `9.4vw`, breadcrumb emblem 34 px |
| `max-width: 420px` | breadcrumbs: smaller text and gaps |
| `max-width: 400px` | wordmark 0.8rem with tracking .12em, so the emblem, the wordmark and the button fit the bar |
| `max-width: 380px` | logo wordmark hidden (emblem only) |
| `orientation: landscape` and `max-height: 520px` | phones held sideways: the compact header too (the nav links stay), hero text at most 50% wide, title `5.2vw`, so it stays clear of the prism |
| `max-aspect-ratio: 4/5` | tall video and stills, `.bg` height `min(177.78vw, 100vh)`, bottom-weighted overlay, hero text at the bottom |
| `min-aspect-ratio: 21/10` | ultrawide video and stills, the gradient centred on the text column |

## 13. Snippets

The snippets use root-relative URLs (`/assets/…`) and `?v=N`. Replace `N` with the current number (14.4). If the site doesn't sit at the root of its domain, use relative URLs instead (`assets/…` on the home page, `../assets/…` one folder down).

### 13.1 A home-style page

```html
<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<meta name="theme-color" content="#05080c">
<title>name</title>
<meta name="description" content="One sentence about the site.">
<link rel="icon" href="/assets/favicon.svg?v=N" type="image/svg+xml">
<link rel="preload" href="/assets/fonts/cardo-400.woff" as="font" type="font/woff" crossorigin>
<link rel="stylesheet" href="/assets/site.css?v=N">
</head>
<body>
<div class="bg" aria-hidden="true">
  <video class="bg__video" autoplay muted loop playsinline preload="auto" disablepictureinpicture disableremoteplayback tabindex="-1">
    <source src="/assets/bg/hero-tall.mp4?v=N" type="video/mp4" media="(max-aspect-ratio: 4/5)">
    <source src="/assets/bg/hero-ultra.mp4?v=N" type="video/mp4" media="(min-aspect-ratio: 21/10)">
    <source src="/assets/bg/hero-wide.mp4?v=N" type="video/mp4">
  </video>
</div>

<div class="masthead">
<header class="nav wrap">
  <a class="logo" href="/" aria-label="name home"><img class="logo__mark" src="/assets/mark-1x.svg?v=N" srcset="/assets/mark-1x.svg?v=N 1.5x, /assets/mark.svg?v=N 2x" width="64" height="64" alt=""><span class="logo__text">name</span></a>
  <nav aria-label="Main">
    <ul class="nav__list">
      <li class="nav__item nav__item--optional"><a class="nav__link" href="#section">Section</a></li>
      <li class="nav__item"><a class="btn btn--small" href="https://…"><span class="btn__label">Link</span><span class="btn__icon" aria-hidden="true"><svg viewBox="0 0 20 20" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><path d="M6 14 14 6M7.5 6H14v6.5"/></svg></span></a></li>
    </ul>
  </nav>
</header>
</div>

<main>
  <section class="hero wrap">
    <div class="hero__inner">
      <p class="kicker"><span class="kicker__diamond" aria-hidden="true"></span>Name · fecit <span class="kicker__sep">//</span> MMXXVI</p>
      <h1 class="brand" data-text="name">name</h1>
      <div class="runeline" aria-hidden="true">
        <!-- python3 tools/hexfield/emblem.py runeline <runes…> -->
        <span class="runeline__rule"></span>
      </div>
      <p class="lede">One or two sentences, with <em>a gold phrase</em> and <strong>an ice phrase</strong>.</p>
      <p class="status"><span class="status__prompt">&gt;</span>work in progress<span class="status__cursor" aria-hidden="true"></span></p>
      <!-- the large button: 13.3 -->
    </div>
  </section>

  <section class="pillars wrap" id="section" aria-labelledby="section-title">
    <h2 class="section-title" id="section-title">Section</h2>
    <div class="grid-3">
      <!-- three cards: 13.4 -->
    </div>
  </section>
</main>

<footer class="hud wrap">
  <span>Sys // Yggdrasil node IX</span>
  <span>Roma &harr; Asgard</span>
  <span class="hud__status">Online</span>
  <span class="hud__copyright">&copy; MMXXVI name</span>
</footer>
</body>
</html>
```

### 13.2 A text page

```html
<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<meta name="theme-color" content="#05080c">
<title>Title · name</title>
<link rel="icon" href="/assets/favicon.svg?v=N" type="image/svg+xml">
<link rel="stylesheet" href="/assets/site.css?v=N">
</head>
<body>
<div class="bg bg--dim" aria-hidden="true"><div class="bg__veil"></div></div>
<header class="crumbs">
  <img class="crumbs__mark" src="/assets/mark-1x.svg?v=N" srcset="/assets/mark-1x.svg?v=N 1.5x, /assets/mark.svg?v=N 2x" width="48" height="48" alt="">
  <a class="crumbs__link" href="/">name</a><span class="crumbs__sep">/</span><span class="crumbs__here">page</span>
</header>
<main class="reading">
  <section class="panel">
    <p class="kicker kicker--small">name</p>
    <h1>Title</h1>
    <p class="panel__meta">Last updated: YYYY-MM-DD</p>
    <h2>Section</h2>
    <p>Text.</p>
    <p class="panel__foot"><a href="/">name</a></p>
  </section>
</main>
</body>
</html>
```

`backup/privacy.html` is a complete example.

### 13.3 The large button

```html
<a class="btn btn--large" href="…"><span class="btn__label">Do the thing</span><span class="btn__icon" aria-hidden="true"><svg viewBox="0 0 20 20" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><path d="M10 1.8 17.1 5.9v8.2L10 18.2 2.9 14.1V5.9Z" stroke-width="1.4"/><path d="M7 13 13 7M8.4 7H13v4.6"/></svg></span></a>
```

### 13.4 A card

```html
<article class="card">
  <div class="card__top">
    <span class="card__num">IV</span>
    <span class="sigil">Name · meaning<svg class="sigil__icon" viewBox="0 0 48 48" aria-hidden="true"><polygon class="sigil__hex" points="24,2 43.05,13 43.05,35 24,46 4.95,35 4.95,13"/><!-- python3 tools/hexfield/emblem.py rune <name> --></svg></span>
  </div>
  <h3 class="card__title">Title</h3>
  <p class="card__text">One or two sentences.</p>
</article>
```

## 14. Reusing it

### 14.1 On this site

For a new home-style page, start from 13.1 and copy the hero content from `index.html`. For a text page, copy 13.2 (or `backup/privacy.html`) and replace the article.

### 14.2 Somewhere else

1. Copy these and keep the folder layout, since the URLs inside `site.css` are relative to `assets/`: `assets/site.css`, `assets/fonts/` (with `OFL.txt`), `assets/bg/`, `tools/` (the emblem and rune script, the background renderer, the screenshot check) and `DESIGN.md`.
2. Start from the snippets in 13.
3. Make it yours with the table below. Leave everything else alone: the tokens, fonts, components, layout and motion are the design.
4. Go through the checklist in 14.5.
5. If it isn't a web page (an app, slides, something printed), take the JSON tokens from section 3 and follow sections 1, 2, 5 and 6.

| Piece | Where | Change it to |
|---|---|---|
| Page title and description | `<title>`, `<meta name="description">` | the new name and one sentence |
| Wordmark | `.logo__text`, `.brand` text **and** its `data-text`, `.hud__copyright`, the logo's `aria-label` | the new name, in lowercase (the CSS uppercases it) |
| Inscription | `.kicker` | `<Name> · fecit // <year in numerals>` |
| Name in runes | `.runeline__runes` | `python3 tools/hexfield/emblem.py runeline <runes…>` (5.1) |
| Emblem and favicon | `assets/mark.svg`, `assets/mark-1x.svg`, `assets/favicon.svg` | set `SHIELD_WORD` in `emblem.py`, then `python3 tools/hexfield/emblem.py assets` |
| Card runes | `.sigil__glyph` | `python3 tools/hexfield/emblem.py rune <name>` |
| Cards | `.card` | your sections, numbered I, II, III |
| HUD lines | `.hud` | fictional lines in the same voice (5.4) |
| Links | nav and hero buttons | your URLs |
| Background | `assets/bg/` | keep it (it is brand-neutral), or re-render a variant (9.5) |

### 14.3 Things that already went wrong once

| What happened | Why | What to do instead |
|---|---|---|
| On iPhone the page jumps at the top and the end when scrolling | `svh` and `dvh` change size whenever the toolbars move ([WebKit bug 261185](https://bugs.webkit.org/show_bug.cgi?id=261185)); every iPhone browser, Chrome included, runs on WebKit | size with `vh` and `vw`; never `svh` or `dvh` for layout |
| The sticky header glitches on iOS 26 | a `backdrop-filter` inside a sticky element ([WebKit bug 298709](https://bugs.webkit.org/show_bug.cgi?id=298709)) | no `backdrop-filter` in sticky elements; use a nearly opaque background |
| Overlays shift while scrolling on iOS 26 | `position: fixed` ([WebKit bug 297779](https://bugs.webkit.org/show_bug.cgi?id=297779)) | page-wide overlays are `position: absolute` |
| Text slides over the prism when scrolling | a fixed background | the background belongs to the first screen and scrolls away |
| The background is zoomed in on an ultrawide screen | one 16:9 video with `object-fit: cover` on a 2.8:1 window crops away a third | one render per screen shape (9.3) |
| The background looks blurry | the browser upscales a smaller video | render at the size it is shown |
| A glow ends in a straight "invisible wall" | light switched on or off by angle | glows are distances to their source (section 6) |
| Sparks look like squares | a soft dot drawn inside a fixed 7×7 box | the drawing window grows with the dot |
| A dotted line lingers after the scan | a slow-fading trail on the bevels | the trail is gone within a second |
| The header button sits 2 px low | an inline-flex button inside a list item keeps a line of text with room for descenders | list items that hold controls are flex boxes |
| The gold title is clipped | `background-clip: text` on a box narrower than the text | `width: fit-content` and `white-space: nowrap` |
| Runes show as boxes on some devices | the Runic block is missing from many fonts | runes are always drawn as strokes |
| A new deploy shows the old stylesheet or poster | browsers keep files for 10 minutes | `?v=N` on every asset (14.4) |
| The emblem looks muddy in the header | on a 1x screen the full emblem's lines are thinner than a pixel, and its doubled glow turns into haze | at least 48 px on desktop, and `srcset` with `mark-1x.svg` for screens up to 1.5x (8) |
| The emblem touched the bar's edges | it filled the bar from edge to edge (negative margins) | let the bar grow and keep its own padding around the emblem; the band's height lives in `--band`, so the hero follows it |
| A bigger logo pushed the GitHub button out of the bar on 390 px phones, and wrapped the breadcrumbs at 365 to 429 px | the header and breadcrumb bars have little spare width on phones | after any header change, sweep every width from 320 to 1920 px for overflow and wrapping, not only the usual sizes |

### 14.4 Cache

GitHub Pages lets browsers keep files for 10 minutes, so a returning visitor can get new HTML with an old stylesheet. That's why every asset URL carries one shared version number, now **`?v=12`**: `site.css`, `mark.svg`, `mark-1x.svg` and `favicon.svg` in every page, the videos in the HTML, and the posters and stills inside `site.css`.

When any of them changes in a way visitors would notice, raise the number everywhere: every page and the image URLs in `site.css`. A change that only touches comments doesn't need a new number.

### 14.5 Before you push

- [ ] Only colours from section 3, nothing new.
- [ ] One focal light, and the text sits on a darkened area.
- [ ] Light and motion follow section 6.
- [ ] New pages start from the snippets in 13, and runes come from `emblem.py` (`rune`, `runeline`).
- [ ] `.brand` has `data-text` and fits on one line at 390 px.
- [ ] No `<script>`, and no external URLs except plain links.
- [ ] Nothing personal or exploitable in any file, comment or commit message (rule 8).
- [ ] Checked at 3440×1440 (ultrawide), 1920×950, 1440×900, 1024×768, 390×844 and 844×390, and with reduced motion. `tools/vrt/capture.py` takes all of these.
- [ ] After a change to the header or the breadcrumbs, every width from 320 to 1920 px checked for overflow and wrapping (14.3).
- [ ] Every decorative SVG and the video are `aria-hidden`.
- [ ] New classes follow the naming in section 10, and every class in the HTML exists in the CSS.
- [ ] If an asset changed visibly, `?v=` is raised everywhere (14.4).
- [ ] A refactor that shouldn't change the look comes out `IDENTICAL` in `tools/vrt/` (instructions at the top of `capture.py`).
- [ ] If a token, component or rule changed, these notes are updated, with a line in the changelog.

## 15. Changelog

| Version | Date | Change |
|---|---|---|
| 3.1 | 2026-12-22 | The emblem's runes are bigger and bolder, the lowest laurel leaves stay inside the dashed hexagon, and the dashes meet every corner. A tuned copy, `mark-1x.svg`, keeps it sharp on ordinary screens up to 1.5x. `?v=12`. |
| 3.0 | 2026-12-21 | Rewritten in plainer language, with quick links at the top. |
| 2.3 | 2026-12-21 | Rule 8: the repo is public, so nothing personal or exploitable goes in. |
| 2.2 | 2026-12-21 | More room around the emblem: the header bar grows to 86 px (70 px on phones). The band's height is the `--band` token now, and phones held sideways get the compact header. `?v=11`. |
| 2.1 | 2026-12-21 | The emblem is shown bigger: 64 px in the header (52 px on phones) and 48 px in the breadcrumbs on desktop. The wordmark is a little smaller at 400 px and below so everything fits. `?v=10`. |
| 2.0 | 2026-12-21 | Reorganised for reuse: tokens as JSON, full page snippets, a "make it yours" table, the pitfalls in one place, ultrawide checks. `emblem.py` draws every rune and prints sigils and rune lines. |
| 1.6 | 2026-12-21 | No backup link on the home page, and the GitHub button sits on the bar's centre. `?v=9`. |
| 1.5 | 2026-12-21 | Sharper: the videos are rendered at the size they're shown and encoded at CRF 18, with a tight glow. The running light's start no longer looks cut off, and the sparks are round again. `?v=8`. |
| 1.4 | 2026-12-21 | Camera further back, and a third render for ultrawide windows. `?v=7`. |
| 1.3 | 2026-12-20 | The hero moves: an 18 s loop with posters and stills, a dim seam light, rounded tiles with crisp bevels. The iPhone scroll jumps are fixed. |
| 1.2 | 2026-12-20 | The CSS reorganised into cascade layers with BEM-lite names and layout classes, plus the `tools/vrt/` check. Looks exactly like 1.1. |
| 1.1 | 2026-12-20 | Scrolling: the background scrolls away with the hero, a sticky band sits behind the header, and phones held sideways keep the text clear of the prism. |
| 1 | 2026-12-20 | First version of Imperium Borealis. |
