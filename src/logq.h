#pragma once
// The log goes to the memory card, and a memory card can take twenty thousandths of a second over one line. So whoever has something to say drops it
// in here and gets on, and a thread with nothing better to do writes it down. Any thread can say something; one writes.
#include <atomic>
#include <cstdint>
struct LogQ {
    static const unsigned N = 64; static const int W = 240;
    struct Line { std::atomic<unsigned> turn{0}; int n = 0; char s[W]; } l[N]; std::atomic<unsigned> in{0}; unsigned out = 0; std::atomic<unsigned> done{0};
    LogQ() { for (unsigned i = 0; i < N; i++) l[i].turn.store(i, std::memory_order_relaxed); }
    // a line to fill in, or null when it's full: then it's the caller's business whether to wait
    Line *claim() {
        unsigned at = in.load(std::memory_order_relaxed);
        for (;;) { Line &q = l[at % N]; const int d = (int)(q.turn.load(std::memory_order_acquire) - at); if (d == 0) { if (in.compare_exchange_weak(at, at + 1, std::memory_order_relaxed)) return &q; } else if (d < 0) return 0; else at = in.load(std::memory_order_relaxed); }
    }
    void put(Line *q) { q->turn.store(q->turn.load(std::memory_order_relaxed) + 1, std::memory_order_release); }
    // everything that's ready, in the order it was said. Returns how many
    template <class F> int drain(F write) { int k = 0; for (;;) { Line &q = l[out % N]; if (q.turn.load(std::memory_order_acquire) != out + 1) break; write(q.s, q.n); q.turn.store(out + N, std::memory_order_release); out++; k++; } return k; }
    void written() { done.store(out, std::memory_order_release); }   // it's on the card now
    bool empty() const { return done.load(std::memory_order_acquire) == in.load(std::memory_order_acquire); }
};
