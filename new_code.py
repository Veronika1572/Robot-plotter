import cv2, os
import numpy as np

BASE = os.path.dirname(os.path.abspath(__file__))
IN  = os.path.join(BASE, "input.png")
OUT = os.path.join(BASE, "output.gcode")

W = H = 600.0
MARGIN = 50.0
FEED, TRAVEL = 800, 5000
AIR_ON, AIR_SOFT, AIR_OFF = "M42 P18 S255", "M42 P18 S67", "M42 P18 S0"
THRESHOLD, EPSILON, MIN_AREA = 128, 1.0, 30

# --- load & scale ---
img = cv2.imdecode(np.fromfile(IN, np.uint8), cv2.IMREAD_GRAYSCALE)
h, w = img.shape
s = min((W - 2*MARGIN)/w, (H - 2*MARGIN)/h)
img = cv2.resize(img, (int(w*s), int(h*s)), interpolation=cv2.INTER_AREA)

# --- threshold & contours ---
_, bw = cv2.threshold(img, THRESHOLD, 255, cv2.THRESH_BINARY_INV)
contours, _ = cv2.findContours(bw, cv2.RETR_LIST, cv2.CHAIN_APPROX_NONE)
paths = [cv2.approxPolyDP(c, EPSILON, True).reshape(-1, 2).astype(float)
         for c in contours if cv2.contourArea(c) >= MIN_AREA]
paths = [p for p in paths if len(p) >= 2]

# --- nearest neighbor ---
order = [paths.pop(0)] if paths else []
while paths:
    i = min(range(len(paths)),
            key=lambda i: np.linalg.norm(paths[i][0] - order[-1][-1]))
    order.append(paths.pop(i))

# --- gcode ---
def mm(p): return p[0]*s, H - p[1]*s

g = ["G21", "G90", AIR_OFF, "G4 P0.2"]
for pts in order:
    x, y = mm(pts[0])
    g += [f"G0 X{x:.2f} Y{y:.2f} F{TRAVEL}",
          AIR_SOFT, "G4 P0.1", AIR_ON, "G4 P0.15", f"G1 F{FEED}"]
    for p in pts[1:]:
        x, y = mm(p)
        g.append(f"G1 X{x:.2f} Y{y:.2f}")
    g += [AIR_OFF, "G4 P0.08"]
g += [AIR_OFF, "G0 X0 Y0"]

open(OUT, "w").write("\n".join(g))
print(f"{len(order)} контуров → {OUT}")