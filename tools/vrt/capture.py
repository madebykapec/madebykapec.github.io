"""Visual regression capture: the same pages, viewports and hover states, with every animation frozen
at the same moment, from any local server. Use it before and after a CSS change, then run compare.py.

    python3 -m http.server 8766   # in a checkout of the old version
    python3 -m http.server 8765   # in your working copy
    python3 capture.py 8766 /tmp/vrt/before
    python3 capture.py 8765 /tmp/vrt/after
    python3 compare.py /tmp/vrt/before /tmp/vrt/after

Needs Python 3 with playwright and a Chromium-based browser (set CHROME to its path).
"""
import os
import sys
from playwright.sync_api import sync_playwright
port, out = sys.argv[1], sys.argv[2]
# the hero video is hidden, so its poster (the same first frame) shows and every run is identical
FREEZE = '*,*::before,*::after{animation-play-state:paused!important;animation-delay:-2s!important;transition:none!important;caret-color:transparent!important}video{visibility:hidden!important}'
CASES = [
    # name, path, w, h, dpr, full_page, reduced, action
    ('home-desk', '/', 1440, 900, 1, False, False, None),
    ('home-desk-full', '/', 1440, 900, 1, True, False, None),
    ('home-wide', '/', 1920, 950, 1, False, False, None),
    ('home-ultra', '/', 3440, 1440, 1, False, False, None),
    ('home-tab', '/', 1024, 768, 1, False, False, None),
    ('home-phone', '/', 390, 844, 2, False, False, None),
    ('home-phone-full', '/', 390, 844, 2, True, False, None),
    ('home-phone-scrolled', '/', 390, 844, 2, False, False, 'scroll:700'),
    ('home-side', '/', 844, 390, 2, False, False, None),
    ('home-small', '/', 360, 640, 2, False, False, None),
    ('home-phone-reduced', '/', 390, 844, 2, True, True, None),
    ('hover-btn', '/', 1440, 900, 1, False, False, 'hover:main a[href*="github"]'),
    ('hover-navlink', '/', 1440, 900, 1, False, False, 'hover:nav a[href="#disciplines"]'),
    ('hover-card', '/', 1440, 900, 1, True, False, 'hover:article >> nth=1'),
    ('hover-logo', '/', 1440, 900, 1, False, False, 'hover:a[aria-label="madebykapec home"]'),
    ('backup-desk', '/backup/', 1440, 900, 1, True, False, None),
    ('backup-phone', '/backup/', 390, 844, 2, True, False, None),
    ('privacy-desk', '/backup/privacy.html', 1440, 900, 1, True, False, None),
    ('privacy-phone', '/backup/privacy.html', 390, 844, 2, True, False, None),
    ('privacy-small', '/backup/privacy.html', 360, 640, 2, False, False, None),
]
with sync_playwright() as p:
    b = p.chromium.launch(executable_path=os.environ.get('CHROME', '/usr/bin/google-chrome'))
    for name, path, w, h, dpr, full, reduced, action in CASES:
        ctx = b.new_context(viewport={'width': w, 'height': h}, device_scale_factor=dpr,
                            is_mobile=w < 500, has_touch=w < 500,
                            reduced_motion='reduce' if reduced else 'no-preference')
        pg = ctx.new_page()
        pg.goto(f'http://127.0.0.1:{port}{path}')
        pg.add_style_tag(content=FREEZE)
        pg.evaluate('document.fonts.ready')
        pg.wait_for_timeout(500)
        if action and action.startswith('scroll:'):
            pg.evaluate(f'window.scrollTo(0,{action[7:]})'); pg.wait_for_timeout(200)
        if action and action.startswith('hover:'):
            pg.locator(action[6:]).first.hover(); pg.wait_for_timeout(200)
        pg.screenshot(path=f'{out}/{name}.png', full_page=full)
        ctx.close()
    b.close()
print('captured', len(CASES))
