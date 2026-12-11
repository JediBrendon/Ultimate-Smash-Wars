import sys, os
from PIL import Image, ImageDraw, ImageFont
import gdata, art, looks
data = gdata.load()
order = data["order"]
Z = 2
def contact(frame="idle0", ids=order, cols=10, skin=0, path="/tmp/contact.png"):
    cw, ch = 64*Z, 64*Z + 14
    rows = (len(ids)+cols-1)//cols
    img = Image.new("RGBA", (cols*cw, rows*ch), (52, 58, 84, 255))
    d = ImageDraw.Draw(img)
    f = ImageFont.load_default(size=11)
    for i, cid in enumerate(ids):
        spec = looks.build_spec(cid, data, skin)
        poses = art.poses_for(spec["weapon"])
        fr = art.render_frame(spec, frame, poses).resize((64*Z, 64*Z), Image.NEAREST)
        x, y = (i % cols)*cw, (i//cols)*ch
        img.alpha_composite(fr, (x, y))
        d.text((x+4, y+64*Z), data["presets"][cid]["name"][:14], fill=(255,255,255), font=f)
    img.convert("RGB").save(path)
if __name__ == "__main__":
    contact(path="/tmp/contact_idle.png")
    print("ok")
