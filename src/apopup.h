#pragma once

/* Original popup convenience overloads recovered in apopup.cpp. */
int __cdecl POP3(const char *section, const char *unused, int recipient,
                 int x, int y);
// Header inline: battle_fight's early report expands it in place;
// battle_fight's late COMBATWIN report calls the copy at 0x0050B8D0.
inline int __cdecl POP3(const char *section, int mode, int x, int y) {   // 0050B8D0
    return POP3(section, static_cast<const char *>(0), mode, x, y);
}
