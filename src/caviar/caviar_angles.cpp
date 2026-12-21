// The projection table is a separate data contribution. In the linked image
// it follows the inflate block data and precedes the inflate tree data.
typedef unsigned char CaviarProjectionAngleRowCandidate[0x860];

// The 24 angle rows occupy writable data immediately before their pointer
// table. The renderer accesses them through read-only row pointers.
// Generated at build time from the 23 polar intervals and 89 azimuths
// used by the direction helper in caviar_raster.cpp.
// RECOVERY_OBJECT: v1 0x00699100 ?CaviarProjectionAngleData@@3PAY0IGA@EA
CaviarProjectionAngleRowCandidate CaviarProjectionAngleData[24] = {
#include "caviar_angle_rows.inc"
};

// RECOVERY_OBJECT: v1 0x006A5A00 ?CaviarProjectionAngleRows@@3PAPAY0IGA@$$CBEA
const CaviarProjectionAngleRowCandidate *CaviarProjectionAngleRows[24] = {
    &CaviarProjectionAngleData[0],  &CaviarProjectionAngleData[1],
    &CaviarProjectionAngleData[2],  &CaviarProjectionAngleData[3],
    &CaviarProjectionAngleData[4],  &CaviarProjectionAngleData[5],
    &CaviarProjectionAngleData[6],  &CaviarProjectionAngleData[7],
    &CaviarProjectionAngleData[8],  &CaviarProjectionAngleData[9],
    &CaviarProjectionAngleData[10], &CaviarProjectionAngleData[11],
    &CaviarProjectionAngleData[12], &CaviarProjectionAngleData[13],
    &CaviarProjectionAngleData[14], &CaviarProjectionAngleData[15],
    &CaviarProjectionAngleData[16], &CaviarProjectionAngleData[17],
    &CaviarProjectionAngleData[18], &CaviarProjectionAngleData[19],
    &CaviarProjectionAngleData[20], &CaviarProjectionAngleData[21],
    &CaviarProjectionAngleData[22], &CaviarProjectionAngleData[23]
};
