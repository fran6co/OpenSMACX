/*
 * OpenSMACX - an open source clone of Sid Meier's Alpha Centauri.
 * Copyright (C) 2013-2021 Brendan Casey
 *
 * OpenSMACX is free software: you can redistribute it and / or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 */
// The draw setup copy, split out of vox_engine.h unchanged and included at
// the same point (see caviar_projection.h). Expects uint32_t.
#pragma once

struct CaviarDrawSetupPointerStorageCandidate {
    void *depth_buffer_;
    void *colour_buffer_;
    void *shadow_buffer_;
    uint32_t colour_row_step_;
    uint32_t depth_row_step_;
    uint32_t shadow_row_step_;
};
typedef char CaviarDrawSetupPointerStorageCandidate_x86_size[
    sizeof(void *) != 4 || sizeof(CaviarDrawSetupPointerStorageCandidate) == 0x18
        ? 1 : -1];
extern CaviarDrawSetupPointerStorageCandidate vox_setup_copy_;
