# Two-register address operand order `[r1+r2+K]` (MATCHING_GUIDE 3.4)

| script | question | answer |
| --- | --- | --- |
| run.py | scaled vs unscaled pairs; `G[f].q[p]`, pointer + int, `this` member arrays | a scaled index never swaps |
| sym.py | which of two register locals/parameters is printed first | the later *first-defined* local; the first-declared parameter; a local before a parameter; a source loop variable is always second |
| symwrap.py | does that order wrap with the number of earlier webs | no (0-70 locals, temporaries or loads) |
| dw.py, dw2.py, dwsize.py | design_workshop 0x00583E30 `PlayersData[f].proto_id_active[pid]` | a strength-reduced `pid` temp prints first (ours); only a source `pid` stepped in the for header gives the image's row-first order (`pid++ Veh slotx`); no prefix, size or subscript spelling moves it |
| hasfac.py | has_fac's built-byte load in a base loop | every header spelling gives the image's row-first order in isolation; proposal_menu's reversal comes from its spill context |

Screen: `analysis/leascreen.py FEALL.json --mem`.
