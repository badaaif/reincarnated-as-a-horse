import bpy as b, numpy as np

s = b.context.scene
body = next(i for i in s.objects if i.name.startswith("Naqeeb"))
body.modifiers[-1].show_viewport = False
v = np.array([v.co[:] for v in body.data.vertices])
x, y, z = v.T
masks = [
    (y * sign > 0) & ((x < 0) == fore) & (z < 0.025)
    for sign in [-1, 1]
    for fore in [True, False]
]
for start, n in [(1, 30), (91, 20), (171, 15)]:
    rows = []
    for i in range(start, start + n):
        s.frame_set(i)
        o = body.evaluated_get(b.context.evaluated_depsgraph_get())
        v = np.empty(len(o.data.vertices) * 3, "f")
        o.data.vertices.foreach_get("co", v)
        p = v.reshape(-1, 3)
        rows.append(
            [
                [p[m, 0].mean() + o.matrix_world.translation.x, p[m, 2].min()]
                for m in masks
            ]
        )
    arr = np.array(rows)
    print(start, "min", arr[:, :, 1].min(), "max", arr[:, :, 1].max())
    print(np.round(arr[:, :, 1] * 100).astype(int).T)
    print(
        "slip",
        np.max(
            abs(np.diff(arr[:, :, 0], axis=0))[
                (arr[:-1, :, 1] < 0.003) & (arr[1:, :, 1] < 0.003)
            ]
        ),
    )
