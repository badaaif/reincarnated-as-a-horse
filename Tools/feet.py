import bpy as b, numpy as np, json

s = b.context.scene
body = next(o for o in s.objects if o.name.startswith("Naqeeb"))
p = np.array([v.co[:] for v in body.data.vertices])
x, z, y = p.T
x = x * 225 + 390
y = 522 - y * 225
feet = []
for sign in [-1, 1]:
    for fore in [True, False]:
        mask = (z * sign > 0) & ((x < 380) == fore) & (y > 500)
        print(x[mask].min(), x[mask].max(), y[mask].max())
        feet.append(np.stack([x[mask], y[mask]], 1).tolist())
json.dump(feet, open("feet.json", "w"))
