import bpy as b, os, math, numpy as np

s = b.context.scene


def get(n):
    return next(o for o in s.objects if o.name.startswith(n))


tail = get("Tail")
mane = get("Mane")
me = mane.data


# taper core into individual moving hairs
def xyz(m):
    p = np.empty(len(m.vertices) * 3, "f")
    m.vertices.foreach_get("co", p)
    return p.reshape(-1, 3)


def taper(m, core):
    p = xyz(m)
    x = p[:, 0] * 225 + 390
    y = 522 - p[:, 2] * 225
    center = np.interp(
        y,
        [166, 198, 230, 270, 305, 331, 355, 385, 409, 437, 460, 474],
        [592, 643, 648, 657, 663, 669, 668, 676, 677, 680, 682, 681],
    )
    t = np.clip((y - 235) / 224, 0, 1) * (x > 470)
    r = 1 - 0.62 * t**2 if core else 1 + 0.22 * t
    p[:, 0] = (center + (x - center) * r - 390) / 225
    p[:, 1] *= r
    if core:
        p[:, 2] += t**3 * 0.31
    else:
        p[:, 0] += 0.017 * t * np.sin(y / 11)
        p[:, 2] -= t**3 * (0.045 + 0.065 * np.sin((x - center) * 0.13 + p[:, 1] * 18))
    m.vertices.foreach_set("co", p.ravel())
    m.update()


taper(tail.data, True)
taper(me, False)
body = get("Naqeeb")
m = body.data
p = xyz(m)
x = p[:, 0] * 225 + 390
y = 522 - p[:, 2] * 225
f = m.attributes["Flank"]
v = np.empty(len(x), "f")
f.data.foreach_get("value", v)
v *= 1 - 0.95 * np.exp(-(((x - 593) / 37) ** 2) - ((y - 166) / 14) ** 2)
f.data.foreach_set("value", v)
arm = get("NAQEEB")
arm.show_in_front = True
s.frame_set(1)
b.ops.wm.save_as_mainfile(filepath=os.getcwd() + "/Naqeeb-Rigged.blend", compress=True)
