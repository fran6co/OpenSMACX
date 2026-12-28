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
// the same point (see caviar_projection.h). Expects unsigned int.
#pragma once

// Six separate cells: a structure would be aligned to eight bytes, and the
// image starts these at 0x009BE6A4.
extern void *vox_setup_depth_buffer_;
extern void *vox_setup_colour_buffer_;
extern void *vox_setup_shadow_buffer_;
extern unsigned int vox_setup_colour_row_step_;
extern unsigned int vox_setup_depth_row_step_;
extern unsigned int vox_setup_shadow_row_step_;
