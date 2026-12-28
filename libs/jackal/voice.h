#pragma once

// Sound-family voice owners and the DLL-provided device contracts.
#include "sound.h"
struct _MMIOINFO;

// SoundX returns zero on success. A zero fade interval is rejected with
// 10, while unsupported operations such as voice attribute changes return 11.
enum SoundDeviceResult {
  SoundSuccess = 0,
  SoundInvalidArgument = 10,
  SoundUnsupported = 11
};

// RECOVERY_BASE: v1 VoiceRx Sound 0x0 0x4c8960
class VoiceRx : public Sound {
 public:
  VoiceRx();
  virtual ~VoiceRx();
  virtual int unload();
  virtual int stop();
  virtual int release();
  // Shared dependency contracts; root owns the original shared identities.
  // RECOVERY_SHARED: v1 0x406b30 0x406b33 ?get_game_hwnd@VoiceRx@@UAEHXZ 0x4c8960
  virtual int get_game_hwnd() { return 0; }
  virtual int set_attrib(unsigned long);
  // RECOVERY_SHARED: v1 0x406b30 0x406b33 ?get_attrib@VoiceRx@@UAEHXZ 0x4c8960
  virtual int get_attrib() { return 0; }
  virtual int init(unsigned long, void *, unsigned long); // 33
  virtual int start();                                  // 34
  virtual int add_buffer(_MMIOINFO *);                   // 35
  virtual int get_buffer_size();                        // 36
  virtual int get_nbuffers();                           // 37
};

// RECOVERY_BASE: v1 VoiceTx Sound 0x0 0x4c8cc0
class VoiceTx : public Sound {
 public:
  VoiceTx();
  virtual ~VoiceTx();
  virtual int unload();
  virtual int stop();
  virtual int release();
  // RECOVERY_SHARED: v1 0x406b30 0x406b33 ?get_game_hwnd@VoiceTx@@UAEHXZ 0x4c8cc0
  virtual int get_game_hwnd() { return 0; }
  virtual int set_attrib(unsigned long);
  // RECOVERY_SHARED: v1 0x406b30 0x406b33 ?get_attrib@VoiceTx@@UAEHXZ 0x4c8cc0
  virtual int get_attrib() { return 0; }
  virtual int init(unsigned long, void *, unsigned long); // 33
  virtual _MMIOINFO *get_next_buffer();                        // 34, borrowed MMIOINFO pointer
  virtual int return_buffer(_MMIOINFO *);                // 35
  virtual int start();                                  // 36
  virtual int get_nbuffers();                           // 37

 private:
  // RECOVERY_MEMBER: v1 VoiceTx flags_54_ 0x54 0x4c8cc0
  unsigned int flags_54_;
};
