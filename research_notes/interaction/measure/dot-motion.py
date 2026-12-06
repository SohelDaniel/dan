# how much of the time the pointer's dot is on the stage, and how much of that it is moving: read from a recording.
# The dot's pale core is the only thing of its colour on the stage (above the caption band); 10 samples a second.
import subprocess, sys, numpy as np
W, H, FPS = 1280, 830, 10
for f in sys.argv[1:]:
    p = subprocess.Popen(['ffmpeg', '-v', 'error', '-i', f, '-vf', f'fps={FPS},scale={W}:{H}', '-f', 'rawvideo', '-pix_fmt', 'rgb24', '-'], stdout=subprocess.PIPE)
    pos = []
    while True:
        b = p.stdout.read(W * H * 3)
        if len(b) < W * H * 3: break
        a = np.frombuffer(b, np.uint8).reshape(H, W, 3)[:716]
        m = (a[..., 0] > 244) & (a[..., 1] > 226) & (a[..., 1] < 250) & (a[..., 2] > 165) & (a[..., 2] < 222)
        ys, xs = np.nonzero(m)
        pos.append((xs.mean(), ys.mean()) if len(xs) >= 12 else None)
    on = [i for i, q in enumerate(pos) if q]
    moving = sum(1 for i in on if i and pos[i - 1] and np.hypot(pos[i][0] - pos[i - 1][0], pos[i][1] - pos[i - 1][1]) > 1.5)
    pairs = sum(1 for i in on if i and pos[i - 1])
    hops = sum(1 for i in on if i and pos[i - 1] and np.hypot(pos[i][0] - pos[i - 1][0], pos[i][1] - pos[i - 1][1]) > 60) + sum(1 for i in on if not i or not pos[i - 1])
    print(f"{f.split('motion-')[-1]:12s} frames {len(pos)}  dot on stage {100*len(on)/len(pos):.0f}% of the time  moving {100*moving/max(1,pairs):.0f}% of that  ({moving/FPS:.0f} s moving of {len(on)/FPS:.0f} s)  arrivals/hops ~{hops}")
