#pragma once
// Every save ends with a sum of the rest of it. If a memory card's let one of them rot, the game can tell, and has the one before it instead. Saves from before there was a seal count as sound.
#include <stdint.h>
#include <string.h>
#include <vector>
namespace seal {
inline uint32_t sum(const void *d, int n) { const uint8_t *p = (const uint8_t *)d; uint32_t h = 2166136261u; for (int i = 0; i < n; i++) h = (h ^ p[i]) * 16777619u; return h; }
inline void close(std::vector<uint8_t> &d) { const uint32_t s[2] = {0x4c414553u, sum(d.data(), (int)d.size())}; d.insert(d.end(), (const uint8_t *)s, (const uint8_t *)s + 8); }
inline int bare(const void *d, int n) { uint32_t m = 0; if (n >= 12) memcpy(&m, (const uint8_t *)d + n - 8, 4); return m == 0x4c414553u ? n - 8 : n; }   // how long it is without
inline bool whole(const void *d, int n) { const int k = bare(d, n); uint32_t s; if (k == n) return true; memcpy(&s, (const uint8_t *)d + n - 4, 4); return s == sum(d, k); }
// get(k): the save (0), the one that was being written (1), the one before (2), into d; how many bytes, 0 if there isn't one
template <class F> int pick(void *d, F get) {
    int worn = -1; for (int k = 0; k < 3; k++) { const int n = get(k); if (n < 4 || memcmp(d, "SFS", 3)) continue; if (whole(d, n)) return bare(d, n); if (worn < 0) worn = k; }
    return worn < 0 ? 0 : bare(d, get(worn));   // not a good one among them: most of it's better than none of it
}
}
