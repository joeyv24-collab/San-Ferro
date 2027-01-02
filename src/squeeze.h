#pragma once
// Files are read off the memory card squeezed: a quarter of the size, a quarter of the wait. This blows them back up (LZ4's block format).
// tools/squeeze.py makes them, into packed/, and that's what goes in the game; assets/ has the ones the other tools work on.
namespace squeeze {
long out(const unsigned char *in, long n, unsigned char *o, long cap);   // how many bytes came out, or -1: that's not what it says it is
void *open(void *d, long *n);                                            // a whole file, malloc'd: back it comes, blown up if it needed it (and the old one's freed)
}
