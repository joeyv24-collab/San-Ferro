"""tools/art/*.png -> assets/pix.bin, the cutscene drawings. Open any of the PNGs in a pixel art program, change it, run this, build.
One picture pixel is 4 screen pixels. At most 256 x 128 and 255 colours each; fully see-through or fully solid, nothing in between."""
import sys, glob, os, struct
import numpy as np
from PIL import Image
here = os.path.dirname(os.path.abspath(__file__)); out = [];
for f in sorted(glob.glob(here + '/art/*.png')):
    n = os.path.basename(f)[:-4]; a = np.array(Image.open(f).convert('RGBA')); h, w = a.shape[:2]
    assert w <= 256 and h <= 128 and len(n) < 12, (n, w, h)
    s = a[..., 3] > 127; c, i = np.unique(a[s][:, :3], axis=0, return_inverse=True); 
    if len(c) > 255:
        q = Image.fromarray(a[..., :3]).quantize(255, method=Image.MEDIANCUT, dither=0); p = np.array(q.getpalette()[:255 * 3], np.uint8).reshape(-1, 3); m = np.array(q); c, i = p, m[s]; print(n, 'squeezed to 255 colours')
    ix = np.zeros((h, w), np.uint8); ix[s] = i.ravel() + 1
    out.append(n.encode().ljust(12, b'\0') + struct.pack('<HHH', w, h, len(c)) + c.astype(np.uint8).tobytes() + ix.tobytes())
open(here + '/../assets/pix.bin', 'wb').write(b'SFPX' + struct.pack('<I', len(out)) + b''.join(out)); print(len(out), 'drawings,', sum(map(len, out)) // 1024, 'KB')
