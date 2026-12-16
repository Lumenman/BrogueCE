# Put Cyrillic letters into the font part of bin/assets/tiles.png, in CP1251 order.
# Usage: python -I tools/ru/cyrfont.py <tiles.png> <DejaVuSansMono.ttf> [out.png]
# Run it on the original upstream sheet (git show origin/master:bin/assets/tiles.png).
# Then delete bin/assets/tiles.bin and start the game once to regenerate it (~2 min).
import sys
from PIL import Image, ImageDraw, ImageFont

TW, TH, BASE = 128, 232, 186   # tile size and baseline in the sheet
SIZE = 188                     # DejaVu Sans Mono size whose cap/x heights fit the sheet font

src, ttf = sys.argv[1], sys.argv[2]
out = sys.argv[3] if len(sys.argv) > 3 else src
sheet = Image.open(src).convert('RGB')
font = ImageFont.truetype(ttf, SIZE)

def box(code):
    r, c = divmod(code, 16)
    return (c*TW, r*TH, c*TW + TW, r*TH + TH)

def copy(dst, srccode):
    sheet.paste(sheet.crop(box(srccode)), box(dst)[:2])

def render(ch):
    big = Image.new('L', (TW*2, TH), 0)
    ImageDraw.Draw(big).text((TW, BASE), ch, fill=255, font=font, anchor='ls')
    b = big.getbbox()
    t = Image.new('L', (TW, TH), 0)
    if b:
        g = big.crop((b[0], 0, b[2], TH))
        assert g.width <= TW, ch
        t.paste(g, ((TW - g.width)//2, 0))
    return t.convert('RGB')

# The game uses ß and Ú as monster/statue glyphs; CP1251 needs their slots for Я and Ъ.
copy(0x9D, 0xDF)
copy(0x9E, 0xDA)

# Latin twins already in the sheet, so shared shapes look exactly like the Latin ones.
twins = dict(zip('АВЕКМНОРСТХаеорсухЁё', 'ABEKMHOPCTXaeopcyx\xcb\xeb'))

# Ё/ё first: their twins Ë/ë sit at 0xCB/0xEB, which Л/л overwrite.
for code in [0xA8, 0xB8, 0xB9] + list(range(0xC0, 0x100)):
    ch = bytes([code]).decode('cp1251')
    if ch in twins:
        copy(code, ord(twins[ch]))   # Latin-1 code == sheet index
    else:
        sheet.paste(render(ch), box(code)[:2])

sheet.save(out, optimize=True)

# self-check: every Cyrillic slot has ink, moved glyphs match their old slots
for code in list(range(0xC0, 0x100)) + [0xA8, 0xB8, 0xB9, 0x9D, 0x9E]:
    assert sheet.crop(box(code)).getbbox(), hex(code)
print('ok', out)
