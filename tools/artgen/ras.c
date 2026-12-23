#include <math.h>
#include <stdint.h>
#include <string.h>
// verts: x,y (screen px), z (depth, smaller = nearer), nx,ny,nz, u,v  = 8 floats; 3 per tri; tid per tri = texture id, sid per tri = sub id
void ras(const float *v, const int *tid, const int *sid, int nt, uint8_t **tex, const int *tw, const int *th, int W, int H, uint8_t *rgb, float *zb, float *nb, int *ib, float *uvb) {
  for (int t = 0; t < nt; t++) {
    const float *a = v + t * 24, *b = a + 8, *c = a + 16; float ar = (b[0]-a[0])*(c[1]-a[1]) - (c[0]-a[0])*(b[1]-a[1]); if (fabsf(ar) < 1e-9f) continue;
    int x0 = floorf(fminf(a[0], fminf(b[0], c[0]))), x1 = ceilf(fmaxf(a[0], fmaxf(b[0], c[0]))), y0 = floorf(fminf(a[1], fminf(b[1], c[1]))), y1 = ceilf(fmaxf(a[1], fmaxf(b[1], c[1])));
    if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0; if (x1 > W - 1) x1 = W - 1; if (y1 > H - 1) y1 = H - 1; int T = tid[t]; uint8_t *tx = T >= 0 ? tex[T] : 0; int w = T >= 0 ? tw[T] : 1, h = T >= 0 ? th[T] : 1;
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
      float px = x + .5f, py = y + .5f, w1 = ((px-a[0])*(c[1]-a[1]) - (c[0]-a[0])*(py-a[1])) / ar, w2 = ((b[0]-a[0])*(py-a[1]) - (px-a[0])*(b[1]-a[1])) / ar, w0 = 1 - w1 - w2; if (w0 < 0 || w1 < 0 || w2 < 0) continue;
      float z = w0*a[2] + w1*b[2] + w2*c[2]; int i = y * W + x; if (z > zb[i] + 1e-5f) continue; float u = w0*a[6]+w1*b[6]+w2*c[6], q = w0*a[7]+w1*b[7]+w2*c[7]; uint8_t col[4] = {200,200,200,255};
      if (tx) { int iu = (int)floorf(u * w), iv = (int)floorf(q * h); iu = ((iu % w) + w) % w; iv = ((iv % h) + h) % h; memcpy(col, tx + (iv * w + iu) * 4, 4); } if (col[3] < 128) continue;
      zb[i] = z; rgb[i*3] = col[0]; rgb[i*3+1] = col[1]; rgb[i*3+2] = col[2]; for (int k = 0; k < 3; k++) nb[i*3+k] = w0*a[3+k]+w1*b[3+k]+w2*c[3+k]; ib[i] = sid[t]; uvb[i*2] = u; uvb[i*2+1] = q;
    }
  }
}
