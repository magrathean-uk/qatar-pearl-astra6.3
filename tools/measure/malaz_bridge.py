"""Fit the Marsa Malaz approach to the measured gatehouse, pool and causeway.

Pass the folder containing path1.json and p1.npz for the 171 cameras at
695 to 752 seconds in video 01. Use --shots for a native still manifest.
The scene has a level road. Y sticks to the passenger eye at 1.24 metres.
Positions are before the fit to kerbs. X east, Z south. Positive t is
towards the pool from the east end of the main road and d to driver's right.
"""

import argparse
import math

import numpy as np
from malaz import Solve, unit

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("solution")
parser.add_argument("--shots", action="store_true")
args = parser.parse_args()
q = Solve(args.solution)
s = q.s
C = {i: v[0] for i, v in s.items()}
O = C[2120]
T = unit(C[2162] - O)
U = -unit(np.mean([s[i][1][1] for i in range(2120, 2160)], 0))
R = unit(np.cross(T, U))
N = unit(np.cross(R, T))
Q = np.array([T, R, N])


def local(p):
    return Q @ (p - O)


# Picks are in the 1280 x 720 video. A is the outbound side, B the arrival side.
obs = {
    "pillarL": [[2158, 486, 497], [2170, 274, 485], [2165, 390, 492]],
    "pillarR": [[2158, 774, 481], [2170, 834, 462], [2177, 991, 429], [2165, 796, 478]],
    "boothTopL": [
        [2158, 775, 446],
        [2170, 814, 397],
        [2177, 937, 327],
        [2165, 786, 425],
    ],
    "boothTopR": [
        [2158, 869, 442],
        [2170, 1007, 388],
        [2177, 1238, 316],
        [2165, 931, 420],
    ],
    "boothRoof": [
        [2158, 823, 415],
        [2170, 907, 344],
        [2177, 1057, 249],
        [2165, 856, 388],
    ],
    "boothBase": [
        [2158, 778, 526],
        [2170, 822, 535],
        [2177, 945, 555],
        [2165, 794, 532],
    ],
    "gateBaseRight": [
        [2158, 731, 532],
        [2170, 750, 550],
        [2177, 839, 582],
        [2165, 735, 537],
    ],
    "gateBaseLeft": [
        [2158, 520, 536],
        [2170, 320, 567],
        [2177, 74, 619],
        [2165, 427, 554],
    ],
    "postFirst": [
        [2158, 632, 536],
        [2170, 548, 571],
        [2177, 437, 651],
        [2165, 594, 552],
    ],
    "topA": [[2146, 525, 392], [2158, 455, 337], [2165, 337, 259], [2170, 176, 149]],
    "topB": [[2146, 731, 388], [2158, 781, 326], [2165, 811, 243], [2170, 865, 122]],
    "baseA": [[2146, 531, 521], [2158, 463, 539], [2165, 344, 555], [2170, 185, 575]],
    "baseB": [
        [2146, 738, 513],
        [2158, 792, 525],
        [2165, 825, 535],
        [2170, 888, 543],
        [2177, 1168, 601],
    ],
    "cascade": [[2158, 674, 466], [2170, 637, 440], [2177, 639, 420], [2165, 650, 454]],
    "sTopL": [[2158, 259, 175], [2170, 110, 83], [2165, 176, 127], [2146, 331, 231]],
    "base2A": [[2146, 490, 524], [2158, 339, 547]],
    "top2A": [[2146, 486, 364], [2158, 333, 234]],
    "top2B": [[2146, 758, 346], [2158, 860, 211]],
    "lightBoard": [[2146, 767, 461], [2158, 896, 420], [2165, 1240, 289]],
    "domeLeft": [[2146, 614, 138], [2158, 606, 56]],
    "top3A": [[2146, 405, 293], [2134, 491, 373]],
    "top3B": [[2146, 802, 278], [2134, 724, 364]],
    "base3A": [[2146, 413, 541], [2134, 496, 521]],
    "top4A": [[2134, 425, 324], [2146, 140, 87]],
    "top4B": [[2134, 760, 313], [2146, 947, 53]],
    "base4A": [[2134, 432, 532], [2146, 148, 591]],
    "board2": [[2134, 746, 460], [2146, 880, 421]],
    "top5A": [
        [2113, 680, 386],
        [2117, 527, 380],
        [2122, 458, 350],
        [2128, 377, 294],
        [2134, 244, 185],
    ],
    "top5B": [
        [2113, 910, 370],
        [2117, 781, 370],
        [2122, 760, 338],
        [2128, 779, 279],
        [2134, 862, 161],
    ],
    "base5A": [
        [2113, 686, 525],
        [2117, 533, 535],
        [2122, 464, 537],
        [2128, 384, 543],
        [2134, 251, 569],
    ],
    "top6A": [[2113, 637, 349], [2117, 474, 336], [2122, 373, 281], [2128, 192, 143]],
    "top6B": [[2113, 936, 335], [2117, 815, 320], [2122, 812, 265], [2128, 886, 119]],
    "base6A": [[2113, 642, 533], [2117, 478, 543], [2122, 379, 554], [2128, 196, 582]],
    "top7A": [
        [2113, 531, 265],
        [2117, 320, 210],
        [2122, 57, 18],
        [2102, 912, 338],
        [2109, 909, 293],
        [2111, 712, 281],
    ],
    "top7B": [[2113, 1007, 240], [2117, 914, 183], [2111, 1158, 256]],
    "base7A": [[2113, 539, 554], [2117, 329, 577], [2122, 64, 614]],
    "base7B": [[2113, 1021, 539], [2117, 933, 551], [2122, 1043, 572]],
    "horseEars": [
        [2113, 511, 430],
        [2117, 362, 436],
        [2122, 306, 428],
        [2128, 267, 420],
        [2102, 945, 429],
        [2109, 876, 424],
        [2111, 682, 426],
    ],
    "horseNose": [
        [2113, 523, 445],
        [2117, 373, 451],
        [2122, 317, 443],
        [2128, 279, 437],
        [2102, 955, 442],
        [2109, 886, 437],
        [2111, 693, 441],
    ],
    "board3": [
        [2113, 913, 475],
        [2117, 785, 478],
        [2122, 764, 467],
        [2128, 789, 449],
        [2134, 883, 418],
    ],
    "top8A": [
        [2098, 261, 285],
        [2100, 493, 266],
        [2102, 690, 241],
        [2109, 649, 114],
        [2111, 412, 53],
    ],
    "top8B": [[2098, 702, 268], [2100, 964, 239], [2102, 1223, 201]],
    "top9A": [[2100, 39, 84], [2102, 197, 26]],
    "blueBack": [
        [2098, 331, 431],
        [2100, 567, 421],
        [2102, 768, 408],
        [2109, 755, 369],
        [2111, 539, 352],
        [2113, 309, 331],
    ],
    "lodgePillar": [[2098, 552, 404], [2100, 837, 371], [2102, 1179, 320]],
}
# Ground calibration using the seven pairs of axial lamps for roll and lateral offset.
centres = []
for j in ["", 2, 3, 4, 5, 6, 7]:
    a, b = [local(q.tri(obs["top" + str(j) + k])[0]) for k in "AB"]
    centres.append((a + b) * 0.5)
ratio = (
    np.median(
        [
            local(q.tri(obs["top" + str(j) + "B"])[0])[2]
            - local(q.tri(obs["top" + str(j) + "A"])[0])[2]
            for j in ["", 2, 3, 4, 5, 6, 7]
        ]
    )
    / 0.522
)
T2 = unit(T + np.polyfit(np.array(centres)[:, 0], np.array(centres)[:, 1], 1)[0] * R)
R2 = unit(R + ratio * N)
N2 = unit(np.cross(R2, T2))
R2 = unit(np.cross(T2, N2))
Q2 = np.array([T2, R2, N2])


def ll(p):
    return Q2 @ (p - O)


M = lambda k: ll(q.tri(obs[k])[0])
M0 = np.array([-301.1, -629.34])
M1 = np.array([-158.87, -660.92])
Mt = unit(M1 - M0)
Mr = np.array([-Mt[1], Mt[0]])


def pos(xz):
    return np.array([Mt, Mr]) @ (np.array(xz) - M1)


rcenter = np.median([ll(O + Q.T @ c)[1] for c in centres])
cta = np.array([-134.2, -665.2])

scale = 24.7


def coordinates(p):
    f, r, _h = ll(p)
    t = (f - M("cascade")[0]) * scale + pos(cta)[0]
    d = (r - rcenter) * scale
    return t, d, M1 + Mt * t + Mr * d


def pose(i):
    _t, _d, (x, z) = coordinates(C[i])
    delta = Q2 @ s[i][1][2]
    v = Mt * delta[0] + Mr * delta[1]
    y = 1.24
    a = math.degrees(math.atan2(v[0], -v[1]))
    el = math.degrees(math.asin(delta[2]))
    vfov = math.degrees(2 * math.atan(360 / s[i][2][0]))
    return f"m{i}.png --eye {x:.2f} {y:.2f} {z:.2f} {a:.3f} {el:.3f} --vfov {vfov:.3f}"


if args.shots:
    for i in [
        2098,
        2102,
        2109,
        2111,
        2113,
        2117,
        2122,
        2128,
        2134,
        2140,
        2146,
        2152,
        2158,
        2165,
        2170,
        2177,
        2182,
        2194,
        2204,
    ]:
        print(pose(i))
else:
    print("Feature       n    maxpx       t       d        x        z")
    for name, mt in obs.items():
        X, e = q.tri(mt)
        t, d, (x, z) = coordinates(X)
        print(f"{name:14} {len(mt):1} {e:8.2f} {t:7.2f} {d:7.2f} {x:8.2f} {z:8.2f}")
    for j in ["", 2, 3, 4, 5, 6, 7]:
        print(
            "Left lantern",
            j or 1,
            "height %.2f m"
            % (scale * (M("top" + str(j) + "A")[2] - M("base" + str(j) + "A")[2])),
        )
    roof = np.array([-150.0, -653.76])
    print(
        "Scale estimate from lodge and water court, m/unit",
        round(
            np.linalg.norm(roof - cta)
            / np.linalg.norm((M("boothRoof") - M("cascade"))[:2]),
            2,
        ),
    )
    for name in ["horseNose", "horseEars", "postFirst"]:
        print(
            name,
            "approximate height above the island, m",
            round((M(name)[2] - M("boothBase")[2]) * scale, 2),
        )
