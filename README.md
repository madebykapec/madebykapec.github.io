# madebykapec.github.io

My brand site, madebykapec. It's still a work in progress. Plain HTML and CSS on GitHub Pages: no scripts, and everything the pages load comes from this repo.

The look is called Imperium Borealis: Roman gold, Norse ice and a bit of neon over a field of hexagons. [DESIGN.md](DESIGN.md) explains it in detail, if you want to build another page with it or take it somewhere else.

## What's where

- `index.html`: the home page. The tagline and the card texts are placeholders for now.
- `assets/site.css`: all the styles.
- `assets/bg/`: the background. An 18-second loop in three crops (wide screens, ultrawide screens, phones), plus still frames for when the video can't play.
- `assets/mark.svg`, `assets/mark-1x.svg` and `assets/favicon.svg`: the emblem, a copy of it tuned for ordinary (non-retina) screens and laptops at 125% or 150%, and a simple version for the browser tab. `assets/mark-k.svg` is the older circuit K emblem. The tag `emblem-k` is the site as it looked back then, and commit `96bc60b` is the neon design that came before this one.
- `assets/fonts/`: Cardo, under the SIL Open Font License (`OFL.txt`).
- `backup/`: the home page and privacy policy of a small personal app. Please keep these two addresses as they are, they're linked from outside the site.
- `tools/hexfield/`: how the background and the emblem are made (`render.sh`, `hexfield2.c`, `emblem.py`).
- `tools/vrt/`: a quick before-and-after screenshot check for style changes.

To change something, edit it, commit and push to `main`. GitHub Pages picks it up in about a minute.
