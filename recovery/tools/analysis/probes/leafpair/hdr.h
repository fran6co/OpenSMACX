#include "probe.h"
struct PD { int pad0[0xf7]; int fight; int growth; int tech; int wealth; int power; int pad1[100]; };
struct PE { int pad0[0xf7]; int power; int growth; int tech; int wealth; int fight; int pad1[100]; };
extern PD PDs[8];
extern PE PEs[8];
extern int GA, GB, GC;
struct MS { int a, b, seed; };
struct GS { int pad[0x11]; int turn; };
extern MS MSt; extern GS GSt;
void k(int); int h(int); void k2(int, int);
