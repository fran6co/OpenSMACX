#pragma once

#include <cstddef>

// The original save/load block at 0x009A3840 has 35 records with a 0x8C
// stride. FameWin::try_to_add_me writes these fields and copies three names
// from Player; the final 0x22 bytes still need interpretation. The first byte
// is set when an entry is added and cleared after failed file I/O.
struct HallOfFameRecord {
  unsigned char present;
  unsigned char award_flags;
  unsigned char unknown_02[2];
  int year;
  int leader_one;
  int leader_two;
  int rating;
  // Provisional name: try_to_add_me 0x0044A660 stores score_items_[4];
  // on_redraw prints it under label 327 Secret Projects
  int secret_projects;
  // Provisional name: try_to_add_me 0x0044A660 stores score_items_[0];
  // on_redraw prints it under label 685 POPULATION
  int population;
  // Provisional name: try_to_add_me 0x0044A660 stores score_items_[2] + [3];
  // on_redraw prints it under label 76 Technologies
  int technologies;
  // Provisional name: try_to_add_me 0x0044A660 stores diff_level; on_redraw
  // prints Difficulty[it] under label 1064
  unsigned char difficulty;
  // Provisional name: try_to_add_me 0x0044A660: 0 none, 1 rare, 2 abundant
  // (MapNativeLifeForms); on_redraw prints label 578 for 2
  unsigned char native_life;
  char leader_title[24];
  char leader_name[24];
  char faction_noun[24];
  unsigned char unknown_6A[2];
  int unknown_6C[8];  // eight dwords FameWin copies one by one
};

enum { HallOfFameRecordCount = 35 };
extern HallOfFameRecord HallOfFameRecords[HallOfFameRecordCount];

void __cdecl clear_hall_of_fame();
void __cdecl hall_of_fame(int add_current_player);

