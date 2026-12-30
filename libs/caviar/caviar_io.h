#pragma once

// Caviar's shared callback-backed allocation and exact byte-stream reader.
// Keep record parsing and engine message storage in their own owners.
extern "C" int __cdecl vox_read(int fd, void *buffer, int count);
extern "C" int __cdecl vox_malloc(int size, void *out_storage);

