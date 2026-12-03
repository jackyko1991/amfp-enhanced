import sys
from PIL import Image, ImageDraw, ImageFont, ImageFilter
src, out = sys.argv[1], sys.argv[2]
W, H = 2600, 744
im = Image.open(src).convert("RGB").resize((W, H), Image.LANCZOS)
# darken the far left a little more so the type sits on near-black
grad = Image.linear_gradient("L").rotate(90, expand=True).resize((W, H))  # left 255 -> right 0
shade = grad.point(lambda v: int(v * 0.55))
im = Image.composite(Image.new("RGB", (W, H), (6, 4, 3)), im, shade)
d = ImageDraw.Draw(im)
didot = "/System/Library/Fonts/Supplemental/Didot.ttc"
title = ImageFont.truetype(didot, 168, index=0)
sub = ImageFont.truetype(didot, 50, index=0)
brass, cream = (214, 177, 110), (226, 214, 190)
x, y = 150, 250
t = "AMFP ENHANCED"
# soft glow behind the wordmark
glow = Image.new("L", (W, H), 0); ImageDraw.Draw(glow).text((x, y), t, font=title, fill=150)
glow = glow.filter(ImageFilter.GaussianBlur(18))
im = Image.composite(Image.new("RGB", (W, H), (90, 60, 25)), im, glow)
d = ImageDraw.Draw(im)
d.text((x, y), t, font=title, fill=brass)
tw = d.textlength(t, font=title)
d.line((x + 4, y + 205, x + tw, y + 205), fill=(150, 118, 70), width=3)
d.text((x + 4, y + 228), "An unofficial modernised build  ·  Windows & Apple Silicon Mac", font=sub, fill=cream)
im.save(out.replace(".jpg", "_2x.png"))
im.resize((1300, 372), Image.LANCZOS).save(out, quality=92)
