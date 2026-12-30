// CAVIAR_CPU.CPP for any processor. The original asks an Intel processor for its family, to choose a renderer. Both
// choices lead to the same renderers, which are C++ here, so this always reports the original's best class.
#include "caviar_cpu.h"

unsigned long vox_vendor_intel[3] = {0x756e6547, 0x49656e69, 0x6c65746e};
unsigned long vox_vendor_amd[3] = {0x68747541, 0x69746e65, 0x444d4163};

void vox_get_cpu_type() {
    g_vox_renderer_rank = 5;
    cpu_maker_ = 0;
}
