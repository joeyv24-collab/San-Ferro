#include "squeeze.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
namespace squeeze {
long out(const uint8_t *s, long n, uint8_t *const o0, long cap) {
    const uint8_t *const e = s + n; uint8_t *o = o0, *const oe = o0 + cap;
    while (s < e) {
        const unsigned t = *s++; size_t l = t >> 4;
        if (l == 15) { unsigned b; do { if (s >= e) return -1; b = *s++; l += b; } while (b == 255); }
        if (l > (size_t)(e - s) || l > (size_t)(oe - o)) return -1;
        if (l <= 16 && e - s >= 16 && oe - o >= 16) memcpy(o, s, 16); else memcpy(o, s, l);   // most of them are short: a fixed sixteen's quicker than asking
        s += l; o += l; if (s >= e) break;
        if (e - s < 2) return -1; const size_t d = s[0] | s[1] << 8; s += 2; if (!d || d > (size_t)(o - o0)) return -1;
        size_t m = (t & 15) + 4; if (m == 19) { unsigned b; do { if (s >= e) return -1; b = *s++; m += b; } while (b == 255); }
        if (m > (size_t)(oe - o)) return -1; const uint8_t *f = o - d; uint8_t *const to = o + m;
        if (d >= 16 && oe - to >= 16) { do { memcpy(o, f, 16); o += 16; f += 16; } while (o < to); o = to; }
        else if (d >= 8 && oe - to >= 8) { do { memcpy(o, f, 8); o += 8; f += 8; } while (o < to); o = to; }
        else if (d == 1) { memset(o, *f, m); o = to; }
        else while (o < to) *o++ = *f++;
    }
    return (long)(o - o0);
}
void *open(void *d, long *n) {
    uint8_t *q = (uint8_t *)d; if (!q || !n || *n < 8 || memcmp(q, "SFZ1", 4)) return d; uint32_t raw; memcpy(&raw, q + 4, 4);
    uint8_t *o = raw && raw < 64u << 20 ? (uint8_t *)malloc(raw) : 0; const bool ok = o && out(q + 8, *n - 8, o, raw) == (long)raw; free(d); if (!ok) { free(o); *n = 0; return 0; } *n = raw; return o;
}
}
