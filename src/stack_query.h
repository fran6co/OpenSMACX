#pragma once

// The selector controls both the filter arguments and the quantity returned.
enum StackQuery {
    STACK_PROTOTYPE = 0,
    STACK_COUNT = 1,
    STACK_PLAN = 2,
    STACK_TRIAD = 3,
    STACK_OFFENSE = 4,
    STACK_DEFENSE = 5,
    STACK_ABILITY = 6,
    STACK_COST = 7,
    STACK_FREE_BERTHS = 8,
    STACK_ORDER = 9,
    STACK_FACTION = 10,
    STACK_STATE = 11,
    STACK_DEFENSE_FAVORED = 12,
    STACK_MISSILES = 13,
    STACK_DEFENDERS = 14,
    STACK_ARTILLERY = 15,
    STACK_DEFENDERS_OR_RECON = 16,
    STACK_CATEGORY = 17,
    STACK_LONG_RANGE_AIR = 18,
    STACK_NO_OFFENSE = 19
};
