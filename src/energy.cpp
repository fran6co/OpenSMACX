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

// The accounting functions and their shared totals follow DiploWin's
// generated lifecycle code and precede the FX initializers in the image.
// This contribution boundary is inferred from the code and data order.
#include "stdafx.h"
#include "base.h"
#include "faction.h"
#include "game.h"
#include "technology.h"
#include "alpha.h"
#include "general.h"
#include <vfw.h>

// The report and social screens share this accounting block. The original
// accesses a 512-entry per-base table immediately after the maintenance sum,
// followed by three totals, 70 facility counters, and loan payments. VC6 places the SDK
// storage after these uninitialized globals and before the explicitly
// zeroed net income. Both groups start at zero.
// RECOVERY_OBJECT: v2 0x007492DC 0x007492E0 ?EnergyMaintenanceTotal@@3HA 0x00445130
int EnergyMaintenanceTotal;

// RECOVERY_OBJECT: v4 0x007492E0 0x00749AE0 ?EnergyBaseMaintenance@@3PAHA 0x00445130 target ?BaseFacilityMaintenance@@3PAHA
int BaseFacilityMaintenance[MaxBaseNum];

// RECOVERY_OBJECT: v2 0x00749AE0 0x00749AE4 ?EnergyLabsTotal@@3HA 0x00445130
int EnergyLabsTotal;

// RECOVERY_OBJECT: v4 0x00749AE4 0x00749AE8 ?BreakthroughTurnsGlobal@@3HA 0x00445130 target ?TurnsToNextTech@@3HA
int TurnsToNextTech;

// RECOVERY_OBJECT: v2 0x00749AE8 0x00749AEC ?EnergyEconomyTotal@@3HA 0x00445130
int EnergyEconomyTotal;

// RECOVERY_OBJECT: v4 0x00749AEC 0x00749C04 ?EnergyFacilityCounts@@3PAHA 0x00445130 target ?EnergyFacilityInventory@@3PAHA
int EnergyFacilityInventory[70];

// RECOVERY_OBJECT: v4 0x00749C04 0x00749C08 ?EnergyCommerceDelta@@3HA 0x00445130 target ?LoanPaymentDelta@@3HA
int LoanPaymentDelta;

// RECOVERY_OBJECT: v2 0x00749C0C 0x00749C10 ?NetIncomeGlobal@@3HA 0x00445130
int NetIncomeGlobal = 0;

// Historical EnergyDiscountBaseIndex at 0x009A6578 is the source-owned
// SecretProject.self_aware_colony field (+0x64), written with the other
// project locations. A separate initialized scalar severed that lifetime.

// ORIGINAL: 0x00445130 ?energy_compute@@YAXHH@Z 0x00445130-0x00445433 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:276d612614085e5d57743cf8cc92903d9468e346:src/unrecovered/00445130.cpp", "src/base.h", "src/faction.h", "git:3ea0467addad98356ec7ab97d41d8b02fab9debd:src/hypothesis_layouts.h"], "reason": "Recover the shared energy accounting pass through Base and PlayerData fields, owning its report totals and per-base/facility tables instead of calling a fixed executable address."}
// TRIED: translated per-instruction against the disasm (cross-checked against the Ghidra hypothesis for the per-base accumulation, tech-level clamp, and pairwise unit-bonus loop) rather than reusing ghidra's `(int*)param_1` pointer-cast style; the neg/sbb/neg boolean idiom collapsed to a plain `(a&b)!=0` comparison, the cdq/sar halving collapsed to `/2`. MISMATCH #10 mov/xor in the zero-fill prologue; compiles and follows the disasm's three sections (per-base loop, tech-rate energy cost, cross-faction facility bonus loop) in order.
void __cdecl energy_compute(int faction_id, int recompute_bases) {
    EnergyLabsTotal = 0;
    NetIncomeGlobal = 0;
    EnergyMaintenanceTotal = 0;
    EnergyEconomyTotal = 0;
    LoanPaymentDelta = 0;
    for (int i = 0; i < 70; i++) {
        EnergyFacilityInventory[i] = 0;
    }

    int discount_carry = 0;
    for (int base_id = 0; base_id < GameDataStateStorage.fields_.base_current_count_; ++base_id) {
        BaseFacilityMaintenance[base_id] = 0;
        if (Bases[base_id].faction_id_current != faction_id) continue;
        if (recompute_bases) {
            set_base(base_id);
            base_compute(1);
        }

        int maintenance = 0;
        for (int facility = 0; facility < 70; ++facility) {
            if (has_fac(facility, base_id, 0)) {
                ++EnergyFacilityInventory[facility];
                maintenance += fac_maint(facility, faction_id);
            }
        }
        if (has_project(SP_SELF_AWARE_COLONY, faction_id)) {
            // The image carries the odd half-maintenance remainder across
            // bases; keep its order rather than rounding each base alone.
            if (discount_carry) ++maintenance;
            discount_carry = maintenance & 1;
            maintenance /= 2;
        }

        BaseFacilityMaintenance[base_id] = maintenance;
        EnergyLabsTotal += Bases[base_id].energy_total_[2];
        NetIncomeGlobal += Bases[base_id].energy_total_[0] - maintenance;
        EnergyMaintenanceTotal += maintenance;
        EnergyEconomyTotal += Bases[base_id].energy_total_[0];
    }

    const int research_cost = tech_rate(faction_id);
    EnergyLabsTotal = (range(PlayersData[faction_id].soc_effect_pending.values_[SocialEffect::RESEARCH], -5, 5)
        + 10) * EnergyLabsTotal * 10;
    if (EnergyLabsTotal > 0) {
        TurnsToNextTech = (EnergyLabsTotal - 1 + research_cost * 100) / EnergyLabsTotal;
    } else {
        TurnsToNextTech = 9999;
    }

    for (int other = 1; other < 8; ++other) {
        if (other == faction_id || !is_alive(other) || !is_alive(faction_id) ||
            (PlayersData[faction_id].diplo_treaties[other] & 0x10u)) continue;

        if (PlayersData[faction_id].loan_balance[other] &&
            !PlayersData[other].sanction_turns) {
            const int payment = PlayersData[faction_id].loan_payment[other];
            NetIncomeGlobal -= payment;
            LoanPaymentDelta -= payment;
        }
        if (PlayersData[other].loan_balance[faction_id] &&
            !PlayersData[faction_id].sanction_turns) {
            const int payment = PlayersData[other].loan_payment[faction_id];
            NetIncomeGlobal += payment;
            LoanPaymentDelta += payment;
        }
    }
}

/*
Purpose: The ceiling on a single energy allocation slider. The legacy
         implementation is a constant return.
// ORIGINAL: 0x00445440 ?energy_limit@@YAHH@Z 0x00445440-0x00445446 BYTE_EXACT
// size      6 bytes
// prototype int (__cdecl ?energy_limit@@YAHH@Z)(int factionID)
// callers   3   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
Return Value: 10
Status: Complete
*/
int __cdecl energy_limit(int) {
    return 10;
}
