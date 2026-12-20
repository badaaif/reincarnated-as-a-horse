import sys
import numpy as np, json
from math import pi, sin, cos
from scipy.optimize import least_squares

r = pi / 180
feet = json.load(open("feet.json"))
legs = []
for side, suf, front, back in [
    (
        -39,
        ".L",
        [
            (299, 185),
            (250, 254),
            (274, 308),
            (280, 391),
            (288, 473),
            (273, 501),
            (253, 518),
        ],
        [(544, 202), (521, 272), (620, 365), (634, 473), (621, 502), (604, 518)],
    ),
    (
        39,
        ".R",
        [
            (299, 185),
            (233, 254),
            (237, 308),
            (227, 391),
            (213, 470),
            (195, 499),
            (173, 518),
        ],
        [(544, 202), (509, 272), (531, 372), (500, 473), (478, 502), (457, 518)],
    ),
]:
    for fore, points, names in [
        (
            True,
            front,
            ["Scapula", "UpperArm", "Forearm", "Cannon.F", "Pastern.F", "Hoof.F"],
        ),
        (False, back, ["Thigh", "Gaskin", "Cannon.H", "Pastern.H", "Hoof.H"]),
    ]:
        legs.append((fore, np.array(points), [name + suf for name in names]))


def R(a):
    return np.array([[cos(a * r), -sin(a * r)], [sin(a * r), cos(a * r)]])


gaits = []
diorama = "--diorama" in sys.argv
for mode, (name, N, stride, duty, offsets, reps) in enumerate(
    [
        ("Walk", 30, 1.53, 0.625, [0.25, 0, 0.75, 0.5], 3),
        ("Trot", 20, 2.32, 0.425, [0, 0.5, 0.5, 0], 4),
        ("Gallop", 15, 3.86, 0.268, [0.53, 0.15, 0.39, 0], 6),
    ]
    + ([("Canter", 18, 2.92, 0.32, [0.48, 0.24, 0.24, 0], 5)] if diorama else [])
):
    if name == "Canter":
        mode = 2
    frames = []
    errs = []
    for k in range(N):
        u = k / N
        w = u * 2 * pi
        bob = [4 * cos(2 * w - 0.9), 10 * cos(2 * w - 2.65), 15 * cos(w - 2.55)][mode]
        pitch = [1.35 * sin(2 * w), 0.8 * sin(2 * w), 5.4 * cos(w - 0.65)][mode]
        delta = np.array([0, bob + [3, 6, 9][mode]])

        def warp(p):
            return R(pitch) @ (np.array(p) - [390, 210]) + [390, 210] + delta

        data = {
            "Pelvis": [pitch, *(warp([550, 210]) - [550, 210])],
            "Neck": [
                [
                    -3 + 4 * sin(2 * w - 0.6),
                    -4 + 2 * sin(2 * w),
                    -13 + 6 * sin(w - 0.9),
                ][mode]
            ],
            "Poll": [[2 + 2 * sin(2 * w), 1 + sin(2 * w), -4 + 3 * cos(w)][mode]],
            "Head": [[1 - 3 * sin(2 * w), 1 - 2 * sin(2 * w), 10 - 4 * sin(w)][mode]],
        }
        for j in range(5):
            data["Tail" + str(j + 1)] = [
                [-4, -12, -24][mode] * (1 if j == 0 else 0.23)
                + [3, 4, 6][mode] * sin(w * (1 if mode != 1 else 2) - j * 0.74),
                2.8 * cos(w - j * 0.51),
            ]
        for j, (fore, P, names) in enumerate(legs):
            t = (u - offsets[j]) % 1
            d = stride * 225
            f = max(0, (t - duty) / (1 - duty))
            lift = sin(pi * f) ** 2
            reach = sin(pi * f)
            dx = d * (t - duty * 0.5 - (3 * f * f - 2 * f**3))
            foot = np.array(feet[j])
            cx = (foot[:, 0].max() + foot[:, 0].min()) * 0.5
            roll = -[32, 47, 57][mode] * lift * (1 + 0.52 * cos(pi * f))
            low = (foot - [cx, 522]) @ R(roll).T
            target = np.array(
                [
                    (241 if fore else 546) + dx,
                    522
                    - low[:, 1].max()
                    - lift * ([34, 58, 76] if fore else [26, 42, 58])[mode],
                ]
            ) + R(roll) @ (P[-2] - [cx, 522])
            dif = np.diff(P, axis=0)[:-1]
            length = np.linalg.norm(dif, axis=1)
            rest = np.arctan2(-dif[:, 0], dif[:, 1]) / r
            swing = -dx * 0.19
            if fore:
                pref = [
                    33 + swing * 0.38,
                    -22 + 0.72 * swing + 5 * lift,
                    1 + swing + lift * 29,
                    -3 + swing - lift * 39,
                    30 + swing * 0.53 + roll * 0.8,
                ]
                tol = [8, 14, 12, 12, 9]
            else:
                pref = [
                    25 + 0.61 * swing + lift * 16,
                    -33 + 0.75 * swing - 17 * lift,
                    1 + 1.17 * swing + lift * 8,
                    31 + swing * 0.48 + roll * 0.72,
                ]
                tol = [13, 14, 15, 11]
            anchor = warp(P[0])

            def end(a):
                return anchor + np.array(
                    [-np.sin(a * r) @ length, np.cos(a * r) @ length]
                )

            def cost(a):
                h = 2 if fore else 1
                return np.r_[
                    (a - pref) / tol,
                    (end(a) - target) / 2.6,
                    max(0, (a[h + 1] - a[h] - 6) if fore else (a[1] - a[2] + 6)) / 3,
                ]

            a = least_squares(cost, pref, max_nfev=35).x
            adjust = target - end(a)
            errs.append(np.linalg.norm(adjust))
            angles = np.diff(np.r_[pitch, a - rest, roll])
            for idx, n in enumerate(names):
                data[n] = [angles[idx], *adjust] if idx == 0 else [angles[idx]]
        frames.append(data)
    print(name, "max shoulder adjustment", max(errs), "median", np.median(errs))
    gaits.append([name, N, stride, reps, frames])

if diorama:
    # Extend the suspension between hind push-off and leading fore contact.
    gallop = gaits.pop(2)
    gaits.append(gallop)
    cycle = gallop[-1]
    jump = cycle[:4]
    for i in range(1, 25):
        t = i / 25
        arc = 4 * t * (1 - t)
        pose = {
            n: ((1 - t) * np.array(a) + t * np.array(cycle[8][n])).tolist()
            for n, a in cycle[3].items()
        }
        pitch = 16 * sin(2 * pi * t)
        pose["Pelvis"][0] += pitch
        pose["Pelvis"][2] -= 180 * arc - 160 * sin(pitch * r)
        pose["Neck"][0] -= 13 * arc
        pose["Head"][0] += 12 * arc
        for fore, P, names in legs:
            # Fold the knees early, then bring the hocks through for landing.
            fold = sin(pi * t) ** 2
            angles = (
                [46, -8, 68, -61, -22]
                if fore
                else [12 + 36 * t, -70 + 23 * t, -28 + 55 * t, -24]
            )
            dif = np.diff(P, axis=0)[:-1]
            rest = np.arctan2(-dif[:, 0], dif[:, 1]) / r
            target = np.diff(np.r_[pose["Pelvis"][0], angles - rest, -65])
            for n, a in zip(names, target):
                pose[n][0] += fold * (a - pose[n][0])
        jump.append(pose)
    jump.extend(cycle[8:])
    gaits.append(["Jump", len(jump), gallop[2] * len(jump) / 15, 1, jump])
json.dump(gaits, open("diorama.json" if diorama else "poses.json", "w"))
