// RECOVERY_IMPORT: v1 __imp__RtlUnwind@16 KERNEL32.dll name:RtlUnwind
// Original-image bindings for this dependency.
// These are verification obligations, not claims of current matching.
// Dependency inputs are unmodified; this companion owns its recovery metadata.
// RECOVERY_COMPONENT_BEGIN v1
// {
//   "archive_sha256": "cd4a546f71481319aeee455aa0fb51698a094f9d3e6d8339acf445489a263c68",
//   "component": {
//     "component_id": "kernel32-import-thunks",
//     "delivery": "system_import",
//     "evidence": [
//       "Original thunk boundary and IAT identity independently checked against the pinned PE.",
//       "Physical external KERNEL32.LIB short-import record identifies a dependency thunk, not an application C++ function.",
//       "Verification target only: LIBCMT exsup.obj calls _RtlUnwind@16 through this thunk; it carries no banked byte claim."
//     ],
//     "ownership": "system",
//     "version": "VC6 short-import record correspondence; operating-system DLL version/ABI/runtime unverified."
//   },
//   "kind": "system_import_component",
//   "license_evidence": "Local proprietary VC6 archive /home/fran6co/opt/vc6/LIB/KERNEL32.LIB; redistribution rights are not established.",
//   "schema_version": 1,
//   "image": {
//     "sha256": "01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf",
//     "address_space": "pe:va"
//   },
//   "bindings": [
//     {"evidence": "Pinned six-byte FF25 thunk (jmp [0x0066919C]) with a unique HIGHLOW operand fixup; independent original loader slot KERNEL32.dll!RtlUnwind; physical pinned VC6 short code import record _RtlUnwind@16, the REL32 target of LIBCMT exsup.obj __global_unwind2 at 0x0064523F. DLL ABI/runtime and linked selection remain unproved.", "import_symbol": "__imp__RtlUnwind@16", "occurrence": 554, "origin": "0x0065021A", "spans": ["0x0065021A-0x00650220"], "symbol": "RtlUnwind", "unit": "KERNEL32.dll"}
//   ]
// }
// RECOVERY_COMPONENT_END
