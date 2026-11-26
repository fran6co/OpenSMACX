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
#pragma once

#include "midi.h"

class FactionAmbience;
extern FactionAmbience *FactionMusic;
extern int LastAmbienceVehicle;
void __cdecl load_music(int faction_id);
void __cdecl ambience_veh(int vehicle_id);

/*
 * Sound owns the common 0x54-byte device/lifetime prefix. Midi adds its
 * mode byte and sequencer interface; Ambience changes load/unload behavior
 * without adding storage. Constructor 0x004C8460 stages Sound, Midi and
 * Ambience tables on the same receiver, not a second embedded sound object.
 *
 * FactionAmbience owns the shared event state at 0x58..0x6D and virtual
 * events 75..89. Its subclasses provide the faction-specific sequencing.
 * Original allocation sizes, constructor stores and event accesses establish
 * the differing subclass tails; no copied table or opaque base storage is used.
 */
// Original4C8460 stages Midi66E538 before Ambience66E664; both endat58.
class Ambience : public Midi {
 public:
  Ambience();
  int load(const char *filename);
  int unload();
};
static_assert(sizeof(Midi) == 0x58, "Midi adds its single mode byte to Sound");
static_assert(sizeof(Ambience) == 0x58, "Ambience adds behavior, not storage");


// RECOVERY_GENERATED_MEMBER: v1 complete_destructor 0x004483C0 0x004483C5 ??1FactionAmbience@@UAE@XZ 0x004471F0
// RECOVERY_GENERATED_MEMBER: v1 deleting_destructor 0x00448390 0x004483B1 ??_GFactionAmbience@@UAEPAXI@Z 0x004471F0
class FactionAmbience : public Ambience {
 public:
  FactionAmbience();
  // Events75..89, original tables66C0F8/66BB58/66BE28/66BF90/66BCC0.
  virtual void begin();
  virtual void tech();
  virtual void terraform();
  virtual void production();
  virtual void general();
  virtual void popup1();
  virtual void eot();
  virtual void hostility();
  virtual void basewin_show();
  virtual void basewin_hide();
  virtual void new_base();
  virtual void energy_resources();
  virtual void design_window_show();
  virtual void design_window_hide();
  virtual void base_liberated();
 protected:
  // Provisional name: SAmbience::tech 0x004476E0 / AAmbience::tech 0x00448280
  // increment it; ctor 0x004471F0 clears it
  uint32_t tech_count_;
  uint32_t field_5C_;
  uint32_t field_60_;
  uint32_t field_64_;
  // Provisional name: GAmbience::begin 0x00447BC0 stores 0x18, new_base stops
  // it and stores 0x19, general transposes it
  uint32_t current_trackset_;
  // Provisional name: basewin_show 0x00447270 sets it, basewin_hide clears it;
  // UAmbience::general tests it
  uint8_t basewin_open_;
  // Provisional name: design_window_show 0x00447290 sets it,
  // design_window_hide clears it; BAmbience::general tests it
  uint8_t design_window_open_;
};
static_assert(sizeof(FactionAmbience) == 0x70,
              "Faction ambience owns the common event state58..6D");

class AAmbience : public FactionAmbience {
 public:
  AAmbience() {}
  void begin();
  void general();
  void tech();
};
static_assert(sizeof(AAmbience) == 0x70, "AAmbience has no added storage");

// RECOVERY_GENERATED_MEMBER: v1 complete_destructor 0x004483C0 0x004483C5 ??1BAmbience@@UAE@XZ 0x004478D0
// RECOVERY_GENERATED_MEMBER: v1 deleting_destructor 0x00448390 0x004483B1 ??_GBAmbience@@UAEPAXI@Z 0x004478D0
class BAmbience : public FactionAmbience {
 public:
  // 0x004478D0 initializes the B-specific counters after FactionAmbience.
  BAmbience();
  void begin();
  // This store was formerly represented by the seed-only byte accessor at
  // 0x00447AB0; the mapped body and constructor both identify byte +0x6D.
  void design_window_show();
  void design_window_hide();
  void new_base();
  void base_liberated();
  // Known original members retained as declarations while their global state
  // dependencies remain unbound in product source.
  void general();
  void hostility();

 private:
  // Provisional name: new_base 0x00447B30 increments it; general 0x00447940
  // adds trackset 11 when it exceeds 1
  int32_t base_count_;
  // Provisional name: general 0x00447940 steps it by 500 (wraps above 500 to
  // -1000) and passes it to xpose_trackset
  int32_t transpose_;
  // Provisional name: general 0x00447940 plays it and cycles 20..22; ctor
  // 0x004478D0 seeds 20
  int32_t ambient_track_;
  // Provisional name: general 0x00447940 plays it and steps it by 2 within
  // 16..20; ctor seeds 15
  int32_t music_track_;
};

static_assert(sizeof(BAmbience) == 0x80,
              "BAmbience layout must match its constructor and event accesses");


class UAmbience : public FactionAmbience {
 public:
  // homed from 00447550.cpp
  void basewin_hide();

 public:
  // homed from 00447530.cpp
  void basewin_show();

 public:
  // homed from 00447510.cpp
  void begin();

 public:
  // homed from 00447570.cpp
  void general();

 public:
  UAmbience();
  void tech();
  void popup1();
  void eot();

  // No constructor for this variant survives in the catalog, so unlike its
  // siblings nothing evidences fields of its own.

  // Storage the image proves is here: its own methods reach 0x6D.
  // Extent only - this class carries no size assertion, and the bound is a floor.
  // 6 member(s) from the IDA database, 0 named; it starts a member at 0x58, which is where src/ ends.

};

// MAmbience and SAmbience are evidenced the same way FactionAmbience and
// GAmbience are: by what their constructors write. Neither has any other
// recovered method, so these fields and nothing beyond them are what the image
// establishes - the same rule the file header sets out, applied to two more
// variants rather than relaxed for them.
// RECOVERY_GENERATED_MEMBER: v1 complete_destructor 0x004483C0 0x004483C5 ??1MAmbience@@UAE@XZ 0x00447310
// RECOVERY_GENERATED_MEMBER: v1 deleting_destructor 0x00448390 0x004483B1 ??_GMAmbience@@UAEPAXI@Z 0x00447310
class MAmbience : public FactionAmbience {
 public:
  // homed from 004474e0.cpp
  void new_base();

 public:
  // homed from 004474b0.cpp
  void production();

 public:
  // homed from 00447490.cpp
  void energy_resources();

 public:
  // homed from 00447470.cpp
  void tech();

 public:
  // homed from 00447340.cpp
  void begin();

 public:
  // homed from 00447360.cpp
  void general();

 public:
  MAmbience();

 private:
  // SIGNED: MAmbience::general compares it against 0x1f4 with `jle`
  // (0x00447444) and wraps it to -700, so uint32_t spells `jbe`. Same
  // evidence as SAmbience::hostility_trackset_ below.
  // Provisional name: general 0x00447360 steps it by 0x64 (wraps above 0x1F4
  // to -700) and passes it to xpose_trackset
  int32_t transpose_;
};

static_assert(sizeof(MAmbience) == 0x74,
              "MAmbience layout must match the original executable");

// RECOVERY_GENERATED_MEMBER: v1 complete_destructor 0x004483C0 0x004483C5 ??1SAmbience@@UAE@XZ 0x00447850
// RECOVERY_GENERATED_MEMBER: v1 deleting_destructor 0x00448390 0x004483B1 ??_GSAmbience@@UAEPAXI@Z 0x00447850
class SAmbience : public FactionAmbience {
 public:
  void tech();
  // homed from 00447880.cpp
  void base_liberated();

 public:
  // homed from 00447840.cpp
  void production();

 public:
  // homed from 004476c0.cpp
  void begin();

 public:
  // homed from 004477b0.cpp
  void hostility();

 public:
  // homed from 004476f0.cpp
  void general();

 public:
  SAmbience();

 private:
  // SIGNED, and not by style: SAmbience::hostility compares both against a
  // positive bound with `jle` (0x004477EA `cmp eax, 0x67`, 0x00447821
  // `cmp eax, 0x12c`) and wraps each downward past zero when it exceeds it,
  // which only a signed field spells. `uint32_t` gave `jbe` and lost 2 of 46.
  // Provisional name: hostility 0x004477B0 cycles it 0x65..0x67 and plays it
  int32_t hostility_trackset_;
  // Provisional name: hostility 0x004477B0 transposes by it, then steps it by
  // 0x64 (wraps above 0x12C to -0x12C)
  int32_t transpose_;
};

static_assert(sizeof(SAmbience) == 0x78,
              "SAmbience layout must match the original executable");

// RECOVERY_GENERATED_MEMBER: v1 complete_destructor 0x004483C0 0x004483C5 ??1GAmbience@@UAE@XZ 0x00447B90
// RECOVERY_GENERATED_MEMBER: v1 deleting_destructor 0x00448390 0x004483B1 ??_GGAmbience@@UAEPAXI@Z 0x00447B90
class GAmbience : public FactionAmbience {
 public:
  // homed from 00447cd0.cpp
  void new_base();

 public:
  // homed from 00447c70.cpp
  void terraform();

 public:
  // homed from 00447c00.cpp
  void general();

 public:
  // homed from 00447bc0.cpp
  void begin();

 public:
  GAmbience();
  void tech();
  void production();
  void popup1();
  void eot();
  void basewin_show();
  void basewin_hide();

 private:
  // Original 0x00447C32 uses signed jle; general wraps this counter below zero.
  // Provisional name: general 0x00447C00 transposes current_trackset_ by it
  // and steps it by 300 or 700
  int32_t transpose_;
};

static_assert(sizeof(GAmbience) == 0x74,
              "GAmbience layout must match the original executable");
