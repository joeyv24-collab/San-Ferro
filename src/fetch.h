#pragma once
// Reading ahead. The memory card is slow and patient, the processor's quick and isn't: so a thread of its own fetches the files in the order
// they'll be wanted while the game gets on with laying out the city, and whoever wants one finds it already on the table. plat_load() looks here first.
namespace fetch {
void halt(); void begin();                                  // before anything else is loaded
void ahead(const char *asset);                 // somebody will want this soon
int job(void (*fn)(void *), void *arg);        // and do this, once everything asked for so far has come. Sums only: no graphics calls. Returns a ticket
void wait(int ticket);
extern void (*meanwhile)();                    // something useful to do instead of standing about in wait()
bool done(int ticket);
bool coming(const char *asset);                // asked for, and not all here yet
void *take(const char *asset, long *n);        // here it is; it's yours to free. 0: nobody asked for it
}
