/*
 * OpenSMACX - an open source clone of Sid Meier's Alpha Centauri.
 * Copyright (C) 2013-2021 Brendan Casey
 *
 * OpenSMACX is free software: you can redistribute it and / or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * OpenSMACX is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with OpenSMACX. If not, see <http://www.gnu.org/licenses/>.
 */
// The home of PointerList<T> (jackal/winnodelist.h), the Mac build's
// PointerList<P3Win>. Every member is defined in the header: the Windows image
// expands them at their call sites, and its only out-of-line copies - the
// destructor 0x005F86F0 and its deleting twin 0x005F8770 - are COMDATs that
// window.cpp, the first user, emits.
#include "stdafx.h"
#include "winnodelist.h"
