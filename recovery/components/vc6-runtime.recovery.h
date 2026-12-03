// Original-image bindings for the selected precompiled runtime dependency.
// The original ledger cleanup at 0x5D4990 directly calls this function.
// Its original control flow ends at RET 0x644F20 or RET 0x644F39; the next
// independent argument-processing leaf starts at 0x644F3A. The entry and
// terminal instructions bound the span independently of the library member.
// Its direct lock/unlock and small-block-heap callees share this dependency.
// Original control-flow walks from those entries terminate at 0x647D64,
// 0x647D79, 0x647E1E and 0x648149 respectively, without indirect jumps.
// Startup calls _heap_init at 0x646CF6; it creates the heap handle before
// calling __sbh_heap_init at 0x647D9A. Their failure/success returns bound
// 0x647D7A-0x647DB6 and 0x647DB6-0x647DF4 independently of object sizes.
// The local CRT sources are ownership/type evidence, not application code to
// recreate: HEAPINIT.C declares HANDLE _crtheap; SBHEAP.C/WINHEAP.H declare
// the small-block HEADER list, scan/defer pointers and count/capacity values.
// Original initialization establishes _crtheap at 0x9C11C4 (HeapCreate result),
// __sbh_pHeaderList at 0x9C11C0 (HeapAlloc result, 16 headers of 0x14 bytes),
// __sbh_pHeaderScan at 0x9C11B4 (the same list), __sbh_pHeaderDefer at
// 0x9C11B8 and __sbh_cntHeaderList at 0x9C11BC (zero), and
// __sbh_sizeHeaderList at 0x9C11AC (16). These identify CRT-owned storage;
// they are NOT aliases to export as application relocation targets. The
// corresponding COFF common requests need selected-allocation evidence, not
// fabricated C++ definitions or an extent inferred from neighboring symbols.
// This does not identify the remaining runtime or prove final-link selection.
// The DLL/export identities below resolve through the original import directory,
// never by copying an address operand into a pointer binding.
// RECOVERY_IMPORT: v1 __imp__HeapFree@12 KERNEL32.dll name:HeapFree
// RECOVERY_IMPORT: v1 __imp__InitializeCriticalSection@4 KERNEL32.dll name:InitializeCriticalSection
// RECOVERY_IMPORT: v1 __imp__EnterCriticalSection@4 KERNEL32.dll name:EnterCriticalSection
// RECOVERY_IMPORT: v1 __imp__LeaveCriticalSection@4 KERNEL32.dll name:LeaveCriticalSection
// RECOVERY_IMPORT: v1 __imp__VirtualFree@12 KERNEL32.dll name:VirtualFree
// RECOVERY_IMPORT: v1 __imp__HeapCreate@12 KERNEL32.dll name:HeapCreate
// RECOVERY_IMPORT: v1 __imp__HeapDestroy@4 KERNEL32.dll name:HeapDestroy
// RECOVERY_IMPORT: v1 __imp__HeapAlloc@12 KERNEL32.dll name:HeapAlloc
// RECOVERY_IMPORT: v1 __imp__WriteFile@20 KERNEL32.dll name:WriteFile
// RECOVERY_IMPORT: v1 __imp__GetLastError@0 KERNEL32.dll name:GetLastError
// RECOVERY_IMPORT: v1 __imp__CreateDirectoryA@8 KERNEL32.dll name:CreateDirectoryA
// RECOVERY_IMPORT: v1 __imp__DeleteFileA@4 KERNEL32.dll name:DeleteFileA
// RECOVERY_IMPORT: v1 __imp__MoveFileA@8 KERNEL32.dll name:MoveFileA
// RECOVERY_IMPORT: v1 __imp__IsBadReadPtr@8 KERNEL32.dll name:IsBadReadPtr
// RECOVERY_IMPORT: v1 __imp__IsBadWritePtr@8 KERNEL32.dll name:IsBadWritePtr
// Original-image bindings for this dependency.
// These are verification obligations, not claims of current matching.
// Dependency inputs are unmodified; this companion owns its recovery metadata.
// RECOVERY_COMPONENT_BEGIN v1
// {
//   "absolute_symbols": [
//     {
//       "evidence": "exsup.obj defines __except_list as a COFF absolute with value 0, storage 2. Every /GX function with unwind state emits DIR32 references to it; the linker resolves them all to 0, so the original image operands (the fs:[0] chain-head encodings) equal the candidate operands byte for byte. The TIB chain itself is loader state, never an image address.",
//       "symbol": "__except_list",
//       "unit": "build/intel/mt_obj/exsup.obj",
//       "value": 0
//     }
//   ],
//   "archive_sha256": "1ef9c27b4f76031e40fcbdf7d518adc4969f90d6a00dd1ea88697907268c1b2b",
//   "code_sections": [
//     {
//       "entries": [
//         {
//           "evidence": "Complete unique external function inventory of the pinned COFF section; entry only.",
//           "name": "__global_unwind2",
//           "offset": 0
//         },
//         {
//           "evidence": "Complete unique external function inventory of the pinned COFF section; entry only.",
//           "name": "__local_unwind2",
//           "offset": 66
//         },
//         {
//           "evidence": "Complete unique external function inventory of the pinned COFF section; entry only.",
//           "name": "__NLG_Return2",
//           "offset": 154
//         },
//         {
//           "evidence": "Complete unique external function inventory of the pinned COFF section; entry only.",
//           "name": "__abnormal_termination",
//           "offset": 170
//         },
//         {
//           "evidence": "Complete unique external function inventory of the pinned COFF section; entry only.",
//           "name": "__NLG_Notify1",
//           "offset": 205
//         },
//         {
//           "evidence": "Complete unique external function inventory of the pinned COFF section; entry only.",
//           "name": "__NLG_Notify",
//           "offset": 214
//         },
//         {
//           "evidence": "Complete unique external function inventory of the pinned COFF section; entry only.",
//           "name": "__NLG_Dispatch",
//           "offset": 233
//         }
//       ],
//       "evidence": "Pinned VC6-era multithreaded LIBCMT contribution: the whole ordinary code section corresponds to this original image range outside relocation operands. Section membership is dependency provenance only, not a callable identity, original body boundary, or per-symbol extent. Original archive-member selection, complete relocation-target closure, final-link retention/allocation, original runtime version, and runtime equivalence remain unproved.",
//       "origin": {
//         "address": 6574636,
//         "address_space": "pe:va",
//         "image_sha256": "01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf"
//       },
//       "section": 1,
//       "section_name": ".text",
//       "span": {
//         "end": 6574874,
//         "start": 6574636
//       },
//       "unit": "build/intel/mt_obj/exsup.obj"
//     },
//     {
//       "entries": [
//         {
//           "evidence": "The pinned archive member defines exactly the two named external function symbols at section offset zero. The independently bounded whole contribution and complete physical symbol inventory must verify before these same-address aliases can resolve scoped references; no separate function extent or linked selection is inferred.",
//           "name": "__alloca_probe",
//           "offset": 0
//         },
//         {
//           "evidence": "The pinned archive member defines exactly the two named external function symbols at section offset zero. The independently bounded whole contribution and complete physical symbol inventory must verify before these same-address aliases can resolve scoped references; no separate function extent or linked selection is inferred.",
//           "name": "__chkstk",
//           "offset": 0
//         }
//       ],
//       "evidence": "Pinned VC6-era multithreaded LIBCMT contribution: the whole ordinary code section corresponds to this original image range outside relocation operands. Section membership is dependency provenance only, not a callable identity, original body boundary, or per-symbol extent. Original archive-member selection, complete relocation-target closure, final-link retention/allocation, original runtime version, and runtime equivalence remain unproved.",
//       "origin": {
//         "address": 6575440,
//         "address_space": "pe:va",
//         "image_sha256": "01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf"
//       },
//       "section": 1,
//       "section_name": ".text",
//       "span": {
//         "end": 6575487,
//         "start": 6575440
//       },
//       "unit": "build/intel/mt_obj/chkstk.obj"
//     },
//     {
//       "entries": [
//         {
//           "evidence": "Unique defined external function symbol in the pinned complete strchr.obj contribution; no independent function extent is inferred.",
//           "name": "_strchr",
//           "offset": 16
//         },
//         {
//           "evidence": "Unique defined external function symbol in the same pinned complete strchr.obj contribution; shared-tail entry only, no independent function extent is inferred.",
//           "name": "___from_strstr_to_strchr",
//           "offset": 22
//         }
//       ],
//       "evidence": "Pinned VC6-era multithreaded LIBCMT contribution: the whole ordinary code section corresponds to this original image range outside relocation operands. Section membership is dependency provenance only, not a callable identity, original body boundary, or per-symbol extent. Original archive-member selection, complete relocation-target closure, final-link retention/allocation, original runtime version, and runtime equivalence remain unproved.",
//       "origin": {
//         "address": 6577600,
//         "address_space": "pe:va",
//         "image_sha256": "01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf"
//       },
//       "section": 1,
//       "section_name": ".text",
//       "span": {
//         "end": 6577804,
//         "start": 6577600
//       },
//       "unit": "build/intel/mt_obj/strchr.obj"
//     },
//     {
//       "entries": [
//         {
//           "evidence": "Pinned LIBCMT sin.obj defines __CIsin as a distinct external COFF function symbol in section 1 at offset 0 (type 0x20, external storage 2), at original VA 0x6463D0. Its observed first 20 bytes store x87 ST(0) to stack, call the relocated __checkTOS_withFB helper, call section offset 0x1D, restore ESP and return. This distinguishes the entry from public _sin at offset 0x14 only; no C prototype, complete ABI or function extent is inferred. Parent relocations and section byte/reference qualification remain unknown.",
//           "name": "__CIsin",
//           "offset": 0
//         },
//         {
//           "evidence": "Pinned LIBCMT member sin.obj has the unique external function entry _sin at section 1 offset 0x14, matching original direct-call target 0x6463E4 from section start 0x6463D0. The whole member contribution matches the pinned image outside its recorded relocations; VC6 math.h declares double __cdecl sin(double). This identifies the entry only; no function extent is implied.",
//           "name": "_sin",
//           "offset": 20
//         }
//       ],
//       "evidence": "Pinned VC6-era multithreaded LIBCMT contribution: the whole ordinary code section corresponds to this original image range outside relocation operands. Section membership is dependency provenance only, not a callable identity, original body boundary, or per-symbol extent. Original archive-member selection, complete relocation-target closure, final-link retention/allocation, original runtime version, and runtime equivalence remain unproved.",
//       "origin": {
//         "address": 6579152,
//         "address_space": "pe:va",
//         "image_sha256": "01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf"
//       },
//       "section": 1,
//       "section_name": ".text",
//       "span": {
//         "end": 6579326,
//         "start": 6579152
//       },
//       "unit": "../build/intel/mt_obj/sin.obj"
//     },
//     {
//       "entries": [
//         {
//           "evidence": "Pinned LIBCMT cos.obj defines __CIcos as a distinct external COFF function symbol in section 1 at offset 0 (type 0x20, external storage 2), at original VA 0x646480. Its observed first 20 bytes store x87 ST(0) to stack, call the relocated __checkTOS_withFB helper, call section offset 0x1D, restore ESP and return. This distinguishes the entry from public _cos at offset 0x14 only; no C prototype, complete ABI or function extent is inferred. Parent relocations and section byte/reference qualification remain unknown.",
//           "name": "__CIcos",
//           "offset": 0
//         },
//         {
//           "evidence": "Pinned LIBCMT member cos.obj has the unique external function entry _cos at section 1 offset 0x14, matching original direct-call target 0x646494 from section start 0x646480. The whole member contribution matches the pinned image outside its recorded relocations; VC6 math.h declares double __cdecl cos(double). This identifies the entry only; no function extent is implied.",
//           "name": "_cos",
//           "offset": 20
//         }
//       ],
//       "evidence": "Pinned VC6-era multithreaded LIBCMT contribution: the whole ordinary code section corresponds to this original image range outside relocation operands. Section membership is dependency provenance only, not a callable identity, original body boundary, or per-symbol extent. Original archive-member selection, complete relocation-target closure, final-link retention/allocation, original runtime version, and runtime equivalence remain unproved.",
//       "origin": {
//         "address": 6579328,
//         "address_space": "pe:va",
//         "image_sha256": "01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf"
//       },
//       "section": 1,
//       "section_name": ".text",
//       "span": {
//         "end": 6579502,
//         "start": 6579328
//       },
//       "unit": "../build/intel/mt_obj/cos.obj"
//     },
//     {
//       "entries": [
//         {
//           "evidence": "Pinned LIBCMT sqrt.obj defines __CIsqrt as a distinct external COFF function symbol in section 1 at offset 0 (type 0x20, external storage 2), at original VA 0x646530. Its observed first 20 bytes store x87 ST(0) to stack, call the relocated __checkTOS_withFB helper, call section offset 0x1D, restore ESP and return. This distinguishes the entry from public _sqrt at offset 0x14 only; no C prototype, complete ABI or function extent is inferred. Parent relocations and section byte/reference qualification remain unknown.",
//           "name": "__CIsqrt",
//           "offset": 0
//         },
//         {
//           "evidence": "Pinned LIBCMT member sqrt.obj has the unique external function entry _sqrt at section 1 offset 0x14, matching original direct-call target 0x646544 from section start 0x646530. The whole member contribution matches the pinned image outside its recorded relocations; VC6 math.h declares double __cdecl sqrt(double). This identifies the entry only; no function extent is implied.",
//           "name": "_sqrt",
//           "offset": 20
//         }
//       ],
//       "evidence": "Pinned VC6-era multithreaded LIBCMT contribution: the whole ordinary code section corresponds to this original image range outside relocation operands. Section membership is dependency provenance only, not a callable identity, original body boundary, or per-symbol extent. Original archive-member selection, complete relocation-target closure, final-link retention/allocation, original runtime version, and runtime equivalence remain unproved.",
//       "origin": {
//         "address": 6579504,
//         "address_space": "pe:va",
//         "image_sha256": "01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf"
//       },
//       "section": 1,
//       "section_name": ".text",
//       "span": {
//         "end": 6579690,
//         "start": 6579504
//       },
//       "unit": "../build/intel/mt_obj/sqrt.obj"
//     },
//     {
//       "entries": [
//         {
//           "evidence": "Complete pinned archive COFF inventory: external function symbol in ../build/intel/mt_obj/atan.obj section 1; verified native section-relative offset.",
//           "name": "__CIatan",
//           "offset": 0
//         },
//         {
//           "evidence": "Complete pinned archive COFF inventory: external function symbol in ../build/intel/mt_obj/atan.obj section 1; verified native section-relative offset.",
//           "name": "_atan",
//           "offset": 20
//         }
//       ],
//       "evidence": "Pinned VC6-era multithreaded LIBCMT contribution: the whole ordinary code section corresponds to this original image range outside relocation operands. Section membership is dependency provenance only, not a callable identity, original body boundary, or per-symbol extent. Original archive-member selection, complete relocation-target closure, final-link retention/allocation, original runtime version, and runtime equivalence remain unproved.",
//       "origin": {
//         "address": 6579792,
//         "address_space": "pe:va",
//         "image_sha256": "01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf"
//       },
//       "section": 1,
//       "section_name": ".text",
//       "span": {
//         "end": 6579951,
//         "start": 6579792
//       },
//       "unit": "../build/intel/mt_obj/atan.obj"
//     },
//     {
//       "entries": [
//         {
//           "evidence": "Complete pinned archive COFF inventory: external function symbol in ../build/intel/mt_obj/pow.obj section 1; verified native section-relative offset.",
//           "name": "__CIpow",
//           "offset": 0
//         },
//         {
//           "evidence": "Complete pinned archive COFF inventory: external function symbol in ../build/intel/mt_obj/pow.obj section 1; verified native section-relative offset.",
//           "name": "_pow",
//           "offset": 25
//         }
//       ],
//       "evidence": "Pinned VC6-era multithreaded LIBCMT contribution: the whole ordinary code section corresponds to this original image range outside relocation operands. Section membership is dependency provenance only, not a callable identity, original body boundary, or per-symbol extent. Original archive-member selection, complete relocation-target closure, final-link retention/allocation, original runtime version, and runtime equivalence remain unproved.",
//       "origin": {
//         "address": 6580864,
//         "address_space": "pe:va",
//         "image_sha256": "01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf"
//       },
//       "section": 1,
//       "section_name": ".text",
//       "span": {
//         "end": 6581405,
//         "start": 6580864
//       },
//       "unit": "../build/intel/mt_obj/pow.obj"
//     },
//     {
//       "entries": [
//         {
//           "evidence": "Complete unique external function inventory of the pinned COFF section; entry only.",
//           "name": "__except_handler3",
//           "offset": 8
//         },
//         {
//           "evidence": "Complete unique external function inventory of the pinned COFF section; entry only.",
//           "name": "__seh_longjmp_unwind@4",
//           "offset": 197
//         }
//       ],
//       "evidence": "Pinned VC6-era multithreaded LIBCMT contribution: the whole ordinary code section corresponds to this original image range outside relocation operands. Section membership is dependency provenance only, not a callable identity, original body boundary, or per-symbol extent. Original archive-member selection, complete relocation-target closure, final-link retention/allocation, original runtime version, and runtime equivalence remain unproved.",
//       "origin": {
//         "address": 6581744,
//         "address_space": "pe:va",
//         "image_sha256": "01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf"
//       },
//       "section": 1,
//       "section_name": ".text",
//       "span": {
//         "end": 6581968,
//         "start": 6581744
//       },
//       "unit": "build/intel/mt_obj/exsup3.obj"
//     },
//     {
//       "entries": [
//         {
//           "evidence": "Complete pinned archive COFF inventory: external function symbol in ../build/intel/mt_obj/acos.obj section 1; verified native section-relative offset.",
//           "name": "__CIacos",
//           "offset": 0
//         },
//         {
//           "evidence": "Complete pinned archive COFF inventory: external function symbol in ../build/intel/mt_obj/acos.obj section 1; verified native section-relative offset.",
//           "name": "_acos",
//           "offset": 20
//         }
//       ],
//       "evidence": "Pinned VC6-era multithreaded LIBCMT contribution: the whole ordinary code section corresponds to this original image range outside relocation operands. Section membership is dependency provenance only, not a callable identity, original body boundary, or per-symbol extent. Original archive-member selection, complete relocation-target closure, final-link retention/allocation, original runtime version, and runtime equivalence remain unproved.",
//       "origin": {
//         "address": 6585008,
//         "address_space": "pe:va",
//         "image_sha256": "01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf"
//       },
//       "section": 1,
//       "section_name": ".text",
//       "span": {
//         "end": 6585211,
//         "start": 6585008
//       },
//       "unit": "../build/intel/mt_obj/acos.obj"
//     },
//     {
//       "entries": [
//         {
//           "evidence": "Complete unique external function inventory of the pinned COFF section; entry only.",
//           "name": "__CallSettingFrame@12",
//           "offset": 0
//         },
//         {
//           "evidence": "Complete unique external function inventory of the pinned COFF section; entry only.",
//           "name": "__NLG_Return",
//           "offset": 39
//         }
//       ],
//       "evidence": "Pinned VC6-era multithreaded LIBCMT contribution: the whole ordinary code section corresponds to this original image range outside relocation operands. Section membership is dependency provenance only, not a callable identity, original body boundary, or per-symbol extent. Original archive-member selection, complete relocation-target closure, final-link retention/allocation, original runtime version, and runtime equivalence remain unproved.",
//       "origin": {
//         "address": 6590736,
//         "address_space": "pe:va",
//         "image_sha256": "01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf"
//       },
//       "section": 1,
//       "section_name": ".text",
//       "span": {
//         "end": 6590812,
//         "start": 6590736
//       },
//       "unit": "build/intel/mt_obj/lowhelpr.obj"
//     },
//     {
//       "entries": [
//         {
//           "evidence": "Complete unique external function inventory of the pinned COFF section; entry only.",
//           "name": "__trandisp1",
//           "offset": 0
//         },
//         {
//           "evidence": "Complete unique external function inventory of the pinned COFF section; entry only.",
//           "name": "__trandisp2",
//           "offset": 103
//         },
//         {
//           "evidence": "Complete unique external function inventory of the pinned COFF section; entry only.",
//           "name": "__rttospopde",
//           "offset": 243
//         },
//         {
//           "evidence": "Complete unique external function inventory of the pinned COFF section; entry only.",
//           "name": "__rttospop",
//           "offset": 248
//         },
//         {
//           "evidence": "Complete unique external function inventory of the pinned COFF section; entry only.",
//           "name": "__rtnospop",
//           "offset": 250
//         },
//         {
//           "evidence": "Complete unique external function inventory of the pinned COFF section; entry only.",
//           "name": "__rttosnpop",
//           "offset": 252
//         },
//         {
//           "evidence": "Complete unique external function inventory of the pinned COFF section; entry only.",
//           "name": "__rtnospopde",
//           "offset": 253
//         },
//         {
//           "evidence": "Complete unique external function inventory of the pinned COFF section; entry only.",
//           "name": "__rtzeropop",
//           "offset": 260
//         },
//         {
//           "evidence": "Complete unique external function inventory of the pinned COFF section; entry only.",
//           "name": "__rtzeronpop",
//           "offset": 262
//         },
//         {
//           "evidence": "Complete unique external function inventory of the pinned COFF section; entry only.",
//           "name": "__rtonepop",
//           "offset": 267
//         },
//         {
//           "evidence": "Complete unique external function inventory of the pinned COFF section; entry only.",
//           "name": "__rtonenpop",
//           "offset": 269
//         },
//         {
//           "evidence": "Complete unique external function inventory of the pinned COFF section; entry only.",
//           "name": "__tosnan1",
//           "offset": 274
//         },
//         {
//           "evidence": "Complete unique external function inventory of the pinned COFF section; entry only.",
//           "name": "__nosnan2",
//           "offset": 317
//         },
//         {
//           "evidence": "Complete unique external function inventory of the pinned COFF section; entry only.",
//           "name": "__tosnan2",
//           "offset": 319
//         },
//         {
//           "evidence": "Complete unique external function inventory of the pinned COFF section; entry only.",
//           "name": "__nan2",
//           "offset": 359
//         },
//         {
//           "evidence": "Complete unique external function inventory of the pinned COFF section; entry only.",
//           "name": "__rtindfpop",
//           "offset": 422
//         },
//         {
//           "evidence": "Complete unique external function inventory of the pinned COFF section; entry only.",
//           "name": "__rtindfnpop",
//           "offset": 424
//         },
//         {
//           "evidence": "Complete unique external function inventory of the pinned COFF section; entry only.",
//           "name": "__rttosnpopde",
//           "offset": 441
//         },
//         {
//           "evidence": "Complete unique external function inventory of the pinned COFF section; entry only.",
//           "name": "__rtchsifneg",
//           "offset": 451
//         }
//       ],
//       "evidence": "Pinned VC6-era multithreaded LIBCMT contribution: the whole ordinary code section corresponds to this original image range outside relocation operands. Section membership is dependency provenance only, not a callable identity, original body boundary, or per-symbol extent. Original archive-member selection, complete relocation-target closure, final-link retention/allocation, original runtime version, and runtime equivalence remain unproved.",
//       "origin": {
//         "address": 6596112,
//         "address_space": "pe:va",
//         "image_sha256": "01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf"
//       },
//       "section": 1,
//       "section_name": ".text",
//       "span": {
//         "end": 6596570,
//         "start": 6596112
//       },
//       "unit": "../build/intel/mt_obj/87disp.obj"
//     },
//     {
//       "entries": [
//         {
//           "evidence": "Complete pinned archive COFF inventory: external function symbol in ../build/intel/mt_obj/common.obj section 1; verified native section-relative offset.",
//           "name": "__twoToTOS",
//           "offset": 0
//         },
//         {
//           "evidence": "Complete pinned archive COFF inventory: external function symbol in ../build/intel/mt_obj/common.obj section 1; verified native section-relative offset.",
//           "name": "__load_CW",
//           "offset": 21
//         },
//         {
//           "evidence": "Complete pinned archive COFF inventory: external function symbol in ../build/intel/mt_obj/common.obj section 1; verified native section-relative offset.",
//           "name": "__convertTOStoQNaN",
//           "offset": 44
//         },
//         {
//           "evidence": "Complete pinned archive COFF inventory: external function symbol in ../build/intel/mt_obj/common.obj section 1; verified native section-relative offset.",
//           "name": "__fload_withFB",
//           "offset": 69
//         },
//         {
//           "evidence": "Complete pinned archive COFF inventory: external function symbol in ../build/intel/mt_obj/common.obj section 1; verified native section-relative offset.",
//           "name": "__checkTOS_withFB",
//           "offset": 136
//         },
//         {
//           "evidence": "Complete pinned archive COFF inventory: external function symbol in ../build/intel/mt_obj/common.obj section 1; verified native section-relative offset.",
//           "name": "__fast_exit",
//           "offset": 158
//         },
//         {
//           "evidence": "Complete pinned archive COFF inventory: external function symbol in ../build/intel/mt_obj/common.obj section 1; verified native section-relative offset.",
//           "name": "__math_exit",
//           "offset": 171
//         },
//         {
//           "evidence": "Complete pinned archive COFF inventory: external function symbol in ../build/intel/mt_obj/common.obj section 1; verified native section-relative offset.",
//           "name": "__check_overflow_exit",
//           "offset": 213
//         },
//         {
//           "evidence": "Complete pinned archive COFF inventory: external function symbol in ../build/intel/mt_obj/common.obj section 1; verified native section-relative offset.",
//           "name": "__check_range_exit",
//           "offset": 233
//         }
//       ],
//       "evidence": "Pinned VC6-era multithreaded LIBCMT contribution: the whole ordinary code section corresponds to this original image range outside relocation operands. Section membership is dependency provenance only, not a callable identity, original body boundary, or per-symbol extent. Original archive-member selection, complete relocation-target closure, final-link retention/allocation, original runtime version, and runtime equivalence remain unproved.",
//       "origin": {
//         "address": 6596576,
//         "address_space": "pe:va",
//         "image_sha256": "01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf"
//       },
//       "section": 1,
//       "section_name": ".text",
//       "span": {
//         "end": 6596972,
//         "start": 6596576
//       },
//       "unit": "../build/intel/mt_obj/common.obj"
//     },
//     {
//       "entries": [
//         {
//           "evidence": "Unique defined external function symbol in the pinned complete genexcep.obj contribution; no independent function extent is inferred.",
//           "name": "__startTwoArgErrorHandling",
//           "offset": 0
//         },
//         {
//           "evidence": "Unique defined external function symbol in the same pinned complete genexcep.obj contribution; no independent function extent is inferred.",
//           "name": "__startOneArgErrorHandling",
//           "offset": 23
//         }
//       ],
//       "evidence": "Pinned VC6-era multithreaded LIBCMT contribution: the whole ordinary code section corresponds to this original image range outside relocation operands. Section membership is dependency provenance only, not a callable identity, original body boundary, or per-symbol extent. Original archive-member selection, complete relocation-target closure, final-link retention/allocation, original runtime version, and runtime equivalence remain unproved. The __87except relocation is resolved through an existing source binding; that reference does not establish complete relocation closure or original selection.",
//       "origin": {
//         "address": 6596976,
//         "address_space": "pe:va",
//         "image_sha256": "01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf"
//       },
//       "section": 1,
//       "section_name": ".text",
//       "span": {
//         "end": 6597059,
//         "start": 6596976
//       },
//       "unit": "../build/intel/mt_obj/genexcep.obj"
//     },
//     {
//       "entries": [
//         {
//           "evidence": "Complete unique external function inventory of the pinned COFF section; entry only.",
//           "name": "__fFEXP",
//           "offset": 17
//         },
//         {
//           "evidence": "Complete unique external function inventory of the pinned COFF section; entry only.",
//           "name": "__rtinfpopse",
//           "offset": 120
//         },
//         {
//           "evidence": "Complete unique external function inventory of the pinned COFF section; entry only.",
//           "name": "__rtinfnpopse",
//           "offset": 122
//         },
//         {
//           "evidence": "Complete unique external function inventory of the pinned COFF section; entry only.",
//           "name": "__fFLN",
//           "offset": 138
//         },
//         {
//           "evidence": "Complete unique external function inventory of the pinned COFF section; entry only.",
//           "name": "__rtinfpop",
//           "offset": 319
//         },
//         {
//           "evidence": "Complete unique external function inventory of the pinned COFF section; entry only.",
//           "name": "__rtinfnpop",
//           "offset": 321
//         },
//         {
//           "evidence": "Complete unique external function inventory of the pinned COFF section; entry only.",
//           "name": "__ffexpm1",
//           "offset": 350
//         }
//       ],
//       "evidence": "Pinned VC6-era multithreaded LIBCMT contribution: the whole ordinary code section corresponds to this original image range outside relocation operands. Section membership is dependency provenance only, not a callable identity, original body boundary, or per-symbol extent. Original archive-member selection, complete relocation-target closure, final-link retention/allocation, original runtime version, and runtime equivalence remain unproved.",
//       "origin": {
//         "address": 6599264,
//         "address_space": "pe:va",
//         "image_sha256": "01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf"
//       },
//       "section": 1,
//       "section_name": ".text",
//       "span": {
//         "end": 6599783,
//         "start": 6599264
//       },
//       "unit": "../build/intel/mt_obj/87tran.obj"
//     },
//     {
//       "entries": [
//         {
//           "evidence": "Complete unique external function inventory of the pinned COFF section; entry only.",
//           "name": "_fdiv_main_routine",
//           "offset": 0
//         },
//         {
//           "evidence": "Complete unique external function inventory of the pinned COFF section; entry only.",
//           "name": "__adj_fdiv_r",
//           "offset": 279
//         },
//         {
//           "evidence": "Complete unique external function inventory of the pinned COFF section; entry only.",
//           "name": "__fdivp_sti_st",
//           "offset": 1462
//         },
//         {
//           "evidence": "Complete unique external function inventory of the pinned COFF section; entry only.",
//           "name": "__fdivrp_sti_st",
//           "offset": 1481
//         },
//         {
//           "evidence": "Complete unique external function inventory of the pinned COFF section; entry only.",
//           "name": "__adj_fdiv_m32",
//           "offset": 1500
//         },
//         {
//           "evidence": "Complete unique external function inventory of the pinned COFF section; entry only.",
//           "name": "__adj_fdiv_m64",
//           "offset": 1576
//         },
//         {
//           "evidence": "Complete unique external function inventory of the pinned COFF section; entry only.",
//           "name": "__adj_fdiv_m16i",
//           "offset": 1652
//         },
//         {
//           "evidence": "Complete unique external function inventory of the pinned COFF section; entry only.",
//           "name": "__adj_fdiv_m32i",
//           "offset": 1704
//         },
//         {
//           "evidence": "Complete unique external function inventory of the pinned COFF section; entry only.",
//           "name": "__adj_fdivr_m32",
//           "offset": 1756
//         },
//         {
//           "evidence": "Complete unique external function inventory of the pinned COFF section; entry only.",
//           "name": "__adj_fdivr_m64",
//           "offset": 1832
//         },
//         {
//           "evidence": "Complete unique external function inventory of the pinned COFF section; entry only.",
//           "name": "__adj_fdivr_m16i",
//           "offset": 1908
//         },
//         {
//           "evidence": "Complete unique external function inventory of the pinned COFF section; entry only.",
//           "name": "__adj_fdivr_m32i",
//           "offset": 1960
//         },
//         {
//           "evidence": "Complete unique external function inventory of the pinned COFF section; entry only.",
//           "name": "__safe_fdiv",
//           "offset": 2012
//         },
//         {
//           "evidence": "Complete unique external function inventory of the pinned COFF section; entry only.",
//           "name": "__safe_fdivr",
//           "offset": 2033
//         },
//         {
//           "evidence": "Complete unique external function inventory of the pinned COFF section; entry only.",
//           "name": "__fprem_common",
//           "offset": 2054
//         },
//         {
//           "evidence": "Complete unique external function inventory of the pinned COFF section; entry only.",
//           "name": "__adj_fprem",
//           "offset": 2572
//         },
//         {
//           "evidence": "Complete unique external function inventory of the pinned COFF section; entry only.",
//           "name": "__fprem1_common",
//           "offset": 2750
//         },
//         {
//           "evidence": "Complete unique external function inventory of the pinned COFF section; entry only.",
//           "name": "__adj_fprem1",
//           "offset": 3268
//         },
//         {
//           "evidence": "Complete unique external function inventory of the pinned COFF section; entry only.",
//           "name": "__safe_fprem",
//           "offset": 3449
//         },
//         {
//           "evidence": "Complete unique external function inventory of the pinned COFF section; entry only.",
//           "name": "__safe_fprem1",
//           "offset": 3455
//         },
//         {
//           "evidence": "Complete unique external function inventory of the pinned COFF section; entry only.",
//           "name": "__adj_fpatan",
//           "offset": 3461
//         },
//         {
//           "evidence": "Complete unique external function inventory of the pinned COFF section; entry only.",
//           "name": "__adj_fptan",
//           "offset": 3464
//         }
//       ],
//       "evidence": "Pinned VC6-era multithreaded LIBCMT contribution: the whole ordinary code section corresponds to this original image range outside relocation operands. Section membership is dependency provenance only, not a callable identity, original body boundary, or per-symbol extent. Original archive-member selection, complete relocation-target closure, final-link retention/allocation, original runtime version, and runtime equivalence remain unproved.",
//       "origin": {
//         "address": 6610368,
//         "address_space": "pe:va",
//         "image_sha256": "01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf"
//       },
//       "section": 1,
//       "section_name": ".text",
//       "span": {
//         "end": 6613835,
//         "start": 6610368
//       },
//       "unit": "../build/intel/mt_obj/adj_fdiv.obj"
//     },
//     {
//       "entries": [
//         {
//           "evidence": "The pinned archive member defines exactly the two named external function symbols at section offset zero. The independently bounded whole contribution and complete physical symbol inventory must verify before these same-address aliases can resolve scoped references; no separate function extent or linked selection is inferred.",
//           "name": "__strcmpi",
//           "offset": 0
//         },
//         {
//           "evidence": "The pinned archive member defines exactly the two named external function symbols at section offset zero. The independently bounded whole contribution and complete physical symbol inventory must verify before these same-address aliases can resolve scoped references; no separate function extent or linked selection is inferred.",
//           "name": "__stricmp",
//           "offset": 0
//         }
//       ],
//       "evidence": "Pinned VC6-era multithreaded LIBCMT contribution: the whole ordinary code section corresponds to this original image range outside relocation operands. Section membership is dependency provenance only, not a callable identity, original body boundary, or per-symbol extent. Original archive-member selection, complete relocation-target closure, final-link retention/allocation, original runtime version, and runtime equivalence remain unproved.",
//       "origin": {
//         "address": 6618400,
//         "address_space": "pe:va",
//         "image_sha256": "01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf"
//       },
//       "section": 1,
//       "section_name": ".text",
//       "span": {
//         "end": 6618608,
//         "start": 6618400
//       },
//       "unit": "build/intel/mt_obj/stricmp.obj"
//     },
//     {
//       "entries": [
//         {
//           "evidence": "The unique external function symbol _strcpy is at section-relative offset 0 in the complete pinned strcat.obj contribution; preserve the historical 16-byte binding as an unresolved independent-extent interpretation.",
//           "name": "_strcpy",
//           "offset": 0
//         },
//         {
//           "evidence": "The unique external function symbol _strcat is at section-relative offset 16 in the complete pinned strcat.obj contribution. The original entry scans the destination terminator before copying the source; no independent function extent is inferred.",
//           "name": "_strcat",
//           "offset": 16
//         }
//       ],
//       "evidence": "Pinned LIBCMT archive member strcat.obj has one complete 240-byte ordinary executable contribution, identical to original 0x00645460-0x00645550 with no COFF relocations or original HIGHLOW sites. Its two external function symbols identify entries, not independent extents; strcpy shares downstream code. Archive selection, linked allocation and runtime equivalence remain unproved.",
//       "origin": {
//         "address": 6575200,
//         "address_space": "pe:va",
//         "image_sha256": "01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf"
//       },
//       "section": 1,
//       "section_name": ".text",
//       "span": {
//         "end": 6575440,
//         "start": 6575200
//       },
//       "unit": "build/intel/mt_obj/strcat.obj"
//     },
//     {
//       "comdat_selection": 1,
//       "evidence": "Pinned LIBCMT thread.obj section 3 is a root NODUPLICATES COMDAT (flags 0x60101020, selection 1, parent 0), with private function __threadstart@4 at offset 0, storage class 3. Its complete 147-byte contribution corresponds to original 0x00646FD4-0x00647067 in all 99 non-relocation bytes and 12 relocation fields. Original __beginthread pushes 0x00646FD4 at 0x00646F81 as the start-routine argument to independently identified KERNEL32.dll!CreateThread at 0x00646F95. Ghidra independently bounds the primary span 0x00646FD4-0x00647048 (116 bytes); scope-table-referenced EH blocks 0x00647048-0x0064705C (20 bytes) and 0x0064705C-0x00647067 (11 bytes) have no separate function extents. This binds a physical contribution, without a callable/public entry or 147-byte function binding. Associated section-4 scope data, the __amsg_exit provider, original archive selection/final-link retention and allocation, remaining TLS/import/EH obligations, and runtime equivalence remain unproved.",
//       "origin": {
//         "address": 6582228,
//         "address_space": "pe:va",
//         "image_sha256": "01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf"
//       },
//       "section": 3,
//       "section_name": ".text",
//       "span": {
//         "end": 6582375,
//         "start": 6582228
//       },
//       "unit": "build/intel/mt_obj/thread.obj"
//     },
//     {
//       "entries": [
//         {
//           "evidence": "The unique defined external function symbol _memcpy in the pinned archive is at offset 0 in this member. This is a size-free contribution entry, not an independent function extent.",
//           "name": "_memcpy",
//           "offset": 0
//         }
//       ],
//       "evidence": "Pinned LIBCMT memcpy.obj section 1 is a complete 821-byte ordinary executable contribution corresponding to original 0x00645930-0x00645C65, including local tables and discontiguous code. All non-relocation bytes and 46 local DIR32 references agree with original HIGHLOW sites. IDA 9.4 records this complete interval; Ghidra 12.1.2 instead records 21 body ranges totaling 664 bytes with the same entry and final end. This disagreement does not establish an 821-byte function extent. The entry is a scoped dependency reference target only; original archive provider selection, final-link retention/allocation and runtime equivalence remain unproved.",
//       "origin": {
//         "address": 6576432,
//         "address_space": "pe:va",
//         "image_sha256": "01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf"
//       },
//       "section": 1,
//       "section_name": ".text",
//       "span": {
//         "end": 6577253,
//         "start": 6576432
//       },
//       "unit": "build/intel/mt_obj/memcpy.obj"
//     },
//     {
//       "entries": [
//         {
//           "evidence": "The selected archive has one defined external _memmove function, at offset 0 of this member section. Size-free contribution entry only, not an independent function extent or original debug name.",
//           "name": "_memmove",
//           "offset": 0
//         }
//       ],
//       "evidence": "Pinned LIBCMT memmove.obj section 1 is a complete 821-byte ordinary executable contribution corresponding to original 0x006474E0-0x00647815, including local tables and discontiguous code. All non-relocation bytes and 46 local DIR32 references agree with original HIGHLOW sites. IDA 9.4 names the entry _memcpy_0 and records the complete interval; Ghidra 12.1.2 names FUN_006474e0 and records 21 ranges totaling 664 bytes with the same entry and final end. This disagreement does not establish an 821-byte function extent or original debug identity. The entry is a scoped dependency reference target only; original archive provider selection, final-link retention/allocation and runtime equivalence remain unproved.",
//       "origin": {
//         "address": 6583520,
//         "address_space": "pe:va",
//         "image_sha256": "01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf"
//       },
//       "section": 1,
//       "section_name": ".text",
//       "span": {
//         "end": 6584341,
//         "start": 6583520
//       },
//       "unit": "build/intel/mt_obj/memmove.obj"
//     }
//   ],
//   "component": {
//     "component_id": "vc6-runtime",
//     "delivery": "toolchain",
//     "evidence": [
//       "Compiler distribution used by recovery/environment; select the pinned LIBCMT.LIB artifact, not a modern CRT replacement.",
//       "Original ledger cleanup 0x5D4990 calls 0x644EF2. The bounded function has the multithreaded lock/unlock and small-block-heap structure represented by this member.",
//       "External source-family evidence in the local compiler distribution: CRT/SRC/HEAPINIT.C sha256 88aa6fcff88895f414bb53c021a318445edce60d5f2e53d66cecba2b182718d2, CRT/SRC/SBHEAP.C sha256 d8a4e6d6daa1548c193bb650b3b646e2e36d428a7cbaf33eb1ec2eec0b07837a, and CRT/SRC/WINHEAP.H sha256 439381d001d3aad0dbcad0dd9f88628df4ea9fb2cc6044226b1c306068c6639b. These identify the heap/global model; they are not proof that recompiling those files reproduces the selected archive. Proprietary source stays external."
//     ],
//     "ownership": "runtime",
//     "version": null
//   },
//   "data_sections": [
//     {
//       "evidence": "Pinned LIBCMT intrncvt.obj section 1 is the complete 0x30-byte .data section; its bytes equal image 0x006A6928-0x006A6958 and have no base relocations. Static COFF symbol anchors are _DoubleFormat at offset 0 and _FloatFormat at offset 0x18. This binds the complete section only; it asserts no per-symbol type or extent.",
//       "origin": {
//         "address": 6973736,
//         "address_space": "pe:va",
//         "image_sha256": "01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf"
//       },
//       "section": 1,
//       "section_name": ".data",
//       "span": {
//         "end": 6973784,
//         "start": 6973736
//       },
//       "symbols": [
//         {
//           "name": "_DoubleFormat",
//           "offset": 0,
//           "storage": 3
//         },
//         {
//           "name": "_FloatFormat",
//           "offset": 24,
//           "storage": 3
//         }
//       ],
//       "unit": "../build/intel/mt_obj/intrncvt.obj"
//     },
//     {
//       "evidence": "Base inferred from complete same-member DIR32 reference evidence: 2 references each give original operand minus COFF symbol offset and encoded addend = 0x006a5db0; every site has a matching original HIGHLOW. The complete archive section is raw-file-backed and byte-identical at that original span, with no data-section relocations or PE base relocations. This establishes startup section bytes, not runtime value immutability or original link selection.",
//       "origin": {
//         "address": 6970800,
//         "address_space": "pe:va",
//         "image_sha256": "01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf"
//       },
//       "section": 2,
//       "section_name": ".data",
//       "span": {
//         "end": 6970804,
//         "start": 6970800
//       },
//       "symbols": [
//         {
//           "name": "_NAME_",
//           "offset": 0,
//           "storage": 3
//         }
//       ],
//       "unit": "../build/intel/mt_obj/sin.obj"
//     },
//     {
//       "evidence": "Base inferred from complete same-member DIR32 reference evidence: 2 references each give original operand minus COFF symbol offset and encoded addend = 0x006a5dc0; every site has a matching original HIGHLOW. The complete archive section is raw-file-backed and byte-identical at that original span, with no data-section relocations or PE base relocations. This establishes startup section bytes, not runtime value immutability or original link selection.",
//       "origin": {
//         "address": 6970816,
//         "address_space": "pe:va",
//         "image_sha256": "01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf"
//       },
//       "section": 2,
//       "section_name": ".data",
//       "span": {
//         "end": 6970820,
//         "start": 6970816
//       },
//       "symbols": [
//         {
//           "name": "_NAME_",
//           "offset": 0,
//           "storage": 3
//         }
//       ],
//       "unit": "../build/intel/mt_obj/cos.obj"
//     },
//     {
//       "evidence": "Base inferred from complete same-member DIR32 reference evidence: 2 references each give original operand minus COFF symbol offset and encoded addend = 0x006a5dd0; every site has a matching original HIGHLOW. The complete archive section is raw-file-backed and byte-identical at that original span, with no data-section relocations or PE base relocations. This establishes startup section bytes, not runtime value immutability or original link selection.",
//       "origin": {
//         "address": 6970832,
//         "address_space": "pe:va",
//         "image_sha256": "01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf"
//       },
//       "section": 2,
//       "section_name": ".data",
//       "span": {
//         "end": 6970840,
//         "start": 6970832
//       },
//       "symbols": [
//         {
//           "name": "_NAME_",
//           "offset": 0,
//           "storage": 3
//         }
//       ],
//       "unit": "../build/intel/mt_obj/sqrt.obj"
//     },
//     {
//       "evidence": "Base inferred from complete same-member DIR32 reference evidence: 2 references each give original operand minus COFF symbol offset and encoded addend = 0x006a5de0; every site has a matching original HIGHLOW. The complete archive section is raw-file-backed and byte-identical at that original span, with no data-section relocations or PE base relocations. This establishes startup section bytes, not runtime value immutability or original link selection.",
//       "origin": {
//         "address": 6970848,
//         "address_space": "pe:va",
//         "image_sha256": "01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf"
//       },
//       "section": 2,
//       "section_name": ".data",
//       "span": {
//         "end": 6970856,
//         "start": 6970848
//       },
//       "symbols": [
//         {
//           "name": "_NAME_",
//           "offset": 0,
//           "storage": 3
//         }
//       ],
//       "unit": "../build/intel/mt_obj/atan.obj"
//     },
//     {
//       "evidence": "Base inferred from complete same-member DIR32 reference evidence: 3 references each give original operand minus COFF symbol offset and encoded addend = 0x006a5df0; every site has a matching original HIGHLOW. The complete archive section is raw-file-backed and byte-identical at that original span, with no data-section relocations or PE base relocations. This establishes startup section bytes, not runtime value immutability or original link selection.",
//       "origin": {
//         "address": 6970864,
//         "address_space": "pe:va",
//         "image_sha256": "01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf"
//       },
//       "section": 2,
//       "section_name": ".data",
//       "span": {
//         "end": 6970876,
//         "start": 6970864
//       },
//       "symbols": [
//         {
//           "name": "POW_name",
//           "offset": 8,
//           "storage": 3
//         },
//         {
//           "name": "__half",
//           "offset": 0,
//           "storage": 2
//         }
//       ],
//       "unit": "../build/intel/mt_obj/pow.obj"
//     },
//     {
//       "evidence": "Base inferred from complete same-member DIR32 reference evidence: 7 references each give original operand minus COFF symbol offset and encoded addend = 0x00671190; every site has a matching original HIGHLOW. The complete archive section is raw-file-backed and byte-identical at that original span, with no data-section relocations or PE base relocations. This establishes startup section bytes, not runtime value immutability or original link selection.",
//       "origin": {
//         "address": 6754704,
//         "address_space": "pe:va",
//         "image_sha256": "01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf"
//       },
//       "section": 3,
//       "section_name": ".rdata",
//       "span": {
//         "end": 6754772,
//         "start": 6754704
//       },
//       "symbols": [
//         {
//           "name": "__pi_by_2_to_61",
//           "offset": 10,
//           "storage": 2
//         },
//         {
//           "name": "_infinity",
//           "offset": 52,
//           "storage": 3
//         },
//         {
//           "name": "__DEFAULT_CW_in_mem",
//           "offset": 8,
//           "storage": 2
//         },
//         {
//           "name": "IeeeAdjU",
//           "offset": 44,
//           "storage": 3
//         },
//         {
//           "name": "DblMin",
//           "offset": 28,
//           "storage": 3
//         },
//         {
//           "name": "_zero",
//           "offset": 60,
//           "storage": 3
//         },
//         {
//           "name": "One",
//           "offset": 0,
//           "storage": 3
//         },
//         {
//           "name": "DblMax",
//           "offset": 20,
//           "storage": 3
//         },
//         {
//           "name": "IeeeAdjO",
//           "offset": 36,
//           "storage": 3
//         }
//       ],
//       "unit": "../build/intel/mt_obj/common.obj"
//     },
//     {
//       "evidence": "Unique external storage-2 provider in complete pinned archive record inventory; every eligible bound-code DIR32 reference to this section derives 0x006a64d0 after subtracting provider symbol offset and encoded addend, with matching original HIGHLOW. Complete initialized section is raw-file-backed and byte-identical at that span, with no data-section relocations or PE base relocations. Data location only; original final-link selection and runtime value remain unknown.",
//       "origin": {
//         "address": 6972624,
//         "address_space": "pe:va",
//         "image_sha256": "01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf"
//       },
//       "section": 2,
//       "section_name": ".data",
//       "span": {
//         "end": 6972668,
//         "start": 6972624
//       },
//       "symbols": [
//         {
//           "name": "XAMtoTagTab",
//           "offset": 28,
//           "storage": 3
//         },
//         {
//           "name": "One",
//           "offset": 20,
//           "storage": 3
//         },
//         {
//           "name": "__indefinite",
//           "offset": 0,
//           "storage": 2
//         },
//         {
//           "name": "__piby2",
//           "offset": 10,
//           "storage": 2
//         }
//       ],
//       "unit": "../build/intel/mt_obj/87disp.obj"
//     },
//     {
//       "evidence": "The SEH scope table that ??_M 0x006456E4 pushes at +6 (push 0x00671058, DIR32 to $T16509 in the same member): one 12-byte record {-1, filter, handler} whose relocated cells read its __finally handler $L16504 (code offset 104) at 0x0064574C, inside the code section placed by the bound function entry. Placement and bytes only; unwind behaviour remains unknown.",
//       "origin": {
//         "address": 6754392,
//         "address_space": "pe:va",
//         "image_sha256": "01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf"
//       },
//       "section": 2,
//       "section_name": ".rdata",
//       "span": {
//         "end": 6754404,
//         "start": 6754392
//       },
//       "symbols": [
//         {
//           "name": "$T16509",
//           "offset": 0,
//           "storage": 3
//         }
//       ],
//       "unit": "build/intel/mt_obj/ehvecdtr.obj"
//     },
//     {
//       "evidence": "The SEH scope table that ?__ArrayUnwind 0x00645764 pushes at +6 (push 0x00671068, DIR32 to $T16522 in the same member): one 12-byte record {-1, filter, handler} whose relocated cells read its filter $L16517 (offset 60) at 0x006457A0 and handler $L16518 (offset 70) at 0x006457AA, inside the code section placed by the bound function entry. Placement and bytes only; unwind behaviour remains unknown.",
//       "origin": {
//         "address": 6754408,
//         "address_space": "pe:va",
//         "image_sha256": "01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf"
//       },
//       "section": 4,
//       "section_name": ".rdata",
//       "span": {
//         "end": 6754420,
//         "start": 6754408
//       },
//       "symbols": [
//         {
//           "name": "$T16522",
//           "offset": 0,
//           "storage": 3
//         }
//       ],
//       "unit": "build/intel/mt_obj/ehvecdtr.obj"
//     },
//     {
//       "evidence": "The SEH scope table that ??_L 0x006457C2 pushes at +6 (push 0x00671078, DIR32 to $T267 in the same member): one 12-byte record {-1, filter, handler} whose relocated cells read its __finally handler $L262 (code offset 106) at 0x0064582C, inside the code section placed by the bound function entry. Placement and bytes only; unwind behaviour remains unknown.",
//       "origin": {
//         "address": 6754424,
//         "address_space": "pe:va",
//         "image_sha256": "01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf"
//       },
//       "section": 2,
//       "section_name": ".rdata",
//       "span": {
//         "end": 6754436,
//         "start": 6754424
//       },
//       "symbols": [
//         {
//           "name": "$T267",
//           "offset": 0,
//           "storage": 3
//         }
//       ],
//       "unit": "build/intel/mt_obj/ehvecctr.obj"
//     },
//     {
//       "evidence": "The SEH scope table that ??_N 0x00645F8E pushes at +6 (push 0x00671088, DIR32 to $T270 in the same member): one 12-byte record {-1, filter, handler} whose relocated cells read its __finally handler $L265 (code offset 106) at 0x00645FF8, inside the code section placed by the bound function entry. Placement and bytes only; unwind behaviour remains unknown.",
//       "origin": {
//         "address": 6754440,
//         "address_space": "pe:va",
//         "image_sha256": "01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf"
//       },
//       "section": 2,
//       "section_name": ".rdata",
//       "span": {
//         "end": 6754452,
//         "start": 6754440
//       },
//       "symbols": [
//         {
//           "name": "$T270",
//           "offset": 0,
//           "storage": 3
//         }
//       ],
//       "unit": "build/intel/mt_obj/ehveccvb.obj"
//     },
//     {
//       "evidence": "Both DIR32 operands to __NLG_Destination in the exsup.obj code section (offsets 208 and 217, original section 0x00645224) read 0x006A5D80; the whole 16-byte compiled exsup.obj .data section equals the original span.",
//       "origin": {
//         "address": 6970752,
//         "address_space": "pe:va",
//         "image_sha256": "01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf"
//       },
//       "section": 2,
//       "section_name": ".data",
//       "span": {
//         "end": 6970768,
//         "start": 6970752
//       },
//       "symbols": [
//         {
//           "name": "__NLG_Destination",
//           "offset": 0,
//           "storage": 2
//         }
//       ],
//       "unit": "build/intel/mt_obj/exsup.obj"
//     }
//   ],
//   "data_starts": [
//     {
//       "evidence": "Current pinned archive actual provider and all-member external definition inventory are unique; separately source-bounded original CRT instruction witnesses identify this original data START without using scored STRICMP operands.",
//       "kind": "bss",
//       "offset": 0,
//       "origin": {
//         "address": 10225012,
//         "address_space": "pe:va",
//         "image_sha256": "01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf"
//       },
//       "section": 1,
//       "section_name": ".bss",
//       "section_size": 32,
//       "symbol": "___lc_handle",
//       "unit": "build/intel/mt_obj/nlsdata2.obj"
//     },
//     {
//       "common_size": 4,
//       "evidence": "Current pinned archive actual provider and all-member external definition inventory are unique; separately source-bounded original CRT instruction witnesses identify this original data START without using scored STRICMP operands.",
//       "kind": "common",
//       "origin": {
//         "address": 10228132,
//         "address_space": "pe:va",
//         "image_sha256": "01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf"
//       },
//       "symbol": "___setlc_active",
//       "unit": "build/intel/mt_obj/setlocal.obj"
//     },
//     {
//       "common_size": 4,
//       "evidence": "Current pinned archive actual provider and all-member external definition inventory are unique; separately source-bounded original CRT instruction witnesses identify this original data START without using scored STRICMP operands.",
//       "kind": "common",
//       "origin": {
//         "address": 10228136,
//         "address_space": "pe:va",
//         "image_sha256": "01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf"
//       },
//       "symbol": "___unguarded_readlc_active",
//       "unit": "build/intel/mt_obj/setlocal.obj"
//     },
//     {
//       "evidence": "Complete pinned archive inventory: fpinit.obj is the unique ordinary provider of external ___fastflag, offset 0 of its 8-byte .bss section 2. The six DIR32 operands for ___fastflag in the bound sin.obj, cos.obj and sqrt.obj contributions (0x006463D0+0x3C/+0x91, 0x00646480+0x3C/+0x91, 0x00646530+0x40/+0x9D; COFF addend 0) all read 0x009C04F0 in the pinned image. This identifies the data START only; no extent, content or lifetime is asserted.",
//       "kind": "bss",
//       "offset": 0,
//       "origin": {
//         "address": 10224880,
//         "address_space": "pe:va",
//         "image_sha256": "01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf"
//       },
//       "section": 2,
//       "section_name": ".bss",
//       "section_size": 8,
//       "symbol": "___fastflag",
//       "unit": "../build/intel/mt_obj/fpinit.obj"
//     }
//   ],
//   "kind": "toolchain_component",
//   "license_evidence": "Proprietary Microsoft runtime supplied by the local compiler distribution. The archive stays external and is not redistributed here; redistribution rights have not been established.",
//   "schema_version": 1,
//   "image": {
//     "sha256": "01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf",
//     "address_space": "pe:va"
//   },
//   "bindings": [
//     {"evidence": "Original direct call from 0x5D4990 and original control-flow terminal returns at 0x644F20/0x644F39; library symbol identifies the member, not the original boundary. Lock/heap function and import identities are declared separately; CRT heap storage still needs independent proof.", "origin": "0x00644EF2", "spans": ["0x00644EF2-0x00644F3A"], "symbol": "_free", "unit": "build/intel/mt_obj/free.obj"},
//     {"evidence": "Original _free call at 0x644EFD, recursive critical-section initialization and terminal RET at 0x647D64 independently bound this entry; archive mlock.obj supplies its name interpretation. Lock-table storage and allocation/error callees remain separate obligations.", "origin": "0x00647D04", "spans": ["0x00647D04-0x00647D65"], "symbol": "__lock", "unit": "build/intel/mt_obj/mlock.obj"},
//     {"evidence": "Original _free calls at 0x644F17 and 0x644F23 and terminal RET at 0x647D79; the body selects a lock-table entry and calls LeaveCriticalSection. The shared lock-table object still needs independent storage proof.", "origin": "0x00647D65", "spans": ["0x00647D65-0x00647D7A"], "symbol": "__unlock", "unit": "build/intel/mt_obj/mlock.obj"},
//     {"evidence": "Original startup call at 0x646CF6; HeapCreate result is stored at 0x9C11C4, then the direct call at 0x647D9A initializes the small-block heap. Failure destroys the created handle. The original branch graph terminates at RET 0x647DB1 or 0x647DB5, without a local indirect jump; these bound the body independently of the archive. Common heap-handle storage is a separate obligation.", "origin": "0x00647D7A", "spans": ["0x00647D7A-0x00647DB6"], "symbol": "__heap_init", "unit": "build/intel/mt_obj/heapinit.obj"},
//     {"evidence": "Original direct call at 0x647D9A; HeapAlloc receives the heap handle and 0x140 bytes, and the result establishes the list/scan pointers, zero deferred pointer/count and capacity 16. Failure RET 0x647DD2 and success RET 0x647DF3 bound the original branch graph. The local source HEADER type explains 16 records of 0x14 bytes; global allocations and lifetime remain separate proof obligations.", "origin": "0x00647DB6", "spans": ["0x00647DB6-0x00647DF4"], "symbol": "___sbh_heap_init", "unit": "build/intel/mt_obj/sbheap.obj"},
//     {"evidence": "Original _free call at 0x644F03; original traversal advances header records by 0x14, tests the 0x100000 range and returns at 0x647E1E. Header-list storage/count bindings remain separate obligations.", "origin": "0x00647DF4", "spans": ["0x00647DF4-0x00647E1F"], "symbol": "___sbh_find_block", "unit": "build/intel/mt_obj/sbheap.obj"},
//     {"evidence": "Original _free call at 0x644F10; the reachable original branch graph converges on the epilogue ending in RET at 0x648149. Archive sbheap.obj supplies the name interpretation, not that extent. Deferred/list/heap storage and memmove remain separate verification work.", "origin": "0x00647E1F", "spans": ["0x00647E1F-0x0064814A"], "symbol": "___sbh_free_block", "unit": "build/intel/mt_obj/sbheap.obj"},
//     {"evidence": "Original calls at 0x646F07, 0x6470FA and 0x6471A3 enter this small-block allocation routine. Its prologue at 0x64814A follows the free-block RET at 0x648149; its branch graph converges on the epilogue ending in RET at 0x648452. The next independent region-allocation prologue is at 0x648453. The unique pinned sbheap.obj member defines this symbol at offset zero in its 777-byte code section; all non-relocation bytes agree with this independently bounded image interval. SBHEAP.C supplies the heap ownership/type interpretation. Nine COFF relocation records remain reference obligations, including the header-list/count/scan/defer and deferred-group-index storage; masked correspondence does not prove original archive selection or final-link/runtime equivalence.", "origin": "0x0064814A", "spans": ["0x0064814A-0x00648453"], "symbol": "___sbh_alloc_block", "unit": "build/intel/mt_obj/sbheap.obj"},
//     {"evidence": "Original small-block allocation calls this entry at 0x648216. Its distinct prologue begins at 0x648453 and its terminal RET at 0x648503 precedes the independent group-allocation prologue. The unique pinned sbheap.obj symbol starts at offset zero in a 177-byte code section whose non-relocation bytes agree with this original interval. SBHEAP.C supplies the region-allocation interpretation. Heap/import/storage targets, original archive selection and final-link/runtime equivalence remain separate obligations; this records bounded dependency ownership, not application recovery or a matching claim.", "origin": "0x00648453", "spans": ["0x00648453-0x00648504"], "symbol": "___sbh_alloc_new_region", "unit": "build/intel/mt_obj/sbheap.obj"},
//     {"evidence": "Original small-block allocation calls this entry at 0x648225. Its distinct prologue begins at 0x648504 and its terminal RET at 0x6485FE precedes the independent resize prologue. The unique pinned sbheap.obj symbol starts at offset zero in a 251-byte code section whose non-relocation bytes agree with this original interval. SBHEAP.C supplies the group-allocation interpretation. Relocation targets, original archive selection and final-link/runtime equivalence remain separate obligations; this records bounded dependency ownership, not application recovery or a matching claim.", "origin": "0x00648504", "spans": ["0x00648504-0x006485FF"], "symbol": "___sbh_alloc_new_group", "unit": "build/intel/mt_obj/sbheap.obj"},
//     {"evidence": "Original heap reallocation calls this entry at 0x647192. Its distinct prologue begins at 0x6485FF and its branch graph ends in RET at 0x6488F4 before a new independent prologue at 0x6488F5. The unique pinned sbheap.obj symbol starts at offset zero in a 758-byte code section with no relocations; every byte agrees with this independently bounded original interval. SBHEAP.C supplies the small-block resize interpretation. Original archive selection, final-link retention and runtime equivalence remain unproved; complete member-byte correspondence is not whole dependency or game acceptance.", "origin": "0x006485FF", "spans": ["0x006485FF-0x006488F5"], "symbol": "___sbh_resize_block", "unit": "build/intel/mt_obj/sbheap.obj"},
//     {"evidence": "The compiler-generated EH thunk for ??0Flic@@QAE@XZ at 0x0066332B loads funcinfo 0x67FFB0 into eax and jumps here; every C++ function with unwind state reaches this entry the same way. The 54-byte body matches trnsctrl.obj's member bytes with one relocation (funcinfo dispatch); terminal RET at 0x0064500B bounds it. Archive member supplies the name; try-level iteration and unwind semantics remain unproved.", "origin": "0x00644FD6", "spans": ["0x00644FD6-0x0064500C"], "symbol": "___CxxFrameHandler", "unit": "build/intel/mt_obj/trnsctrl.obj"},
//     {"evidence": "Original direct call from ?close@Flic@@QAEXXZ 0x00629DF0, its only call target. The 49-byte body checks the stream mode flag (0x40), locks through 0x00647C37, calls __fclose_lk at 0x006455C9 and unlocks; terminal RET at 0x006455C8. Archive fclose.obj member bytes match with relocation slots only.", "origin": "0x00645598", "spans": ["0x00645598-0x006455C9"], "symbol": "_fclose", "unit": "build/intel/mt_obj/fclose.obj"},
//     {"evidence": "Original calls from decode_fli_copy 0x0062AB80 (twice), ?decode_frame@Flic@@QAEHHH@Z 0x0062A070 and the byte-run decoder family. The 47-byte body locks through 0x00647C37 then tail-calls __fread_lk; terminal RET at 0x006461A6. Archive fread.obj member bytes match with relocation slots only.", "origin": "0x00646178", "spans": ["0x00646178-0x006461A7"], "symbol": "_fread", "unit": "build/intel/mt_obj/fread.obj"},
//     {"evidence": "Original calls from rewind 0x0062A280, UNK2 0x0062A210, decode_frame 0x0062A070, decode_fli_copy 0x0062AB80 and the byte-run decoder family. The 44-byte framed body locks through 0x00647C37, tail-calls __fseek_lk at 0x0064735C and unlocks; terminal RET at 0x0064735B. Archive fseek.obj member bytes match with relocation slots only.", "origin": "0x00647330", "spans": ["0x00647330-0x0064735C"], "symbol": "_fseek", "unit": "build/intel/mt_obj/fseek.obj"},
//     {"evidence": "Original calls from UNK3 0x0062A2C0, decode_byte_run 0x0062A500 and five more flic-family sites (the dispatcher at 0x0062B670 among them). The 11-byte body is the cdq/xor/sub magnitude idiom plus ret; archive abs.obj member bytes match byte-exactly with no relocations.", "origin": "0x00644F3A", "spans": ["0x00644F3A-0x00644F45"], "symbol": "_abs", "unit": "build/intel/mt_obj/abs.obj"},
//     {"evidence": "Original calls from UNK3 0x0062A2C0 and decode_chunk 0x0062ACD0 (twice each in the recorded call lists). The 34-byte framed body locks through 0x00647C37 and tail-calls __ftell_lk; archive ftell.obj member bytes match with relocation slots only.", "origin": "0x00647920", "spans": ["0x00647920-0x00647942"], "symbol": "_ftell", "unit": "build/intel/mt_obj/ftell.obj"},
//     {"evidence": "Original calls from decode_byte_run 0x0062A500 and decode_byte_run_trans 0x0062AF40 (and the byte-match catalogue's 0x00644F3A-family neighbors). The 88-byte al-fill loop is byte-exact against memset.obj's plain code section - the member is not a COMDAT, so the pinned binding carries the identity the product COMDAT boundary would prove; zero relocations.", "origin": "0x006465F0", "spans": ["0x006465F0-0x00646648"], "symbol": "_memset", "unit": "build/intel/mt_obj/memset.obj"},
//     {"evidence": "Original calls from Midi::set_fname 0x004C7D80-family and the wider string-using families. The 123-byte scan loop is byte-exact against strlen.obj's plain code section with no relocations.", "origin": "0x006453E0", "spans": ["0x006453E0-0x0064545B"], "symbol": "_strlen", "unit": "build/intel/mt_obj/strlen.obj"},
//     {"evidence": "Faction diplomacy calls the two-character-pointer comparator at this original entry. Independent original control flow returns at6456A2 or6456A9, with the last reachable loop-back at6456E2;6456E3 is unreachable alignment and6456E4 begins the next independent EH prologue. The pinned archive member defines _strcmp at section offset0; its complete132-byte code section equals this original interval with no relocations. This identifies the runtime dependency, not an application recovery or a full-link/game acceptance claim.", "origin": "0x00645660", "spans": ["0x00645660-0x006456E4"], "symbol": "_strcmp", "unit": "build/intel/mt_obj/strcmp.obj"},
//     {"evidence": "Original calls from Midi::set_fname and the file-naming families. VC6 emits _strcpy and _strcat in one strcat.obj section at values 0x0/0x10; strcpy's 16 bytes are byte-exact at 0x00645460 with no relocations, bounded by _strcat's value.", "origin": "0x00645460", "spans": ["0x00645460-0x00645470"], "symbol": "_strcpy", "unit": "build/intel/mt_obj/strcat.obj"},
//     {"evidence": "Global operator delete: 11-byte tail-jump to free with the free slot at offset 5 relocated. Non-relocation bytes match the image at 0x0064557F; operator new follows immediately at 0x0064558A, bounding the extent.", "origin": "0x0064557F", "spans": ["0x0064557F-0x0064558A"], "symbol": "??3@YAXPAX@Z", "unit": "build/intel/mt_obj/delete.obj"},
//     {"evidence": "Global operator new: 14-byte body whose malloc call at offset 7 is relocated. Non-relocation bytes match the image at 0x0064558A; the extent ends before the CRT neighbor at 0x00645598.", "origin": "0x0064558A", "spans": ["0x0064558A-0x00645598"], "symbol": "??2@YAPAXI@Z", "unit": "build/intel/mt_obj/new.obj"},
//     {"evidence": "Unique pinned LIBCMT function symbol; original IDA function extent is independently bounded.", "origin": "0x0064D5B9", "spans": ["0x0064D5B9-0x0064D725"], "symbol": "__ld12cvt", "unit": "../build/intel/mt_obj/intrncvt.obj"},
//     {"evidence": "Original seed identity sub_64d725 retained; pinned archive wrapper code and descriptor/callee relocations agree.", "origin": "0x0064D725", "spans": ["0x0064D725-0x0064D73B"], "symbol": "__ld12tod", "unit": "../build/intel/mt_obj/intrncvt.obj"},
//     {"evidence": "Original seed identity sub_64d73b retained; pinned archive wrapper code and descriptor/callee relocations agree.", "origin": "0x0064D73B", "spans": ["0x0064D73B-0x0064D751"], "symbol": "__ld12tof", "unit": "../build/intel/mt_obj/intrncvt.obj"},
//     {"evidence": "Original seed identity sub_64d751 retained; parser and double conversion relocation order agrees.", "origin": "0x0064D751", "spans": ["0x0064D751-0x0064D77E"], "symbol": "__atodbl", "unit": "../build/intel/mt_obj/intrncvt.obj"},
//     {"evidence": "Original seed identity sub_64d77e retained; parser and float conversion relocation order agrees.", "origin": "0x0064D77E", "spans": ["0x0064D77E-0x0064D7AB"], "symbol": "__atoflt", "unit": "../build/intel/mt_obj/intrncvt.obj"},
//     {"evidence": "Pinned body instructions end with RET at 0x0064F9C4. At 0x0064F587, bounded EAX 0..11 indexes a 12-DWORD switch table at 0x0064F9C5-0x0064F9F5; archive .text section 1 has $L679 at offset 0x4A1 and twelve corresponding DIR32 label relocations in offsets 0x4A1..0x4D0. The mapped physical span deliberately includes 1185 code bytes plus this 48-byte associated table. The next region starts at 0x0064F9F5 with a distinct frame prologue.", "origin": "0x0064F524", "spans": ["0x0064F524-0x0064F9F5"], "symbol": "___strgtold12", "unit": "../build/intel/mt_obj/strgtold.obj"},
//     {"evidence": "Original runtime identity and full FILE span 0x006456E4-0x00645764; this pinned LIBCMT member owns the decorated EH vector destructor iterator and its original target at 0x00645764 is __ArrayUnwind. This records dependency ownership only; original final-link selection, complete relocation closure, and runtime/unwind equivalence remain unknown.", "origin": "0x006456E4", "spans": ["0x006456E4-0x00645764"], "symbol": "??_M@YGXPAXIHP6EX0@Z@Z", "unit": "build/intel/mt_obj/ehvecdtr.obj"},
//     {"evidence": "Original runtime identity and full FILE span 0x006457C2-0x00645844; this pinned LIBCMT member owns the decorated EH vector constructor iterator. The original Wave_Device typed member array reaches this helper. This records dependency ownership only; original final-link selection and runtime/unwind equivalence remain unknown.", "origin": "0x006457C2", "spans": ["0x006457C2-0x00645844"], "symbol": "??_L@YGXPAXIHP6EX0@Z1@Z", "unit": "build/intel/mt_obj/ehvecctr.obj"},
//     {"evidence": "Pinned IDA entry/extent 0x6458a0..0x6458c7 and original terminal/branch instructions independently bound this runtime entry. The unique physical LIBCMT member supplies the symbol interpretation; its complete function section agrees with this interval. This binds dependency correspondence only; original final-link selection and runtime equivalence remain separate obligations.", "origin": "0x006458A0", "spans": ["0x006458A0-0x006458C7"], "symbol": "_strrchr", "unit": "build/intel/mt_obj/strrchr.obj"},
//     {"evidence": "Pinned IDA entry/extent 0x6458c8..0x6458ef and original terminal/branch instructions independently bound this runtime entry. The unique physical LIBCMT member supplies the symbol interpretation; its complete function section agrees with this interval. This binds dependency correspondence only; original final-link selection and runtime equivalence remain separate obligations.", "origin": "0x006458C8", "spans": ["0x006458C8-0x006458EF"], "symbol": "__ftol", "unit": "../build/intel/mt_obj/ftol.obj"},
//     {"evidence": "Pinned IDA entry/extent 0x6458f0..0x645928 and original terminal/branch instructions independently bound this runtime entry. The unique physical LIBCMT member supplies the symbol interpretation; its complete function section agrees with this interval. This binds dependency correspondence only; original final-link selection and runtime equivalence remain separate obligations.", "origin": "0x006458F0", "spans": ["0x006458F0-0x00645928"], "symbol": "_strncmp", "unit": "build/intel/mt_obj/strncmp.obj"},
//     {"evidence": "Pinned IDA entry/extent 0x645c70..0x645d1c and original terminal/branch instructions independently bound this runtime entry. The unique physical LIBCMT member supplies the symbol interpretation; its complete function section agrees with this interval. This binds dependency correspondence only; original final-link selection and runtime equivalence remain separate obligations.", "origin": "0x00645C70", "spans": ["0x00645C70-0x00645D1C"], "symbol": "_memcmp", "unit": "build/intel/mt_obj/memcmp.obj"},
//     {"evidence": "Pinned IDA entry/extent 0x645e90..0x645f8e and original terminal/branch instructions independently bound this runtime entry. The unique physical LIBCMT member supplies the symbol interpretation; its complete function section agrees with this interval. This binds dependency correspondence only; original final-link selection and runtime equivalence remain separate obligations.", "origin": "0x00645E90", "spans": ["0x00645E90-0x00645F8E"], "symbol": "_strncpy", "unit": "build/intel/mt_obj/strncpy.obj"},
//     {"evidence": "Pinned IDA entry/extent 0x6473f0..0x647495 and original terminal/branch instructions independently bound this runtime entry. The unique physical LIBCMT member supplies the symbol interpretation; its complete function section agrees with this interval. This binds dependency correspondence only; original final-link selection and runtime equivalence remain separate obligations.", "origin": "0x006473F0", "spans": ["0x006473F0-0x00647495"], "symbol": "_memchr", "unit": "build/intel/mt_obj/memchr.obj"},
//     {"evidence": "Pinned IDA entry/extent 0x6494a6..0x6494d1 and original terminal/branch instructions independently bound this runtime entry. The unique physical LIBCMT member supplies the symbol interpretation; its complete function section agrees with this interval. The original call operand targets the separately bound _free entry at0x644EF2. This binds dependency correspondence only; original final-link selection and runtime equivalence remain separate obligations.", "origin": "0x006494A6", "spans": ["0x006494A6-0x006494D1"], "symbol": "__freebuf", "unit": "build/intel/mt_obj/_freebuf.obj"},
//     {"evidence": "Pinned IDA entry/extent 0x64c8b3..0x64c8c5 and original terminal/branch instructions independently bound this runtime entry. The unique physical LIBCMT member supplies the symbol interpretation; its complete function section agrees with this interval. This binds dependency correspondence only; original final-link selection and runtime equivalence remain separate obligations.", "origin": "0x0064C8B3", "spans": ["0x0064C8B3-0x0064C8C5"], "symbol": "__frnd", "unit": "../build/intel/mt_obj/frnd.obj"},
//     {"evidence": "Pinned Ghidra entry/extent 0x647C66..0x647C89 and original decoded terminal instructions independently bound this entry; original direct call 0x6497A9 selects it. Pinned LIBCMT _file.obj supplies the __lock_file2 interpretation. Its only references resolve to the existing __lock entry and EnterCriticalSection import. This binds dependency correspondence, not original FILE storage, whole runtime behavior or final-link selection.", "origin": "0x00647C66", "spans": ["0x00647C66-0x00647C89"], "symbol": "__lock_file2", "unit": "build/intel/mt_obj/_file.obj"},
//     {"evidence": "Pinned Ghidra entry/extent 0x647CB8..0x647CDB and original decoded terminal instructions independently bound this entry; original direct call 0x6497C1 selects it. Pinned LIBCMT _file.obj supplies the __unlock_file2 interpretation. Its only references resolve to the existing __unlock entry and LeaveCriticalSection import. This binds dependency correspondence, not original FILE storage, whole runtime behavior or final-link selection.", "origin": "0x00647CB8", "spans": ["0x00647CB8-0x00647CDB"], "symbol": "__unlock_file2", "unit": "build/intel/mt_obj/_file.obj"},
//     {"evidence": "Pinned Ghidra extent 0x64F09C..0x64F09F and decoded XOR EAX,EAX;RET bound this leaf independently. Original runtime calls at0x64C803 and0x64DBF3 corroborate its default math-error role. The unique pinned LIBCMT matherr.obj function section supplies __matherr with no relocations. This is archive-backed dependency attribution; local C source, original final-link provider selection and runtime equivalence are not established.", "origin": "0x0064F09C", "spans": ["0x0064F09C-0x0064F09F"], "symbol": "__matherr", "unit": "../build/intel/mt_obj/matherr.obj"},
//     {"evidence": "Pinned Ghidra extent 0x64CA1D..0x64CA2B and complete decoded frame/FNSTSW/LEAVE/RET bound this entry independently; original direct call0x64C3DD targets it. Unique pinned LIBCMT fpctrl.obj section2 supplies __statfp with no relocations. This is archive-backed dependency attribution, not local C-source recovery, original final-link selection or runtime equivalence.", "origin": "0x0064CA1D", "spans": ["0x0064CA1D-0x0064CA2B"], "symbol": "__statfp", "unit": "../build/intel/mt_obj/fpctrl.obj"},
//     {"evidence": "Pinned Ghidra extent 0x64CA2B..0x64CA3A and complete decoded frame/FNSTSW/FNCLEX/LEAVE/RET bound this entry independently; original direct call0x64C4ED targets it. Unique pinned LIBCMT fpctrl.obj section3 supplies __clrfp with no relocations. This is archive-backed dependency attribution, not local C-source recovery, original final-link selection or runtime equivalence.", "origin": "0x0064CA2B", "spans": ["0x0064CA2B-0x0064CA3A"], "symbol": "__clrfp", "unit": "../build/intel/mt_obj/fpctrl.obj"},
//     {"evidence": "Pinned Ghidra extent 0x64CA3A..0x64CA5D and complete decoded frame/FNSTCW/masked control-word update/FLDCW/LEAVE/RET bound this entry independently; original direct calls0x64C824 and0x64DBDD corroborate runtime FP control ownership. Unique pinned LIBCMT fpctrl.obj section4 supplies __ctrlfp with no relocations. This is archive-backed dependency attribution, not local C-source recovery, original final-link selection or runtime equivalence.", "origin": "0x0064CA3A", "spans": ["0x0064CA3A-0x0064CA5D"], "symbol": "__ctrlfp", "unit": "../build/intel/mt_obj/fpctrl.obj"},
//     {"evidence": "Original calls440F43 and51DF93 from the source-owned DiplomacyTranscriptLists[8][8] and MessageWinDeferredBaseMessages[8] initializers enter645F8E. The complete decoded constructor loop includes its borrowed-frame finally helper645FF8..646010: main RET14 at645FF5 does not end the whole function. Finally calls __ArrayUnwind at64600A; terminal RET64600F precedes independent srand entry646010. Unique pinned LIBCMT ehveccvb.obj SHA256 b4530a93f2d6505fb9ebb0146227d79b2f1f5c7bb3eefe4ec25fa9c5513b22cf section1 supplies the decorated virtual-base EH constructor iterator. Generated scope table671088 and exception-handler references remain UNKNOWN; this is not a standalone application helper, source-C recovery, final-link selection or runtime-equivalence claim.", "origin": "0x00645F8E", "spans": ["0x00645F8E-0x00646010"], "symbol": "??_N@YGXPAXIHP6EX0@Z1@Z", "unit": "build/intel/mt_obj/ehveccvb.obj"},
//     {"evidence": "Original calls64575E,64583E and64600A enter645764. The complete native extent645764..6457C2 includes the exception filter funclet6457A0..6457AD between loop and epilogue; terminal RET10 at6457BF precedes independent constructor iterator6457C2. Unique pinned LIBCMT ehvecdtr.obj SHA256 68d1b7904018d3ad112b2ebbe2ad6ccccca8353d7aba29863d02f27e66418dba section3 supplies __ArrayUnwind. Filter call6457A3 targets648CE8; generated scope table671068, exception-handler and filter references remain UNKNOWN. Whole-body attribution is not final-link selection or runtime/unwind-equivalence proof; do not split or omit internal funclets.", "origin": "0x00645764", "spans": ["0x00645764-0x006457C2"], "symbol": "?__ArrayUnwind@@YGXPAXIHP6EX0@Z@Z", "unit": "build/intel/mt_obj/ehvecdtr.obj"},
//     {"evidence": "Original decoded entry644EC6 pushes exit-lock index13, calls the separately bound __lock at644EC8 and returns at644ECE; the independent next entry begins644ECF. Pinned LIBCMT crt0dat.obj SHA256 48be3defdca3560f39e7d593e4dd110cb2977874227eae911a707868f722b961 section14 supplies external __lockexit. External CRT/SRC/CRT0DAT.C SHA256 f4d93616dec8b3ca286bfbef4aaa1d5cb2a53bcc0c2daf9b1cfcb6f77851e2ed corroborates the exit-lock role. Complete bytes and target correspondence do not establish original final-link selection or whole runtime equivalence.", "origin": "0x00644EC6", "spans": ["0x00644EC6-0x00644ECF"], "symbol": "__lockexit", "unit": "build/intel/mt_obj/crt0dat.obj"},
//     {"evidence": "Original decoded entry644ECF pushes exit-lock index13, calls the separately bound __unlock at644ED1 and returns at644ED7; the independent next entry begins644ED8. Pinned LIBCMT crt0dat.obj SHA256 48be3defdca3560f39e7d593e4dd110cb2977874227eae911a707868f722b961 section16 supplies external __unlockexit; external CRT/SRC/CRT0DAT.C corroborates paired exit-lock ownership. Complete bytes and target correspondence do not establish original final-link selection or whole runtime equivalence.", "origin": "0x00644ECF", "spans": ["0x00644ECF-0x00644ED8"], "symbol": "__unlockexit", "unit": "build/intel/mt_obj/crt0dat.obj"},
//     {"evidence": "Original decoded entry644ED8 traverses a half-open pointer range, skips null entries and calls non-null entries at644EE9; its back edge644EEE reaches644EDD and terminal RET644EF1 precedes the independently mapped _free entry644EF2. Pinned LIBCMT crt0dat.obj SHA256 48be3defdca3560f39e7d593e4dd110cb2977874227eae911a707868f722b961 section18 supplies static COFF __initterm (storage3), not a public application helper. External CRT/SRC/CRT0DAT.C corroborates initializer/terminator iteration. The member has no relocations; final-link verification of static placement remains unsupported, and original selection and whole runtime equivalence are not established.", "origin": "0x00644ED8", "spans": ["0x00644ED8-0x00644EF2"], "symbol": "__initterm", "unit": "build/intel/mt_obj/crt0dat.obj"},
//     {"evidence": "Pinned IDA/Ghidra extent64D3BF..64D408, complete native decoding with terminal RET and incoming RoundMan call64D4A6 agree with unique full LIBCMT intrncvt.obj section2. Internal early return64D403 is not a separate fragment. Pinned archive correspondence, not local C-source recovery or original final-link selection.", "origin": "0x0064D3BF", "spans": ["0x0064D3BF-0x0064D408"], "symbol": "__ZeroTail", "unit": "../build/intel/mt_obj/intrncvt.obj"},
//     {"evidence": "Pinned IDA/Ghidra extent64D408..64D45E, complete native decoding ending RET and incoming RoundMan call64D4B5 agree with unique full LIBCMT intrncvt.obj section4. Calls64D433/64D44A resolve to separately bound ___addl. Pinned archive correspondence, not local C-source recovery or original final-link selection.", "origin": "0x0064D408", "spans": ["0x0064D408-0x0064D45E"], "symbol": "__IncMan", "unit": "../build/intel/mt_obj/intrncvt.obj"},
//     {"evidence": "Pinned IDA/Ghidra extent64D45E..64D4EA, complete native decoding ending RET and incoming __ld12cvt calls64D63A/64D685 agree with unique full LIBCMT intrncvt.obj section6. Calls64D4A6/64D4B5 resolve to separately bound ZeroTail/IncMan. Pinned archive correspondence, not local C-source recovery or original final-link selection.", "origin": "0x0064D45E", "spans": ["0x0064D45E-0x0064D4EA"], "symbol": "__RoundMan", "unit": "../build/intel/mt_obj/intrncvt.obj"},
//     {"evidence": "Pinned IDA/Ghidra extent64D4EA..64D505, complete native decoding ending RET and incoming __ld12cvt calls64D62E/64D66F agree with unique full LIBCMT intrncvt.obj section7. Pinned archive correspondence, not local C-source recovery or original final-link selection.", "origin": "0x0064D4EA", "spans": ["0x0064D4EA-0x0064D505"], "symbol": "__CopyMan", "unit": "../build/intel/mt_obj/intrncvt.obj"},
//     {"evidence": "Pinned IDA/Ghidra extent64D505..64D511, complete native decoding ending RET and incoming __ld12cvt calls64D618/64D657/64D6AA agree with unique full LIBCMT intrncvt.obj section9. Pinned archive correspondence, not local C-source recovery or original final-link selection.", "origin": "0x0064D505", "spans": ["0x0064D505-0x0064D511"], "symbol": "__FillZeroMan", "unit": "../build/intel/mt_obj/intrncvt.obj"},
//     {"evidence": "Pinned IDA/Ghidra extent64D511..64D52C, complete native decoding with terminal RET and incoming __ld12cvt call64D606 agree with unique full LIBCMT intrncvt.obj section11. Internal early return64D528 is not a separate fragment. Pinned archive correspondence, not local C-source recovery or original final-link selection.", "origin": "0x0064D511", "spans": ["0x0064D511-0x0064D52C"], "symbol": "__IsZeroMan", "unit": "../build/intel/mt_obj/intrncvt.obj"},
//     {"evidence": "Pinned IDA/Ghidra extent64D52C..64D5B9, complete native decoding ending RET and incoming __ld12cvt calls64D679/64D693/64D6BA/64D6DE agree with unique full LIBCMT intrncvt.obj section13. Pinned archive correspondence, not local C-source recovery or original final-link selection.", "origin": "0x0064D52C", "spans": ["0x0064D52C-0x0064D5B9"], "symbol": "__ShrMan", "unit": "../build/intel/mt_obj/intrncvt.obj"},
//     {"evidence": "Pinned IDA/Ghidra extent64F383..64F3A4, complete native decoding ending RET and incoming IncMan/add_12/ld12mul calls agree with unique full LIBCMT mantold.obj section1. Pinned archive correspondence, not local C-source recovery or original final-link selection.", "origin": "0x0064F383", "spans": ["0x0064F383-0x0064F3A4"], "symbol": "___addl", "unit": "../build/intel/mt_obj/mantold.obj"},
//     {"evidence": "Pinned IDA/Ghidra extent64F3A4..64F402, complete native decoding ending RET and incoming mtold12 calls64F49D/64F4BE and ld12cvt call64FBF9 agree with unique full LIBCMT mantold.obj section3. Four calls resolve to separately bound ___addl. Pinned archive correspondence, not local C-source recovery or original final-link selection.", "origin": "0x0064F3A4", "spans": ["0x0064F3A4-0x0064F402"], "symbol": "___add_12", "unit": "../build/intel/mt_obj/mantold.obj"},
//     {"evidence": "Pinned IDA/Ghidra extent64F402..64F430, complete native decoding ending RET and incoming mtold12/ld12cvt/ld12mul calls agree with unique full LIBCMT mantold.obj section5. Pinned archive correspondence, not local C-source recovery or original final-link selection.", "origin": "0x0064F402", "spans": ["0x0064F402-0x0064F430"], "symbol": "___shl_12", "unit": "../build/intel/mt_obj/mantold.obj"},
//     {"evidence": "Pinned IDA/Ghidra extent64F430..64F45D, complete native decoding ending RET and incoming ld12cvt call64FBBD and ld12mul call6500CF agree with unique full LIBCMT mantold.obj section7. Pinned archive correspondence, not local C-source recovery or original final-link selection.", "origin": "0x0064F430", "spans": ["0x0064F430-0x0064F45D"], "symbol": "___shr_12", "unit": "../build/intel/mt_obj/mantold.obj"},
//     {"evidence": "Pinned IDA/Ghidra extent64F45D..64F524, complete native decoding ending RET and incoming strgtold12 call64F8EE agree with unique full LIBCMT mantold.obj section9. Calls resolve to separately bound shl_12/add_12. Pinned archive correspondence, not local C-source recovery or original final-link selection.", "origin": "0x0064F45D", "spans": ["0x0064F45D-0x0064F524"], "symbol": "___mtold12", "unit": "../build/intel/mt_obj/mantold.obj"},
//     {"evidence": "Independent IDA and Ghidra original entry/terminal bounds agree; original complete decode and direct call from __itoa to _xtoa close the pair. Pinned LIBCMT xtoa.obj sha256515195b822124c3c7a05b35c07342f926a8e43a5dcf5f3e89e5babf8d86738ca supplies unique section-local symbols and strict byte/reference correspondence, not original archive selection or final-link/runtime proof.", "origin": "0x0064FC88", "spans": ["0x0064FC88-0x0064FCB5"], "symbol": "__itoa", "unit": "build/intel/mt_obj/xtoa.obj"},
//     {"evidence": "Independent IDA and Ghidra original entry/terminal bounds agree; original complete decode and direct call from __itoa to _xtoa close the pair. Pinned LIBCMT xtoa.obj sha256515195b822124c3c7a05b35c07342f926a8e43a5dcf5f3e89e5babf8d86738ca supplies unique section-local symbols and strict byte/reference correspondence, not original archive selection or final-link/runtime proof.", "origin": "0x0064FCB5", "spans": ["0x0064FCB5-0x0064FD11"], "symbol": "_xtoa", "unit": "build/intel/mt_obj/xtoa.obj"},
//     {"evidence": "Independent pinned IDA/Ghidra entry and terminal bounds agree with this selected LIBCMT member and its ATOX.C source family. Preserve unresolved locale/TLS/helper/import references; this binding does not establish complete runtime closure, original archive selection or final-link equivalence.", "origin": "0x00645D1C", "spans": ["0x00645D1C-0x00645DA7"], "symbol": "_atol", "unit": "build/intel/mt_obj/atox.obj"},
//     {"evidence": "Independent pinned IDA/Ghidra entry and terminal bounds agree with this selected LIBCMT member and its ATOX.C source family. Preserve unresolved locale/TLS/helper/import references; this binding does not establish complete runtime closure, original archive selection or final-link equivalence.", "origin": "0x00645DA7", "spans": ["0x00645DA7-0x00645DB2"], "symbol": "_atoi", "unit": "build/intel/mt_obj/atox.obj"},
//     {"evidence": "Independent pinned IDA/Ghidra entry and terminal bounds agree with this selected LIBCMT member and its DOSMAP.C source family. Preserve unresolved locale/TLS/helper/import references; this binding does not establish complete runtime closure, original archive selection or final-link equivalence.", "origin": "0x0064AA36", "spans": ["0x0064AA36-0x0064AA3F"], "symbol": "__errno", "unit": "build/intel/mt_obj/dosmap.obj"},
//     {"evidence": "Independent pinned IDA/Ghidra entry and terminal bounds agree with this selected LIBCMT member and its DOSMAP.C source family. Preserve unresolved locale/TLS/helper/import references; this binding does not establish complete runtime closure, original archive selection or final-link equivalence.", "origin": "0x0064AA3F", "spans": ["0x0064AA3F-0x0064AA48"], "symbol": "___doserrno", "unit": "build/intel/mt_obj/dosmap.obj"},
//     {"evidence": "Independent pinned IDA/Ghidra entry and terminal bounds agree with this selected LIBCMT member and its TIDTABLE.C source family. Preserve unresolved locale/TLS/helper/import references; this binding does not establish complete runtime closure, original archive selection or final-link equivalence.", "origin": "0x006491B0", "spans": ["0x006491B0-0x006491C3"], "symbol": "__initptd", "unit": "build/intel/mt_obj/tidtable.obj"},
//     {"evidence": "Independent pinned IDA/Ghidra entry and terminal bounds agree with this selected LIBCMT member and its TIDTABLE.C source family. Preserve unresolved locale/TLS/helper/import references; this binding does not establish complete runtime closure, original archive selection or final-link equivalence.", "origin": "0x006491C3", "spans": ["0x006491C3-0x0064922A"], "symbol": "__getptd", "unit": "build/intel/mt_obj/tidtable.obj"},
//     {"evidence": "Independent pinned IDA/Ghidra entry and terminal bounds agree with this selected LIBCMT member and its TIDTABLE.C source family. Preserve unresolved locale/TLS/helper/import references; this binding does not establish complete runtime closure, original archive selection or final-link equivalence.", "origin": "0x0064922A", "spans": ["0x0064922A-0x006492CA"], "symbol": "__freeptd", "unit": "build/intel/mt_obj/tidtable.obj"},
//     {"evidence": "Independent IDA original interval 0x00646010..0x0064601D; unique pinned LIBCMT member build/intel/mt_obj/rand.obj, symbol _srand at offset zero in physical section 1 of size 0xD. Native boundary, complete bytes and declared relocation targets agree with the original interval. Archive correspondence only, not original archive selection, final-link retention or runtime closure; existing dependency UNKNOWNs remain obligations.", "origin": "0x00646010", "spans": ["0x00646010-0x0064601D"], "symbol": "_srand", "unit": "build/intel/mt_obj/rand.obj"},
//     {"evidence": "Independent IDA original interval 0x0064601D..0x0064603F; unique pinned LIBCMT member build/intel/mt_obj/rand.obj, symbol _rand at offset zero in physical section 3 of size 0x22. Native boundary, complete bytes and declared relocation targets agree with the original interval. Archive correspondence only, not original archive selection, final-link retention or runtime closure; existing dependency UNKNOWNs remain obligations.", "origin": "0x0064601D", "spans": ["0x0064601D-0x0064603F"], "symbol": "_rand", "unit": "build/intel/mt_obj/rand.obj"},
//     {"evidence": "Independent IDA original interval 0x006474A0..0x006474DE; unique pinned LIBCMT member build/intel/mt_obj/strcspn.obj, symbol _strcspn at offset zero in physical section 1 of size 0x3E. Native boundary, complete bytes and declared relocation targets agree with the original interval. Archive correspondence only, not original archive selection, final-link retention or runtime closure; existing dependency UNKNOWNs remain obligations.", "origin": "0x006474A0", "spans": ["0x006474A0-0x006474DE"], "symbol": "_strcspn", "unit": "build/intel/mt_obj/strcspn.obj"},
//     {"evidence": "Independent IDA original interval 0x00649979..0x006499B7; unique pinned LIBCMT member ../build/intel/mt_obj/cvt.obj, symbol __fassign at offset zero in physical section 8 of size 0x3E. Native boundary, complete bytes and declared relocation targets agree with the original interval. Archive correspondence only, not original archive selection, final-link retention or runtime closure; existing dependency UNKNOWNs remain obligations.", "origin": "0x00649979", "spans": ["0x00649979-0x006499B7"], "symbol": "__fassign", "unit": "../build/intel/mt_obj/cvt.obj"},
//     {"evidence": "Independent IDA original interval 0x00649D60..0x00649D94; unique pinned LIBCMT member build/intel/mt_obj/llmul.obj, symbol __allmul at offset zero in physical section 1 of size 0x34. Native boundary, complete bytes and declared relocation targets agree with the original interval. Archive correspondence only, not original archive selection, final-link retention or runtime closure; existing dependency UNKNOWNs remain obligations.", "origin": "0x00649D60", "spans": ["0x00649D60-0x00649D94"], "symbol": "__allmul", "unit": "build/intel/mt_obj/llmul.obj"},
//     {"evidence": "Independent IDA original interval 0x0064C839..0x0064C861; unique pinned LIBCMT member ../build/intel/mt_obj/fpexcept.obj, symbol __set_errno at offset zero in physical section 37 of size 0x28. Native boundary, complete bytes and declared relocation targets agree with the original interval. Archive correspondence only, not original archive selection, final-link retention or runtime closure; existing dependency UNKNOWNs remain obligations.", "origin": "0x0064C839", "spans": ["0x0064C839-0x0064C861"], "symbol": "__set_errno", "unit": "../build/intel/mt_obj/fpexcept.obj"},
//     {"evidence": "Independent IDA original interval 0x0064C886..0x0064C8B3; unique pinned LIBCMT member ../build/intel/mt_obj/fpexcept.obj, symbol __errcode at offset zero in physical section 41 of size 0x2D. Native boundary, complete bytes and declared relocation targets agree with the original interval. Archive correspondence only, not original archive selection, final-link retention or runtime closure; existing dependency UNKNOWNs remain obligations.", "origin": "0x0064C886", "spans": ["0x0064C886-0x0064C8B3"], "symbol": "__errcode", "unit": "../build/intel/mt_obj/fpexcept.obj"},
//     {"evidence": "Independent IDA original interval 0x0064C8C5..0x0064C8EE; unique pinned LIBCMT member ../build/intel/mt_obj/util.obj, symbol __set_exp at offset zero in physical section 2 of size 0x29. Native boundary, complete bytes and declared relocation targets agree with the original interval. Archive correspondence only, not original archive selection, final-link retention or runtime closure; existing dependency UNKNOWNs remain obligations.", "origin": "0x0064C8C5", "spans": ["0x0064C8C5-0x0064C8EE"], "symbol": "__set_exp", "unit": "../build/intel/mt_obj/util.obj"},
//     {"evidence": "Independent IDA original interval 0x0064C8EE..0x0064C902; unique pinned LIBCMT member ../build/intel/mt_obj/util.obj, symbol __get_exp at offset zero in physical section 3 of size 0x14. Native boundary, complete bytes and declared relocation targets agree with the original interval. Archive correspondence only, not original archive selection, final-link retention or runtime closure; existing dependency UNKNOWNs remain obligations.", "origin": "0x0064C8EE", "spans": ["0x0064C8EE-0x0064C902"], "symbol": "__get_exp", "unit": "../build/intel/mt_obj/util.obj"},
//     {"evidence": "Independent IDA original interval 0x0064C902..0x0064C95C; unique pinned LIBCMT member ../build/intel/mt_obj/util.obj, symbol __sptype at offset zero in physical section 8 of size 0x5A. Native boundary, complete bytes and declared relocation targets agree with the original interval. Archive correspondence only, not original archive selection, final-link retention or runtime closure; existing dependency UNKNOWNs remain obligations.", "origin": "0x0064C902", "spans": ["0x0064C902-0x0064C95C"], "symbol": "__sptype", "unit": "../build/intel/mt_obj/util.obj"},
//     {"evidence": "Independent IDA original interval 0x0064D87E..0x0064D934; unique pinned LIBCMT member ../build/intel/mt_obj/cfout.obj, symbol ___dtold at offset zero in physical section 2 of size 0xB6. Native boundary, complete bytes and declared relocation targets agree with the original interval. Archive correspondence only, not original archive selection, final-link retention or runtime closure; existing dependency UNKNOWNs remain obligations.", "origin": "0x0064D87E", "spans": ["0x0064D87E-0x0064D934"], "symbol": "___dtold", "unit": "../build/intel/mt_obj/cfout.obj"},
//     {"evidence": "Independent IDA original interval 0x0064DB00..0x0064DB3A; unique pinned LIBCMT member build/intel/mt_obj/strpbrk.obj, symbol _strpbrk at offset zero in physical section 1 of size 0x3A. Native boundary, complete bytes and declared relocation targets agree with the original interval. Archive correspondence only, not original archive selection, final-link retention or runtime closure; existing dependency UNKNOWNs remain obligations.", "origin": "0x0064DB00", "spans": ["0x0064DB00-0x0064DB3A"], "symbol": "_strpbrk", "unit": "build/intel/mt_obj/strpbrk.obj"},
//     {"evidence": "Independent IDA original interval 0x0064DCD0..0x0064DD38; unique pinned LIBCMT member build/intel/mt_obj/ulldiv.obj, symbol __aulldiv at offset zero in physical section 1 of size 0x68. Native boundary, complete bytes and declared relocation targets agree with the original interval. Archive correspondence only, not original archive selection, final-link retention or runtime closure; existing dependency UNKNOWNs remain obligations.", "origin": "0x0064DCD0", "spans": ["0x0064DCD0-0x0064DD38"], "symbol": "__aulldiv", "unit": "build/intel/mt_obj/ulldiv.obj"},
//     {"evidence": "Independent IDA original interval 0x0064DD40..0x0064DDB5; unique pinned LIBCMT member build/intel/mt_obj/ullrem.obj, symbol __aullrem at offset zero in physical section 1 of size 0x75. Native boundary, complete bytes and declared relocation targets agree with the original interval. Archive correspondence only, not original archive selection, final-link retention or runtime closure; existing dependency UNKNOWNs remain obligations.", "origin": "0x0064DD40", "spans": ["0x0064DD40-0x0064DDB5"], "symbol": "__aullrem", "unit": "build/intel/mt_obj/ullrem.obj"},
//     {"evidence": "Independent IDA original interval 0x0064FF52..0x00650172; unique pinned LIBCMT member ../build/intel/mt_obj/tenpow.obj, symbol ___ld12mul at offset zero in physical section 1 of size 0x220. Native boundary, complete bytes and declared relocation targets agree with the original interval. Archive correspondence only, not original archive selection, final-link retention or runtime closure; existing dependency UNKNOWNs remain obligations.", "origin": "0x0064FF52", "spans": ["0x0064FF52-0x00650172"], "symbol": "___ld12mul", "unit": "../build/intel/mt_obj/tenpow.obj"},
//     {"evidence": "Pinned original IDA and Ghidra 12.1.2 agree on entry and complete terminal span 0x00649840-0x00649852; original default-precision/controlfp/control87 direct-call closure selects the two control-word conversion leaves. Pinned LIBCMT member build/intel/mt_obj/fp8.obj section 1 is an exclusive function contribution at offset zero with the complete same-length body. Native strict comparison verifies all bytes and direct references with this five-function closure; this is bounded correspondence, not original archive selection, final-link selection, runtime acceptance or application-function recovery.", "origin": "0x00649840", "spans": ["0x00649840-0x00649852"], "symbol": "__setdefaultprecision", "unit": "build/intel/mt_obj/fp8.obj"},
//     {"evidence": "Pinned original IDA and Ghidra 12.1.2 agree on entry and complete terminal span 0x0064D259-0x0064D28E; original default-precision/controlfp/control87 direct-call closure selects the two control-word conversion leaves. Pinned LIBCMT member ../build/intel/mt_obj/ieee87.obj section 3 is an exclusive function contribution at offset zero with the complete same-length body. Native strict comparison verifies all bytes and direct references with this five-function closure; this is bounded correspondence, not original archive selection, final-link selection, runtime acceptance or application-function recovery.", "origin": "0x0064D259", "spans": ["0x0064D259-0x0064D28E"], "symbol": "__control87", "unit": "../build/intel/mt_obj/ieee87.obj"},
//     {"evidence": "Pinned original IDA and Ghidra 12.1.2 agree on entry and complete terminal span 0x0064D28E-0x0064D2A4; original default-precision/controlfp/control87 direct-call closure selects the two control-word conversion leaves. Pinned LIBCMT member ../build/intel/mt_obj/ieee87.obj section 4 is an exclusive function contribution at offset zero with the complete same-length body. Native strict comparison verifies all bytes and direct references with this five-function closure; this is bounded correspondence, not original archive selection, final-link selection, runtime acceptance or application-function recovery.", "origin": "0x0064D28E", "spans": ["0x0064D28E-0x0064D2A4"], "symbol": "__controlfp", "unit": "../build/intel/mt_obj/ieee87.obj"},
//     {"evidence": "Pinned original IDA and Ghidra 12.1.2 agree on entry and complete terminal span 0x0064D2A4-0x0064D336; original default-precision/controlfp/control87 direct-call closure selects the two control-word conversion leaves. Pinned LIBCMT member ../build/intel/mt_obj/ieee87.obj section 8 is an exclusive function contribution at offset zero with the complete same-length body. Native strict comparison verifies all bytes and direct references with this five-function closure; this is bounded correspondence, not original archive selection, final-link selection, runtime acceptance or application-function recovery.", "origin": "0x0064D2A4", "spans": ["0x0064D2A4-0x0064D336"], "symbol": "__abstract_cw", "unit": "../build/intel/mt_obj/ieee87.obj"},
//     {"evidence": "Pinned original IDA and Ghidra 12.1.2 agree on entry and complete terminal span 0x0064D336-0x0064D3BF; original default-precision/controlfp/control87 direct-call closure selects the two control-word conversion leaves. Pinned LIBCMT member ../build/intel/mt_obj/ieee87.obj section 10 is an exclusive function contribution at offset zero with the complete same-length body. Native strict comparison verifies all bytes and direct references with this five-function closure; this is bounded correspondence, not original archive selection, final-link selection, runtime acceptance or application-function recovery.", "origin": "0x0064D336", "spans": ["0x0064D336-0x0064D3BF"], "symbol": "__hw_cw", "unit": "../build/intel/mt_obj/ieee87.obj"},
//     {"evidence": "Pinned IDA and Ghidra12.1.2 independently bound the complete original type-matching helper648BED..648C4A. Original call648AAB enters this body; its call648C13 selects the already bound strcmp645660. Unique pinned LIBCMT frame.obj (SHA2562b87b6fa3f780e75aa5c34ed7a8091416460a13053c1ebff2593df350396c934) physical section5 contains this static symbol at offsetzero, exclusively owning93bytes with one direct-call relocation. Strict boundary, complete bytes and reference-target comparison pass. This is bounded helper correspondence, not original archive selection, full exception-handler closure, final-link/runtime proof or application-function recovery.", "origin": "0x00648BED", "spans": ["0x00648BED-0x00648C4A"], "symbol": "?TypeMatch@@YAHPBU_s_HandlerType@@PBU_s_CatchableType@@PBU_s_ThrowInfo@@@Z", "unit": "build/intel/mt_obj/frame.obj"},
//     {"evidence": "Pinned IDA and Ghidra12.1.2 independently bound the complete pointer-adjustment helper6490E9..64910C. Original calls648F4D,648FEA,649031,64904B select this body. Unique pinned LIBCMT frame.obj (SHA2562b87b6fa3f780e75aa5c34ed7a8091416460a13053c1ebff2593df350396c934) physical section20 contains this static symbol at offsetzero, exclusively owning35bytes without relocations. Strict boundary, complete bytes and reference-target comparison pass. This is bounded helper correspondence, not original archive selection, full exception-handler closure, final-link/runtime proof or application-function recovery.", "origin": "0x006490E9", "spans": ["0x006490E9-0x0064910C"], "symbol": "?AdjustPointer@@YAPAXPAXABUPMD@@@Z", "unit": "build/intel/mt_obj/frame.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 independently bound 0x64EE16-0x64EE49. The unique pinned LIBCMT member build/intel/mt_obj/mbctype.obj (SHA256 74924cfef4395b03a742c0dbcbff475c3ed322e1853cedec84c8e28a48a0874e) defines _CPtoLCID as the sole storage-3 function at offset zero in physical section 7 (.text), exactly 51 bytes with no relocations. Original decoded direct calls from __getSystemCP at 0x64ED43 and 0x64ED7C target this entry. Strict boundary, body bytes and references verify. This records bounded archive correspondence only; it does not prove original archive/member selection, final-link retention or complete runtime equivalence.", "origin": "0x0064EE16", "spans": ["0x0064EE16-0x0064EE49"], "symbol": "_CPtoLCID", "unit": "build/intel/mt_obj/mbctype.obj"},
//     {"evidence": "The original locked wrapper calls the independently bounded lock_file, fwrite_lk and unlock_file entries; catalogue sub_64603F is not application ownership. Unique pinned LIBCMT member build/intel/mt_obj/fwrite.obj section 1 supplies the complete exclusive function body and name interpretation. This is dependency attribution, not application recovery, a matching claim, original archive retention or runtime acceptance.", "origin": "0x0064603F", "spans": ["0x0064603F-0x0064606E"], "symbol": "_fwrite", "unit": "build/intel/mt_obj/fwrite.obj"},
//     {"evidence": "The catalogue's public fwrite label is contradicted by the external source family and wrapper calls. The complete extent includes reachable post-RET blocks through 0x646178. Unique pinned LIBCMT member build/intel/mt_obj/fwrite.obj section 2 supplies the complete exclusive function body and name interpretation. This is dependency attribution, not application recovery, a matching claim, original archive retention or runtime acceptance.", "origin": "0x0064606E", "spans": ["0x0064606E-0x00646178"], "symbol": "__fwrite_lk", "unit": "build/intel/mt_obj/fwrite.obj"},
//     {"evidence": "The original fwrite wrapper calls this ordinary stream-lock entry; _iob storage remains independently unverified. Unique pinned LIBCMT member build/intel/mt_obj/_file.obj section 9 supplies the complete exclusive function body and name interpretation. This is dependency attribution, not application recovery, a matching claim, original archive retention or runtime acceptance.", "origin": "0x00647C37", "spans": ["0x00647C37-0x00647C66"], "symbol": "__lock_file", "unit": "build/intel/mt_obj/_file.obj"},
//     {"evidence": "The original fwrite wrapper calls this paired stream-unlock entry; _iob storage remains independently unverified. Unique pinned LIBCMT member build/intel/mt_obj/_file.obj section 13 supplies the complete exclusive function body and name interpretation. This is dependency attribution, not application recovery, a matching claim, original archive retention or runtime acceptance.", "origin": "0x00647C89", "spans": ["0x00647C89-0x00647CB8"], "symbol": "__unlock_file", "unit": "build/intel/mt_obj/_file.obj"},
//     {"evidence": "The locked flush worker calls flush and commit. This does not bind the public fflush wrapper, for which no original extent is established. Unique pinned LIBCMT member build/intel/mt_obj/fflush.obj section 3 supplies the complete exclusive function body and name interpretation. This is dependency attribution, not application recovery, a matching claim, original archive retention or runtime acceptance.", "origin": "0x006494D1", "spans": ["0x006494D1-0x006494FF"], "symbol": "__fflush_lk", "unit": "build/intel/mt_obj/fflush.obj"},
//     {"evidence": "Original fwrite_lk and fflush_lk call this complete stream flush body, which calls the independently bounded write entry. Unique pinned LIBCMT member build/intel/mt_obj/fflush.obj section 5 supplies the complete exclusive function body and name interpretation. This is dependency attribution, not application recovery, a matching claim, original archive retention or runtime acceptance.", "origin": "0x006494FF", "spans": ["0x006494FF-0x0064955B"], "symbol": "__flush", "unit": "build/intel/mt_obj/fflush.obj"},
//     {"evidence": "IDA independently bounds the nine-byte PUSH 1/CALL flsall/POP/RET wrapper before the separate flsall prologue; Ghidra has no separate row. Identical short wrappers alone do not prove original archive selection. Unique pinned LIBCMT member build/intel/mt_obj/fflush.obj section 7 supplies the complete exclusive function body and name interpretation. This is dependency attribution, not application recovery, a matching claim, original archive retention or runtime acceptance.", "origin": "0x0064955B", "spans": ["0x0064955B-0x00649564"], "symbol": "__flushall", "unit": "build/intel/mt_obj/fflush.obj"},
//     {"evidence": "The independently bounded flushall wrapper calls this complete stream traversal. Stream-table allocation remains unverified. Unique pinned LIBCMT member build/intel/mt_obj/fflush.obj section 9 supplies the complete exclusive function body and name interpretation. This is dependency attribution, not application recovery, a matching claim, original archive retention or runtime acceptance.", "origin": "0x00649564", "spans": ["0x00649564-0x00649608"], "symbol": "_flsall", "unit": "build/intel/mt_obj/fflush.obj"},
//     {"evidence": "Original fwrite_lk calls this complete overflow worker. CRT stream/handle storage and remaining helper targets stay unverified. Unique pinned LIBCMT member build/intel/mt_obj/_flsbuf.obj section 1 supplies the complete exclusive function body and name interpretation. This is dependency attribution, not application recovery, a matching claim, original archive retention or runtime acceptance.", "origin": "0x00649D94", "spans": ["0x00649D94-0x00649EAC"], "symbol": "__flsbuf", "unit": "build/intel/mt_obj/_flsbuf.obj"},
//     {"evidence": "Original flush, fwrite_lk and flsbuf call this complete locked write wrapper; handle-table allocation remains unverified. Unique pinned LIBCMT member build/intel/mt_obj/write.obj section 1 supplies the complete exclusive function body and name interpretation. This is dependency attribution, not application recovery, a matching claim, original archive retention or runtime acceptance.", "origin": "0x00649EAC", "spans": ["0x00649EAC-0x00649F11"], "symbol": "__write", "unit": "build/intel/mt_obj/write.obj"},
//     {"evidence": "The independently bounded write wrapper calls this complete low-level writer. WriteFile and GetLastError are resolved by PE import identity, not literal operand addresses. Unique pinned LIBCMT member build/intel/mt_obj/write.obj section 3 supplies the complete exclusive function body and name interpretation. This is dependency attribution, not application recovery, a matching claim, original archive retention or runtime acceptance.", "origin": "0x00649F11", "spans": ["0x00649F11-0x0064A09C"], "symbol": "__write_lk", "unit": "build/intel/mt_obj/write.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/crt0dat.obj (SHA256 48be3defdca3560f39e7d593e4dd110cb2977874227eae911a707868f722b961), section 2, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __cinit / FUN_00644dd2. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x00644DD2", "spans": ["0x00644DD2-0x00644DFF"], "symbol": "__cinit", "unit": "build/intel/mt_obj/crt0dat.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/crt0dat.obj (SHA256 48be3defdca3560f39e7d593e4dd110cb2977874227eae911a707868f722b961), section 4, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels _exit / FUN_00644dff. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x00644DFF", "spans": ["0x00644DFF-0x00644E10"], "symbol": "_exit", "unit": "build/intel/mt_obj/crt0dat.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/crt0dat.obj (SHA256 48be3defdca3560f39e7d593e4dd110cb2977874227eae911a707868f722b961), section 6, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __exit / __exit. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x00644E10", "spans": ["0x00644E10-0x00644E21"], "symbol": "__exit", "unit": "build/intel/mt_obj/crt0dat.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/trnsctrl.obj (SHA256 f9efd58c6a13efa62b50d2b9a7532bc77d511fc1d629cbf635f4e6cec6916f9c), section 5, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels ?_UnwindNestedFrames@@YGXPAUEHRegistrationNode@@PAUEHExceptionRecord@@@Z / FUN_00644f87. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x00644F87", "spans": ["0x00644F87-0x00644FD6"], "symbol": "?_UnwindNestedFrames@@YGXPAUEHRegistrationNode@@PAUEHExceptionRecord@@@Z", "unit": "build/intel/mt_obj/trnsctrl.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/trnsctrl.obj (SHA256 f9efd58c6a13efa62b50d2b9a7532bc77d511fc1d629cbf635f4e6cec6916f9c), section 9, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels ?_CallCatchBlock2@@YAPAXPAUEHRegistrationNode@@PBU_s_FuncInfo@@PAXHK@Z / FUN_0064500c. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0064500C", "spans": ["0x0064500C-0x00645060"], "symbol": "?_CallCatchBlock2@@YAPAXPAUEHRegistrationNode@@PBU_s_FuncInfo@@PAXHK@Z", "unit": "build/intel/mt_obj/trnsctrl.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/trnsctrl.obj (SHA256 f9efd58c6a13efa62b50d2b9a7532bc77d511fc1d629cbf635f4e6cec6916f9c), section 10, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels ?CatchGuardHandler@@YA?AW4_EXCEPTION_DISPOSITION@@PAUEHExceptionRecord@@PAUCatchGuardRN@@PAX2@Z / FUN_00645060. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x00645060", "spans": ["0x00645060-0x00645085"], "symbol": "?CatchGuardHandler@@YA?AW4_EXCEPTION_DISPOSITION@@PAUEHExceptionRecord@@PAUCatchGuardRN@@PAX2@Z", "unit": "build/intel/mt_obj/trnsctrl.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/trnsctrl.obj (SHA256 f9efd58c6a13efa62b50d2b9a7532bc77d511fc1d629cbf635f4e6cec6916f9c), section 11, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels ?_CallSETranslator@@YAHPAUEHExceptionRecord@@PAUEHRegistrationNode@@PAX2PBU_s_FuncInfo@@H1@Z / FUN_00645085. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x00645085", "spans": ["0x00645085-0x0064513B"], "symbol": "?_CallSETranslator@@YAHPAUEHExceptionRecord@@PAUEHRegistrationNode@@PAX2PBU_s_FuncInfo@@H1@Z", "unit": "build/intel/mt_obj/trnsctrl.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/trnsctrl.obj (SHA256 f9efd58c6a13efa62b50d2b9a7532bc77d511fc1d629cbf635f4e6cec6916f9c), section 13, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels ?_GetRangeOfTrysToCheck@@YAPBU_s_TryBlockMapEntry@@PBU_s_FuncInfo@@HHPAI1@Z / FUN_006451b0. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x006451B0", "spans": ["0x006451B0-0x0064522B"], "symbol": "?_GetRangeOfTrysToCheck@@YAPBU_s_TryBlockMapEntry@@PBU_s_FuncInfo@@HHPAI1@Z", "unit": "build/intel/mt_obj/trnsctrl.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/onexit.obj (SHA256 88f861d4dbeb26e450537c284442e69e1eceaab59588633656f7c3becdfc303c), section 2, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __onexit / FUN_0064531a. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0064531A", "spans": ["0x0064531A-0x00645398"], "symbol": "__onexit", "unit": "build/intel/mt_obj/onexit.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/onexit.obj (SHA256 88f861d4dbeb26e450537c284442e69e1eceaab59588633656f7c3becdfc303c), section 4, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels _atexit / FUN_00645398. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x00645398", "spans": ["0x00645398-0x006453AA"], "symbol": "_atexit", "unit": "build/intel/mt_obj/onexit.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/fclose.obj (SHA256 402d0d62cc3b2c85176676826ec61f0f4b87c11a9190bde109b575839514f895), section 3, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __fclose_lk / __fclose_lk. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x006455C9", "spans": ["0x006455C9-0x00645615"], "symbol": "__fclose_lk", "unit": "build/intel/mt_obj/fclose.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member ../build/intel/mt_obj/fpinit.obj (SHA256 feeea88b943dc112e48e44ebad2cfc6ff610ac1053346f6a7f27a506a0f35982), section 3, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels sub_64584D / FUN_0064584d. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0064584D", "spans": ["0x0064584D-0x00645864"], "symbol": "__fpmath", "unit": "../build/intel/mt_obj/fpinit.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member ../build/intel/mt_obj/fpinit.obj (SHA256 feeea88b943dc112e48e44ebad2cfc6ff610ac1053346f6a7f27a506a0f35982), section 5, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels nullsub_18 / FUN_00645864. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x00645864", "spans": ["0x00645864-0x00645865"], "symbol": "__fpclear", "unit": "../build/intel/mt_obj/fpinit.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member ../build/intel/mt_obj/fpinit.obj (SHA256 feeea88b943dc112e48e44ebad2cfc6ff610ac1053346f6a7f27a506a0f35982), section 7, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __cfltcvt_init_1 / FUN_00645865. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x00645865", "spans": ["0x00645865-0x0064589D"], "symbol": "__cfltcvt_init", "unit": "../build/intel/mt_obj/fpinit.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/toupper.obj (SHA256 fa79d0298553e5e59cf52f65e7a13666dfde4f5df9cb36ececd792e82371f39d), section 3, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels _toupper / FUN_0064628f. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0064628F", "spans": ["0x0064628F-0x006462FE"], "symbol": "_toupper", "unit": "build/intel/mt_obj/toupper.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/toupper.obj (SHA256 fa79d0298553e5e59cf52f65e7a13666dfde4f5df9cb36ececd792e82371f39d), section 5, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels _toupper_0 / FUN_006462fe. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x006462FE", "spans": ["0x006462FE-0x006463CA"], "symbol": "__toupper_lk", "unit": "build/intel/mt_obj/toupper.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/tolower.obj (SHA256 f0ff862df6b236cdb66ea27a28d19289804844e78332695780c1c6b299c974ae), section 3, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels _tolower / FUN_006466ef. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x006466EF", "spans": ["0x006466EF-0x0064675E"], "symbol": "_tolower", "unit": "build/intel/mt_obj/tolower.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/tolower.obj (SHA256 f0ff862df6b236cdb66ea27a28d19289804844e78332695780c1c6b299c974ae), section 5, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels _tolower_0 / FUN_0064675e. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0064675E", "spans": ["0x0064675E-0x00646829"], "symbol": "__tolower_lk", "unit": "build/intel/mt_obj/tolower.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/fgetc.obj (SHA256 e796a81eb4f21101b7bd3de77ac517cd8f5b5f99ec9e26e0545c4db748cc920b), section 1, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels _fgetc / FUN_00646855. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x00646855", "spans": ["0x00646855-0x00646886"], "symbol": "_fgetc", "unit": "build/intel/mt_obj/fgetc.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/fputc.obj (SHA256 5be329c65b5146a5b75625f490980426f009d8d29dc04cb34eba00037d06843e), section 1, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels _fputc / FUN_00646886. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x00646886", "spans": ["0x00646886-0x006468C1"], "symbol": "_fputc", "unit": "build/intel/mt_obj/fputc.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/strstr.obj (SHA256 f9921fa209d823ec461f0a8374c623b4ea082da49aba3d4bef1f2a98c8cc7653), section 1, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels _strstr / _strstr. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x006468D0", "spans": ["0x006468D0-0x00646950"], "symbol": "_strstr", "unit": "build/intel/mt_obj/strstr.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/_ctype.obj (SHA256 3faa12b6e7fea8e294e045d0c28c66cf6d186e1874ac6721e2012515e1387138), section 3, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels _isupper / FUN_0064697a. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0064697A", "spans": ["0x0064697A-0x006469A2"], "symbol": "_isupper", "unit": "build/intel/mt_obj/_ctype.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/_ctype.obj (SHA256 3faa12b6e7fea8e294e045d0c28c66cf6d186e1874ac6721e2012515e1387138), section 7, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels _isdigit / FUN_006469a2. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x006469A2", "spans": ["0x006469A2-0x006469CA"], "symbol": "_isdigit", "unit": "build/intel/mt_obj/_ctype.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/_ctype.obj (SHA256 3faa12b6e7fea8e294e045d0c28c66cf6d186e1874ac6721e2012515e1387138), section 9, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels _isxdigit / FUN_006469ca. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x006469CA", "spans": ["0x006469CA-0x006469F7"], "symbol": "_isxdigit", "unit": "build/intel/mt_obj/_ctype.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/sprintf.obj (SHA256 5e94947d6847f43008f767e804d4b38c55e09ff3e4608c52df4234e8c6d57dd3), section 1, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels _sprintf / FUN_00646a25. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x00646A25", "spans": ["0x00646A25-0x00646A77"], "symbol": "_sprintf", "unit": "build/intel/mt_obj/sprintf.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/thread.obj (SHA256 5cce4c839d1764f275e326b85b388f98e40622a9f2f2030843082c9023b2e596), section 1, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __beginthread / FUN_00646f5d. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x00646F5D", "spans": ["0x00646F5D-0x00646FD4"], "symbol": "__beginthread", "unit": "build/intel/mt_obj/thread.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/malloc.obj (SHA256 7b835e6ee94d5f05ce10cff4d9941b9ac0d91e681802c5f88f51a72d743bfe65), section 1, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels _malloc / _malloc. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x006470A6", "spans": ["0x006470A6-0x006470B8"], "symbol": "_malloc", "unit": "build/intel/mt_obj/malloc.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/malloc.obj (SHA256 7b835e6ee94d5f05ce10cff4d9941b9ac0d91e681802c5f88f51a72d743bfe65), section 3, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __nh_malloc / __nh_malloc. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x006470B8", "spans": ["0x006470B8-0x006470E4"], "symbol": "__nh_malloc", "unit": "build/intel/mt_obj/malloc.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/malloc.obj (SHA256 7b835e6ee94d5f05ce10cff4d9941b9ac0d91e681802c5f88f51a72d743bfe65), section 5, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __heap_alloc / FUN_006470e4. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x006470E4", "spans": ["0x006470E4-0x00647132"], "symbol": "__heap_alloc", "unit": "build/intel/mt_obj/malloc.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/realloc.obj (SHA256 689f5777ccb33f5542e0f292b5139eac276011b2e382f1adf5925bb36d6526a8), section 1, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels _realloc / FUN_00647132. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x00647132", "spans": ["0x00647132-0x0064726A"], "symbol": "_realloc", "unit": "build/intel/mt_obj/realloc.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/fgets.obj (SHA256 21d440cd59da36b22d7d235fba0b11e6fa8793003976128800b433521bc5dd61), section 1, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels _fgets / FUN_0064726a. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0064726A", "spans": ["0x0064726A-0x006472CC"], "symbol": "_fgets", "unit": "build/intel/mt_obj/fgets.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/rewind.obj (SHA256 933bb463bb5366210890830175fb7a35440a600162b3ae687763554fbfedb70b), section 1, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels _rewind / FUN_006472cc. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x006472CC", "spans": ["0x006472CC-0x00647330"], "symbol": "_rewind", "unit": "build/intel/mt_obj/rewind.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/fseek.obj (SHA256 54ea196d149e1362aa423d8039060e7f0009b75c39187a0fc09be3d0d9f373f2), section 2, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __fseek_lk / FUN_0064735c. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0064735C", "spans": ["0x0064735C-0x006473E9"], "symbol": "__fseek_lk", "unit": "build/intel/mt_obj/fseek.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member ../build/intel/mt_obj/floor.obj (SHA256 fc52dc5aff19358916c05104bbffaf092b08061cbb8b23266be6556f171cc925), section 2, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels _floor / FUN_00647851. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x00647851", "spans": ["0x00647851-0x00647920"], "symbol": "_floor", "unit": "../build/intel/mt_obj/floor.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/ftell.obj (SHA256 8b4c31d5b987fcbab1a9c5b7e83720995bdce825b701262ae7cb0910e2fe4b8f), section 3, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __ftell_lk / FUN_00647942. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x00647942", "spans": ["0x00647942-0x00647AA3"], "symbol": "__ftell_lk", "unit": "build/intel/mt_obj/ftell.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/mlock.obj (SHA256 d5041da3ffbc98943299b7078cc9498de1dbd57d3eef552598494042d23be735), section 3, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __mtinitlocks / FUN_00647cdb. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x00647CDB", "spans": ["0x00647CDB-0x00647D04"], "symbol": "__mtinitlocks", "unit": "build/intel/mt_obj/mlock.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/frame.obj (SHA256 2b87b6fa3f780e75aa5c34ed7a8091416460a13053c1ebff2593df350396c934), section 2, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels ___InternalCxxFrameHandler / FUN_006488f5. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x006488F5", "spans": ["0x006488F5-0x00648990"], "symbol": "___InternalCxxFrameHandler", "unit": "build/intel/mt_obj/frame.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/frame.obj (SHA256 2b87b6fa3f780e75aa5c34ed7a8091416460a13053c1ebff2593df350396c934), section 4, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels ?FindHandlerForForeignException@@YAXPAUEHExceptionRecord@@PAUEHRegistrationNode@@PAU_CONTEXT@@PAXPBU_s_FuncInfo@@HH1@Z / FUN_00648b43. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x00648B43", "spans": ["0x00648B43-0x00648BED"], "symbol": "?FindHandlerForForeignException@@YAXPAUEHExceptionRecord@@PAUEHRegistrationNode@@PAU_CONTEXT@@PAXPBU_s_FuncInfo@@HH1@Z", "unit": "build/intel/mt_obj/frame.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/frame.obj (SHA256 2b87b6fa3f780e75aa5c34ed7a8091416460a13053c1ebff2593df350396c934), section 11, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels ?CatchIt@@YAXPAUEHExceptionRecord@@PAUEHRegistrationNode@@PAU_CONTEXT@@PAXPBU_s_FuncInfo@@PBU_s_HandlerType@@PBU_s_CatchableType@@PBU_s_TryBlockMapEntry@@H1E@Z / FUN_00648cfe. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x00648CFE", "spans": ["0x00648CFE-0x00648D79"], "symbol": "?CatchIt@@YAXPAUEHExceptionRecord@@PAUEHRegistrationNode@@PAU_CONTEXT@@PAXPBU_s_FuncInfo@@PBU_s_HandlerType@@PBU_s_CatchableType@@PBU_s_TryBlockMapEntry@@H1E@Z", "unit": "build/intel/mt_obj/frame.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/tidtable.obj (SHA256 f9f509000e8996dd877fc89a0f9e2f92f22da4c3bdbd229557a45707e5ca371f), section 2, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __mtinit / FUN_0064915c. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0064915C", "spans": ["0x0064915C-0x006491B0"], "symbol": "__mtinit", "unit": "build/intel/mt_obj/tidtable.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/msize.obj (SHA256 0380b7114d147d0ee44395cba0984b08fe14d18afe3c9ee38bc78e3a236a2ec1), section 1, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __msize / FUN_00649381. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x00649381", "spans": ["0x00649381-0x006493C6"], "symbol": "__msize", "unit": "build/intel/mt_obj/msize.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/close.obj (SHA256 3aca8f676f71830f2fd49e54ab3b985db187a25a42d1d838fda9d2a4d9cae2e4), section 1, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __close / FUN_006493c6. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x006493C6", "spans": ["0x006493C6-0x00649423"], "symbol": "__close", "unit": "build/intel/mt_obj/close.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/close.obj (SHA256 3aca8f676f71830f2fd49e54ab3b985db187a25a42d1d838fda9d2a4d9cae2e4), section 3, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __close_lk / FUN_00649423. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x00649423", "spans": ["0x00649423-0x006494A6"], "symbol": "__close_lk", "unit": "build/intel/mt_obj/close.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/_open.obj (SHA256 a61c9d640b24d28507e1291bad657d73442e82d47834dac16dfc690952ac5ef0), section 1, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __openfile / FUN_00649608. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x00649608", "spans": ["0x00649608-0x00649778"], "symbol": "__openfile", "unit": "build/intel/mt_obj/_open.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/stream.obj (SHA256 cc7621851151daccbac671b95c050b259bee6a8a90c9e70c81769308305c504f), section 1, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __getstream / FUN_00649778. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x00649778", "spans": ["0x00649778-0x00649840"], "symbol": "__getstream", "unit": "build/intel/mt_obj/stream.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member ../build/intel/mt_obj/testfdiv.obj (SHA256 a0598b6342ad36b2c58060a8837006c97ab4c58ca680fca2c215558eea72037b), section 1, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __ms_p5_test_fdiv / FUN_00649852. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x00649852", "spans": ["0x00649852-0x00649890"], "symbol": "__ms_p5_test_fdiv", "unit": "../build/intel/mt_obj/testfdiv.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member ../build/intel/mt_obj/cvt.obj (SHA256 b222cce7bc13671f976e1a77a876d39399b1225cdac96d67740167407358b7c2), section 1, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __forcdecpt / FUN_006498b9. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x006498B9", "spans": ["0x006498B9-0x00649913"], "symbol": "__forcdecpt", "unit": "../build/intel/mt_obj/cvt.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member ../build/intel/mt_obj/cvt.obj (SHA256 b222cce7bc13671f976e1a77a876d39399b1225cdac96d67740167407358b7c2), section 9, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __cftoe / FUN_006499b7. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x006499B7", "spans": ["0x006499B7-0x00649A18"], "symbol": "__cftoe", "unit": "../build/intel/mt_obj/cvt.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member ../build/intel/mt_obj/cvt.obj (SHA256 b222cce7bc13671f976e1a77a876d39399b1225cdac96d67740167407358b7c2), section 10, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __cftoe2 / FUN_00649a18. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x00649A18", "spans": ["0x00649A18-0x00649ADA"], "symbol": "__cftoe2", "unit": "../build/intel/mt_obj/cvt.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member ../build/intel/mt_obj/cvt.obj (SHA256 b222cce7bc13671f976e1a77a876d39399b1225cdac96d67740167407358b7c2), section 12, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __cftof / FUN_00649ada. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x00649ADA", "spans": ["0x00649ADA-0x00649B2F"], "symbol": "__cftof", "unit": "../build/intel/mt_obj/cvt.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member ../build/intel/mt_obj/cvt.obj (SHA256 b222cce7bc13671f976e1a77a876d39399b1225cdac96d67740167407358b7c2), section 13, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __cftof2 / FUN_00649b2f. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x00649B2F", "spans": ["0x00649B2F-0x00649BD6"], "symbol": "__cftof2", "unit": "../build/intel/mt_obj/cvt.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member ../build/intel/mt_obj/cvt.obj (SHA256 b222cce7bc13671f976e1a77a876d39399b1225cdac96d67740167407358b7c2), section 14, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __cftog / FUN_00649bd6. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x00649BD6", "spans": ["0x00649BD6-0x00649C69"], "symbol": "__cftog", "unit": "../build/intel/mt_obj/cvt.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member ../build/intel/mt_obj/cvt.obj (SHA256 b222cce7bc13671f976e1a77a876d39399b1225cdac96d67740167407358b7c2), section 15, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __cfltcvt / __cfltcvt. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x00649C69", "spans": ["0x00649C69-0x00649CBA"], "symbol": "__cfltcvt", "unit": "../build/intel/mt_obj/cvt.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member ../build/intel/mt_obj/cvt.obj (SHA256 b222cce7bc13671f976e1a77a876d39399b1225cdac96d67740167407358b7c2), section 16, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __shift / FUN_00649cba. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x00649CBA", "spans": ["0x00649CBA-0x00649CDF"], "symbol": "__shift", "unit": "../build/intel/mt_obj/cvt.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/isctype.obj (SHA256 0ea9d0e147d9c22e840315e0f07d6245b31a80e0eb489d61648afe55ade3325f), section 1, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __isctype / FUN_00649cdf. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x00649CDF", "spans": ["0x00649CDF-0x00649D54"], "symbol": "__isctype", "unit": "build/intel/mt_obj/isctype.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/_filbuf.obj (SHA256 090795e5e40c1b5bab723fea838cd7a2b649a205288223f31e243152decb9666), section 1, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __filbuf / FUN_0064a09c. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0064A09C", "spans": ["0x0064A09C-0x0064A178"], "symbol": "__filbuf", "unit": "build/intel/mt_obj/_filbuf.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/read.obj (SHA256 e8ff059f905a1d2f1fb1598354e5ffa7dbdf349bcaf29cfc2c00c8f930f28be3), section 3, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __read_lk / FUN_0064a1dd. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0064A1DD", "spans": ["0x0064A1DD-0x0064A3B6"], "symbol": "__read_lk", "unit": "build/intel/mt_obj/read.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/dosmap.obj (SHA256 687d2b49e9b78f360c6dd2cd137b89ec11dd446c022c3b8729d72296365f550a), section 2, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __dosmaperr / FUN_0064a9c3. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0064A9C3", "spans": ["0x0064A9C3-0x0064AA36"], "symbol": "__dosmaperr", "unit": "build/intel/mt_obj/dosmap.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/output.obj (SHA256 aaabeb2d6637972ea62f282394b45972ec6e6bdb3ac31f590da1acc7d046cf29), section 6, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels _write_char / FUN_0064b189. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0064B189", "spans": ["0x0064B189-0x0064B1BE"], "symbol": "_write_char", "unit": "build/intel/mt_obj/output.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/output.obj (SHA256 aaabeb2d6637972ea62f282394b45972ec6e6bdb3ac31f590da1acc7d046cf29), section 9, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels _write_string / FUN_0064b1ef. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0064B1EF", "spans": ["0x0064B1EF-0x0064B227"], "symbol": "_write_string", "unit": "build/intel/mt_obj/output.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member ../build/intel/mt_obj/powhlp.obj (SHA256 e73109da264a3a8d5e1ee03452cbb3f8f3df9832a5e9a0cae65c7553278d9bdf), section 1, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __powhlp / FUN_0064b467. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0064B467", "spans": ["0x0064B467-0x0064B597"], "symbol": "__powhlp", "unit": "../build/intel/mt_obj/powhlp.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member ../build/intel/mt_obj/powhlp.obj (SHA256 e73109da264a3a8d5e1ee03452cbb3f8f3df9832a5e9a0cae65c7553278d9bdf), section 4, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __d_inttype / FUN_0064b597. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0064B597", "spans": ["0x0064B597-0x0064B5FC"], "symbol": "__d_inttype", "unit": "../build/intel/mt_obj/powhlp.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/winxfltr.obj (SHA256 0404128952dcc324d73be474eefbbcab0f46d9ea673ed765ebd40382ccb9a3ba), section 2, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __XcptFilter / FUN_0064b5fc. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0064B5FC", "spans": ["0x0064B5FC-0x0064B73A"], "symbol": "__XcptFilter", "unit": "build/intel/mt_obj/winxfltr.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/winxfltr.obj (SHA256 0404128952dcc324d73be474eefbbcab0f46d9ea673ed765ebd40382ccb9a3ba), section 3, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels _xcptlookup / FUN_0064b73a. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0064B73A", "spans": ["0x0064B73A-0x0064B774"], "symbol": "_xcptlookup", "unit": "build/intel/mt_obj/winxfltr.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/wincmdln.obj (SHA256 34401103a87f33657fca556f0644d883272b8c48296fe5c350f9077ec7ce9c6c), section 1, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __wincmdln / FUN_0064b774. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0064B774", "spans": ["0x0064B774-0x0064B7CC"], "symbol": "__wincmdln", "unit": "build/intel/mt_obj/wincmdln.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/stdenvp.obj (SHA256 3c2875fc8a93fd49ae04d09b6c4b68e189fe1b8f4cb69da759f5573e34f246e4), section 1, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __setenvp / FUN_0064b7cc. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0064B7CC", "spans": ["0x0064B7CC-0x0064B885"], "symbol": "__setenvp", "unit": "build/intel/mt_obj/stdenvp.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/stdargv.obj (SHA256 0fcb2efe177d1044e94174ed0cdb0fb69fe28fdf55a96d8a337cf874e85c6382), section 1, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __setargv / FUN_0064b885. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0064B885", "spans": ["0x0064B885-0x0064B91E"], "symbol": "__setargv", "unit": "build/intel/mt_obj/stdargv.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/stdargv.obj (SHA256 0fcb2efe177d1044e94174ed0cdb0fb69fe28fdf55a96d8a337cf874e85c6382), section 3, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels _parse_cmdline / FUN_0064b91e. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0064B91E", "spans": ["0x0064B91E-0x0064BAD2"], "symbol": "_parse_cmdline", "unit": "build/intel/mt_obj/stdargv.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/a_env.obj (SHA256 9fbb6e694fb5a0e9924796dd8c8e840af6ab423e95b4bb1d2ef5b197095f05c2), section 2, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels ___crtGetEnvironmentStringsA / FUN_0064bad2. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0064BAD2", "spans": ["0x0064BAD2-0x0064BC04"], "symbol": "___crtGetEnvironmentStringsA", "unit": "build/intel/mt_obj/a_env.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/ioinit.obj (SHA256 9b38b25570afe2d706cf2390ab55773197687f79e09ad52372cdf9baf9d13c3c), section 2, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __ioinit / FUN_0064bc04. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0064BC04", "spans": ["0x0064BC04-0x0064BDC0"], "symbol": "__ioinit", "unit": "build/intel/mt_obj/ioinit.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/crt0msg.obj (SHA256 245e7a87cbf041961bd3459aca866f938a3cd533a997464c492c420328fb1dac), section 21, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __FF_MSGBANNER / FUN_0064bdc0. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0064BDC0", "spans": ["0x0064BDC0-0x0064BDF9"], "symbol": "__FF_MSGBANNER", "unit": "build/intel/mt_obj/crt0msg.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/crt0msg.obj (SHA256 245e7a87cbf041961bd3459aca866f938a3cd533a997464c492c420328fb1dac), section 23, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __NMSG_WRITE / FUN_0064bdf9. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0064BDF9", "spans": ["0x0064BDF9-0x0064BF4C"], "symbol": "__NMSG_WRITE", "unit": "build/intel/mt_obj/crt0msg.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/handler.obj (SHA256 b471b8aa01041974c43bbdba356dc5fe91e94a2aa490d94d08a89cf38ca42d0d), section 6, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __callnewh / FUN_0064bf4c. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0064BF4C", "spans": ["0x0064BF4C-0x0064BF67"], "symbol": "__callnewh", "unit": "build/intel/mt_obj/handler.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/lseek.obj (SHA256 d0e995a8077188a06229360a13286e2618ae971c0a0e657447c415469271e153), section 3, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __lseek_lk / FUN_0064bfcc. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0064BFCC", "spans": ["0x0064BFCC-0x0064C03F"], "symbol": "__lseek_lk", "unit": "build/intel/mt_obj/lseek.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/_sftbuf.obj (SHA256 674b8654188a4ba2c232fc34bda4f60a16787c91cfed8139ad27ac744f5dab76), section 2, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __stbuf / FUN_0064c03f. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0064C03F", "spans": ["0x0064C03F-0x0064C0CC"], "symbol": "__stbuf", "unit": "build/intel/mt_obj/_sftbuf.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/_sftbuf.obj (SHA256 674b8654188a4ba2c232fc34bda4f60a16787c91cfed8139ad27ac744f5dab76), section 4, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __ftbuf / FUN_0064c0cc. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0064C0CC", "spans": ["0x0064C0CC-0x0064C0F6"], "symbol": "__ftbuf", "unit": "build/intel/mt_obj/_sftbuf.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member ../build/intel/mt_obj/fpexcept.obj (SHA256 e03c9af2bffd6b54ee6b44a5766fcc787e670459b84046f92e972b5985b767e4), section 29, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __handle_qnan1 / FUN_0064c0f6. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0064C0F6", "spans": ["0x0064C0F6-0x0064C14A"], "symbol": "__handle_qnan1", "unit": "../build/intel/mt_obj/fpexcept.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member ../build/intel/mt_obj/fpexcept.obj (SHA256 e03c9af2bffd6b54ee6b44a5766fcc787e670459b84046f92e972b5985b767e4), section 30, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __handle_qnan2 / FUN_0064c14a. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0064C14A", "spans": ["0x0064C14A-0x0064C1AA"], "symbol": "__handle_qnan2", "unit": "../build/intel/mt_obj/fpexcept.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member ../build/intel/mt_obj/fpexcept.obj (SHA256 e03c9af2bffd6b54ee6b44a5766fcc787e670459b84046f92e972b5985b767e4), section 31, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __except1 / FUN_0064c1aa. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0064C1AA", "spans": ["0x0064C1AA-0x0064C242"], "symbol": "__except1", "unit": "../build/intel/mt_obj/fpexcept.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member ../build/intel/mt_obj/fpexcept.obj (SHA256 e03c9af2bffd6b54ee6b44a5766fcc787e670459b84046f92e972b5985b767e4), section 32, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __except2 / FUN_0064c242. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0064C242", "spans": ["0x0064C242-0x0064C2E7"], "symbol": "__except2", "unit": "../build/intel/mt_obj/fpexcept.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member ../build/intel/mt_obj/fpexcept.obj (SHA256 e03c9af2bffd6b54ee6b44a5766fcc787e670459b84046f92e972b5985b767e4), section 33, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __raise_exc / FUN_0064c2e7. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0064C2E7", "spans": ["0x0064C2E7-0x0064C59A"], "symbol": "__raise_exc", "unit": "../build/intel/mt_obj/fpexcept.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member ../build/intel/mt_obj/fpexcept.obj (SHA256 e03c9af2bffd6b54ee6b44a5766fcc787e670459b84046f92e972b5985b767e4), section 34, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __handle_exc / FUN_0064c59a. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0064C59A", "spans": ["0x0064C59A-0x0064C7B1"], "symbol": "__handle_exc", "unit": "../build/intel/mt_obj/fpexcept.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member ../build/intel/mt_obj/fpexcept.obj (SHA256 e03c9af2bffd6b54ee6b44a5766fcc787e670459b84046f92e972b5985b767e4), section 36, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __umatherr / FUN_0064c7b1. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0064C7B1", "spans": ["0x0064C7B1-0x0064C839"], "symbol": "__umatherr", "unit": "../build/intel/mt_obj/fpexcept.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member ../build/intel/mt_obj/fpexcept.obj (SHA256 e03c9af2bffd6b54ee6b44a5766fcc787e670459b84046f92e972b5985b767e4), section 39, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __get_fname / FUN_0064c861. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0064C861", "spans": ["0x0064C861-0x0064C886"], "symbol": "__get_fname", "unit": "../build/intel/mt_obj/fpexcept.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member ../build/intel/mt_obj/util.obj (SHA256 69e809144b016a7b208002dde6a8c5407a9f61a336897f167c3f3c9b3573fc95), section 9, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __decomp / FUN_0064c95c. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0064C95C", "spans": ["0x0064C95C-0x0064CA1D"], "symbol": "__decomp", "unit": "../build/intel/mt_obj/util.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member ../build/intel/mt_obj/fpctrl.obj (SHA256 14b7ee6b04bf7cfcd33510957e24e2e6682ebafab71fac7be62f2a2d64de84c7), section 5, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __set_statfp / FUN_0064ca5d. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0064CA5D", "spans": ["0x0064CA5D-0x0064CAB3"], "symbol": "__set_statfp", "unit": "../build/intel/mt_obj/fpctrl.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/unhandld.obj (SHA256 198280f1f19e4350f7d28346a8a66eed0b063dd4adec776044ae3fa3c723e6b4), section 3, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels ?__CxxUnhandledExceptionFilter@@YGJPAU_EXCEPTION_POINTERS@@@Z / FUN_0064cb34. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0064CB34", "spans": ["0x0064CB34-0x0064CB7A"], "symbol": "?__CxxUnhandledExceptionFilter@@YGJPAU_EXCEPTION_POINTERS@@@Z", "unit": "build/intel/mt_obj/unhandld.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/validate.obj (SHA256 a12a6559529c363ab497ad3f717b9d4fa79252541a181e2d46dc716197b5a0a7), section 5, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels ?_ValidateExecute@@YAHP6GHXZ@Z / FUN_0064cbd0. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0064CBD0", "spans": ["0x0064CBD0-0x0064CBE8"], "symbol": "?_ValidateExecute@@YAHP6GHXZ@Z", "unit": "build/intel/mt_obj/validate.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/osfinfo.obj (SHA256 95bc91e895163d1d9028ab03ae0bd1c3b25140ce3638f47af14d993d8f929677), section 1, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __alloc_osfhnd / FUN_0064cbff. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0064CBFF", "spans": ["0x0064CBFF-0x0064CD22"], "symbol": "__alloc_osfhnd", "unit": "build/intel/mt_obj/osfinfo.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/osfinfo.obj (SHA256 95bc91e895163d1d9028ab03ae0bd1c3b25140ce3638f47af14d993d8f929677), section 3, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __set_osfhnd / FUN_0064cd22. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0064CD22", "spans": ["0x0064CD22-0x0064CD9E"], "symbol": "__set_osfhnd", "unit": "build/intel/mt_obj/osfinfo.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/osfinfo.obj (SHA256 95bc91e895163d1d9028ab03ae0bd1c3b25140ce3638f47af14d993d8f929677), section 5, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __free_osfhnd / FUN_0064cd9e. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0064CD9E", "spans": ["0x0064CD9E-0x0064CE1D"], "symbol": "__free_osfhnd", "unit": "build/intel/mt_obj/osfinfo.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/osfinfo.obj (SHA256 95bc91e895163d1d9028ab03ae0bd1c3b25140ce3638f47af14d993d8f929677), section 7, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __get_osfhandle / FUN_0064ce1d. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0064CE1D", "spans": ["0x0064CE1D-0x0064CE5F"], "symbol": "__get_osfhandle", "unit": "build/intel/mt_obj/osfinfo.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/osfinfo.obj (SHA256 95bc91e895163d1d9028ab03ae0bd1c3b25140ce3638f47af14d993d8f929677), section 10, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __lock_fhandle / FUN_0064ce5f. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0064CE5F", "spans": ["0x0064CE5F-0x0064CEBE"], "symbol": "__lock_fhandle", "unit": "build/intel/mt_obj/osfinfo.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/osfinfo.obj (SHA256 95bc91e895163d1d9028ab03ae0bd1c3b25140ce3638f47af14d993d8f929677), section 12, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __unlock_fhandle / FUN_0064cebe. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0064CEBE", "spans": ["0x0064CEBE-0x0064CEE0"], "symbol": "__unlock_fhandle", "unit": "build/intel/mt_obj/osfinfo.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/commit.obj (SHA256 65a4ed0eda4ea0c010300b5207e76e17ec772ae7ffb5102d5ba69824838c5f41), section 1, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __commit / FUN_0064cee0. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0064CEE0", "spans": ["0x0064CEE0-0x0064CF73"], "symbol": "__commit", "unit": "build/intel/mt_obj/commit.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/open.obj (SHA256 757581b80e90ffc823121b7120e1436cc26ca8ea1e8f4f79f1070533d493985a), section 3, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __sopen / FUN_0064cf8a. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0064CF8A", "spans": ["0x0064CF8A-0x0064D259"], "symbol": "__sopen", "unit": "build/intel/mt_obj/open.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/_fptostr.obj (SHA256 83d7109092fe28971bfa5a074f25178fc5dc825775ed31f1c6a01931ee86b1fb), section 1, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __fptostr / FUN_0064d7ab. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0064D7AB", "spans": ["0x0064D7AB-0x0064D822"], "symbol": "__fptostr", "unit": "build/intel/mt_obj/_fptostr.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member ../build/intel/mt_obj/cfout.obj (SHA256 da8583e62749a413c76d64adef8e6c317a61dabad19462bf0337b7d7d4b449ff), section 1, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __fltout2 / FUN_0064d822. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0064D822", "spans": ["0x0064D822-0x0064D87E"], "symbol": "__fltout2", "unit": "../build/intel/mt_obj/cfout.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/_getbuf.obj (SHA256 b02b48a921c93d331a100d7da29ff03e34bdadc33b9a2602bc23976de54f1899), section 1, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __getbuf / FUN_0064da86. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0064DA86", "spans": ["0x0064DA86-0x0064DACA"], "symbol": "__getbuf", "unit": "build/intel/mt_obj/_getbuf.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/isatty.obj (SHA256 19fa34d81108b31043eadfe11ba5f4e5f2e54a817cf6186e99b6119a0e32d2f2), section 1, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __isatty / FUN_0064daca. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0064DACA", "spans": ["0x0064DACA-0x0064DAF3"], "symbol": "__isatty", "unit": "build/intel/mt_obj/isatty.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member ../build/intel/mt_obj/87except.obj (SHA256 98f97b62efa50aae290877de75712bb82a63241c725269996d312734717441e5), section 1, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __87except / FUN_0064db3a. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0064DB3A", "spans": ["0x0064DB3A-0x0064DC0A"], "symbol": "__87except", "unit": "../build/intel/mt_obj/87except.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/wctomb.obj (SHA256 4412763dc866a2852fe78494d97393aec454130df9c4a2304e89911c4c868ee4), section 1, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels _wctomb / FUN_0064dc0a. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0064DC0A", "spans": ["0x0064DC0A-0x0064DC63"], "symbol": "_wctomb", "unit": "build/intel/mt_obj/wctomb.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/wctomb.obj (SHA256 4412763dc866a2852fe78494d97393aec454130df9c4a2304e89911c4c868ee4), section 2, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __wctomb_lk / FUN_0064dc63. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0064DC63", "spans": ["0x0064DC63-0x0064DCCC"], "symbol": "__wctomb_lk", "unit": "build/intel/mt_obj/wctomb.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member ../build/intel/mt_obj/ieeemisc.obj (SHA256 bacc7a16ae0471438a73dc2dbea6310e1b0741c84cf6493c6ff309ce7cbaf8cb), section 13, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __fpclass / FUN_0064eb4b. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0064EB4B", "spans": ["0x0064EB4B-0x0064EBDD"], "symbol": "__fpclass", "unit": "../build/intel/mt_obj/ieeemisc.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/ismbbyte.obj (SHA256 a82d6c6e4cf1f7a780f7f5ffdf13c4bdd4d5c05615dd1817147ba42470fb3d64), section 17, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __ismbblead / FUN_0064ebdd. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0064EBDD", "spans": ["0x0064EBDD-0x0064EBEE"], "symbol": "__ismbblead", "unit": "build/intel/mt_obj/ismbbyte.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/ismbbyte.obj (SHA256 a82d6c6e4cf1f7a780f7f5ffdf13c4bdd4d5c05615dd1817147ba42470fb3d64), section 23, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels _x_ismbbtype / FUN_0064ebee. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0064EBEE", "spans": ["0x0064EBEE-0x0064EC1F"], "symbol": "_x_ismbbtype", "unit": "build/intel/mt_obj/ismbbyte.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/mbctype.obj (SHA256 74924cfef4395b03a742c0dbcbff475c3ed322e1853cedec84c8e28a48a0874e), section 3, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __setmbcp / FUN_0064ec1f. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0064EC1F", "spans": ["0x0064EC1F-0x0064EDCC"], "symbol": "__setmbcp", "unit": "build/intel/mt_obj/mbctype.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/mbctype.obj (SHA256 74924cfef4395b03a742c0dbcbff475c3ed322e1853cedec84c8e28a48a0874e), section 5, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels _getSystemCP / FUN_0064edcc. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0064EDCC", "spans": ["0x0064EDCC-0x0064EE16"], "symbol": "_getSystemCP", "unit": "build/intel/mt_obj/mbctype.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/mbctype.obj (SHA256 74924cfef4395b03a742c0dbcbff475c3ed322e1853cedec84c8e28a48a0874e), section 9, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels _setSBCS / FUN_0064ee49. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0064EE49", "spans": ["0x0064EE49-0x0064EE72"], "symbol": "_setSBCS", "unit": "build/intel/mt_obj/mbctype.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/mbctype.obj (SHA256 74924cfef4395b03a742c0dbcbff475c3ed322e1853cedec84c8e28a48a0874e), section 11, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels _setSBUpLow / FUN_0064ee72. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0064EE72", "spans": ["0x0064EE72-0x0064EFF7"], "symbol": "_setSBUpLow", "unit": "build/intel/mt_obj/mbctype.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/mbctype.obj (SHA256 74924cfef4395b03a742c0dbcbff475c3ed322e1853cedec84c8e28a48a0874e), section 14, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels ___initmbctable / FUN_0064eff7. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0064EFF7", "spans": ["0x0064EFF7-0x0064F013"], "symbol": "___initmbctable", "unit": "build/intel/mt_obj/mbctype.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/winsig.obj (SHA256 dd51b5f10166bdbd9e20978c34f726adbc9d7600c3317d9515d7b7de62a8d8d0), section 5, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels _raise / FUN_0064f09f. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0064F09F", "spans": ["0x0064F09F-0x0064F221"], "symbol": "_raise", "unit": "build/intel/mt_obj/winsig.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/winsig.obj (SHA256 dd51b5f10166bdbd9e20978c34f726adbc9d7600c3317d9515d7b7de62a8d8d0), section 6, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels _siglookup / FUN_0064f221. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0064F221", "spans": ["0x0064F221-0x0064F25E"], "symbol": "_siglookup", "unit": "build/intel/mt_obj/winsig.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/chsize.obj (SHA256 3202615e060a022aae0eb6d9b698326bb45a3d02af1fa52a097fab5efde0c718), section 3, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __chsize_lk / FUN_0064f25e. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0064F25E", "spans": ["0x0064F25E-0x0064F383"], "symbol": "__chsize_lk", "unit": "build/intel/mt_obj/chsize.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/strnicmp.obj (SHA256 8ffc8d9c666478fe6c93b65b74c2506b844835d9ea535264332c6b3116a699a8), section 1, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __strnicmp / FUN_0064fdf0. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0064FDF0", "spans": ["0x0064FDF0-0x0064FEF1"], "symbol": "__strnicmp", "unit": "build/intel/mt_obj/strnicmp.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member build/intel/mt_obj/setmode.obj (SHA256 c9878f78011b6cb8ea9fe50c4b943766078d75d844ed9bf38838c364bbaa649c), section 3, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __setmode_lk / FUN_0064fef1. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0064FEF1", "spans": ["0x0064FEF1-0x0064FF52"], "symbol": "__setmode_lk", "unit": "build/intel/mt_obj/setmode.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member ../build/intel/mt_obj/tenpow.obj (SHA256 a6bbb4829116d2aef96d81de0fb3369a7668e2e961f5808d8803d66a6597ce24), section 2, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels ___multtenpow12 / FUN_00650172. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x00650172", "spans": ["0x00650172-0x006501EE"], "symbol": "___multtenpow12", "unit": "../build/intel/mt_obj/tenpow.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member ../build/intel/mt_obj/hypot.obj (SHA256 54b66efa37aae8d2b59f21629c457ca1c033de7912631ecce7bf38d99486490e), section 1, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __hypot / FUN_00650231. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x00650231", "spans": ["0x00650231-0x0065024E"], "symbol": "__hypot", "unit": "../build/intel/mt_obj/hypot.obj"},
//     {"evidence": "Pinned IDA 9.4 and Ghidra 12.1.2 agree this original entry and complete extent. The unique complete exclusive physical function in pinned LIBCMT member ../build/intel/mt_obj/hypot.obj (SHA256 54b66efa37aae8d2b59f21629c457ca1c033de7912631ecce7bf38d99486490e), section 5, supplies the symbol interpretation; no class or original debug name is inferred from catalogue labels __hypothlp / FUN_0065024e. Dependency attribution preserves unresolved relocation targets and original archive retention/allocation/runtime obligations; it is not application recovery or a matching claim.", "origin": "0x0065024E", "spans": ["0x0065024E-0x006504D3"], "symbol": "__hypothlp", "unit": "../build/intel/mt_obj/hypot.obj"},
//     {"evidence": "Pinned IDA9.4/Ghidra12.1.2 entry and complete extent agree. Exclusive physical LIBCMT member build/intel/mt_obj/mkdir.obj (SHA256 e1607841a197a3a188f4bc29cd8e1e90393965e41dc19ce0563f4cd6c5c4d009), section 1, matches the complete non-relocation body. Independently source-bound runtime helper targets or unique pinned PE KERNEL32 export identities distinguish byte-identical relocation-masked archive alternatives. Catalogue spellings do not establish an original debug name. Unresolved storage, archive retention/allocation and runtime equivalence remain obligations; this is dependency attribution, not application recovery or a historical matching claim.", "origin": "0x00646829", "spans": ["0x00646829-0x00646855"], "symbol": "__mkdir", "unit": "build/intel/mt_obj/mkdir.obj"},
//     {"evidence": "Pinned IDA9.4/Ghidra12.1.2 entry and complete extent agree. Exclusive physical LIBCMT member build/intel/mt_obj/unlink.obj (SHA256 08dd58c6b1e13ec871519a6f534034c84894d4aee46d513a403f5488c514d675), section 1, matches the complete non-relocation body. Independently source-bound runtime helper targets or unique pinned PE KERNEL32 export identities distinguish byte-identical relocation-masked archive alternatives. Catalogue spellings do not establish an original debug name. Unresolved storage, archive retention/allocation and runtime equivalence remain obligations; this is dependency attribution, not application recovery or a historical matching claim.", "origin": "0x00646950", "spans": ["0x00646950-0x0064697A"], "symbol": "_remove", "unit": "build/intel/mt_obj/unlink.obj"},
//     {"evidence": "Pinned IDA9.4/Ghidra12.1.2 entry and complete extent agree. Exclusive physical LIBCMT member build/intel/mt_obj/rename.obj (SHA256 199f7e4ae63d310cff34d6514aa8ae9d9c3a254c968c41df255130d18218926f), section 1, matches the complete non-relocation body. Independently source-bound runtime helper targets or unique pinned PE KERNEL32 export identities distinguish byte-identical relocation-masked archive alternatives. Catalogue spellings do not establish an original debug name. Unresolved storage, archive retention/allocation and runtime equivalence remain obligations; this is dependency attribution, not application recovery or a historical matching claim.", "origin": "0x006469F7", "spans": ["0x006469F7-0x00646A25"], "symbol": "_rename", "unit": "build/intel/mt_obj/rename.obj"},
//     {"evidence": "Pinned IDA9.4/Ghidra12.1.2 entry and complete extent agree. Exclusive physical LIBCMT member build/intel/mt_obj/read.obj (SHA256 e8ff059f905a1d2f1fb1598354e5ffa7dbdf349bcaf29cfc2c00c8f930f28be3), section 1, matches the complete non-relocation body. Independently source-bound runtime helper targets or unique pinned PE KERNEL32 export identities distinguish byte-identical relocation-masked archive alternatives. Catalogue spellings do not establish an original debug name. Unresolved storage, archive retention/allocation and runtime equivalence remain obligations; this is dependency attribution, not application recovery or a historical matching claim.", "origin": "0x0064A178", "spans": ["0x0064A178-0x0064A1DD"], "symbol": "__read", "unit": "build/intel/mt_obj/read.obj"},
//     {"evidence": "Pinned IDA9.4/Ghidra12.1.2 entry and complete extent agree. Exclusive physical LIBCMT member build/intel/mt_obj/lseek.obj (SHA256 d0e995a8077188a06229360a13286e2618ae971c0a0e657447c415469271e153), section 1, matches the complete non-relocation body. Independently source-bound runtime helper targets or unique pinned PE KERNEL32 export identities distinguish byte-identical relocation-masked archive alternatives. Catalogue spellings do not establish an original debug name. Unresolved storage, archive retention/allocation and runtime equivalence remain obligations; this is dependency attribution, not application recovery or a historical matching claim.", "origin": "0x0064BF67", "spans": ["0x0064BF67-0x0064BFCC"], "symbol": "__lseek", "unit": "build/intel/mt_obj/lseek.obj"},
//     {"evidence": "Pinned IDA9.4/Ghidra12.1.2 entry and complete extent agree. Exclusive physical LIBCMT member build/intel/mt_obj/validate.obj (SHA256 a12a6559529c363ab497ad3f717b9d4fa79252541a181e2d46dc716197b5a0a7), section 1, matches the complete non-relocation body. Independently source-bound runtime helper targets or unique pinned PE KERNEL32 export identities distinguish byte-identical relocation-masked archive alternatives. Catalogue spellings do not establish an original debug name. Unresolved storage, archive retention/allocation and runtime equivalence remain obligations; this is dependency attribution, not application recovery or a historical matching claim.", "origin": "0x0064CB98", "spans": ["0x0064CB98-0x0064CBB4"], "symbol": "?_ValidateRead@@YAHPBXI@Z", "unit": "build/intel/mt_obj/validate.obj"},
//     {"evidence": "Pinned IDA9.4/Ghidra12.1.2 entry and complete extent agree. Exclusive physical LIBCMT member build/intel/mt_obj/validate.obj (SHA256 a12a6559529c363ab497ad3f717b9d4fa79252541a181e2d46dc716197b5a0a7), section 3, matches the complete non-relocation body. Independently source-bound runtime helper targets or unique pinned PE KERNEL32 export identities distinguish byte-identical relocation-masked archive alternatives. Catalogue spellings do not establish an original debug name. Unresolved storage, archive retention/allocation and runtime equivalence remain obligations; this is dependency attribution, not application recovery or a historical matching claim.", "origin": "0x0064CBB4", "spans": ["0x0064CBB4-0x0064CBD0"], "symbol": "?_ValidateWrite@@YAHPAXI@Z", "unit": "build/intel/mt_obj/validate.obj"},
//     {"evidence": "Pinned IDA9.4/Ghidra12.1.2 entry and complete extent agree. Exclusive physical LIBCMT member build/intel/mt_obj/tell.obj (SHA256 d90a50fea2ba348270772d44f9f362561d8f22a56f7a67c93cee5ebeba5a481d), section 1, matches the complete non-relocation body. Independently source-bound runtime helper targets or unique pinned PE KERNEL32 export identities distinguish byte-identical relocation-masked archive alternatives. Catalogue spellings do not establish an original debug name. Unresolved storage, archive retention/allocation and runtime equivalence remain obligations; this is dependency attribution, not application recovery or a historical matching claim.", "origin": "0x00650220", "spans": ["0x00650220-0x00650231"], "symbol": "__tell", "unit": "build/intel/mt_obj/tell.obj"},
//     {"evidence": "Pinned IDA9.4 entry 0x0064513B has catalogue end 0x006451B0; Ghidra12.1.2 ends it at 0x006451A8. The complete exclusive physical LIBCMT function in build/intel/mt_obj/trnsctrl.obj (SHA256 f9efd58c6a13efa62b50d2b9a7532bc77d511fc1d629cbf635f4e6cec6916f9c), section 12, independently supplies the full extent 0x0064513B-0x006451B0. Every non-relocation byte and PE HIGHLOW site shape agrees, full linear decoding reaches its terminal instruction, and no previously owned span overlaps. Catalogue disagreement is retained, not silently resolved by trimming error paths or padding. Original archive retention, unresolved references and runtime equivalence remain obligations; no application recovery or matching claim is granted.", "origin": "0x0064513B", "spans": ["0x0064513B-0x006451B0"], "symbol": "?TranslatorGuardHandler@@YA?AW4_EXCEPTION_DISPOSITION@@PAUEHExceptionRecord@@PAUTranslatorGuardRN@@PAX2@Z", "unit": "build/intel/mt_obj/trnsctrl.obj"},
//     {"evidence": "Pinned IDA9.4 entry 0x006453AA has catalogue end 0x006453D9; Ghidra12.1.2 has no matching entry. The complete exclusive physical LIBCMT function in build/intel/mt_obj/onexit.obj (SHA256 88f861d4dbeb26e450537c284442e69e1eceaab59588633656f7c3becdfc303c), section 6, independently supplies the full extent 0x006453AA-0x006453D9. Every non-relocation byte and PE HIGHLOW site shape agrees, full linear decoding reaches its terminal instruction, and no previously owned span overlaps. Catalogue disagreement is retained, not silently resolved by trimming error paths or padding. Original archive retention, unresolved references and runtime equivalence remain obligations; no application recovery or matching claim is granted.", "origin": "0x006453AA", "spans": ["0x006453AA-0x006453D9"], "symbol": "___onexitinit", "unit": "build/intel/mt_obj/onexit.obj"},
//     {"evidence": "Pinned IDA9.4 entry 0x00645844 has catalogue end 0x0064584B; Ghidra12.1.2 has no matching entry. The complete exclusive physical LIBCMT function in build/intel/mt_obj/purevirt.obj (SHA256 3dc99649b19b6dc8631d722cc39bae5cd7ae6d1a3ce9a731d75041fe23da6c26), section 1, independently supplies the full extent 0x00645844-0x0064584D. Every non-relocation byte and PE HIGHLOW site shape agrees, full linear decoding reaches its terminal instruction, and no previously owned span overlaps. Catalogue disagreement is retained, not silently resolved by trimming error paths or padding. Original archive retention, unresolved references and runtime equivalence remain obligations; no application recovery or matching claim is granted.", "origin": "0x00645844", "spans": ["0x00645844-0x0064584D"], "symbol": "__purecall", "unit": "build/intel/mt_obj/purevirt.obj"},
//     {"evidence": "Pinned IDA9.4 entry 0x00647B7B has catalogue end 0x00647C23; Ghidra12.1.2 has no matching entry. The complete exclusive physical LIBCMT function in build/intel/mt_obj/_file.obj (SHA256 cde568d9abdcb6cbb7be79d229deb579e504d9ce01b780076fa9ecba85d37bcf), section 5, independently supplies the full extent 0x00647B7B-0x00647C23. Every non-relocation byte and PE HIGHLOW site shape agrees, full linear decoding reaches its terminal instruction, and no previously owned span overlaps. Catalogue disagreement is retained, not silently resolved by trimming error paths or padding. Original archive retention, unresolved references and runtime equivalence remain obligations; no application recovery or matching claim is granted.", "origin": "0x00647B7B", "spans": ["0x00647B7B-0x00647C23"], "symbol": "___initstdio", "unit": "build/intel/mt_obj/_file.obj"},
//     {"evidence": "Pinned IDA9.4 entry 0x00647C23 has catalogue end 0x00647C37; Ghidra12.1.2 has no matching entry. The complete exclusive physical LIBCMT function in build/intel/mt_obj/_file.obj (SHA256 cde568d9abdcb6cbb7be79d229deb579e504d9ce01b780076fa9ecba85d37bcf), section 7, independently supplies the full extent 0x00647C23-0x00647C37. Every non-relocation byte and PE HIGHLOW site shape agrees, full linear decoding reaches its terminal instruction, and no previously owned span overlaps. Catalogue disagreement is retained, not silently resolved by trimming error paths or padding. Original archive retention, unresolved references and runtime equivalence remain obligations; no application recovery or matching claim is granted.", "origin": "0x00647C23", "spans": ["0x00647C23-0x00647C37"], "symbol": "___endstdio", "unit": "build/intel/mt_obj/_file.obj"},
//     {"evidence": "Pinned IDA9.4 entry 0x00648E94 has catalogue end 0x00648EBE; Ghidra12.1.2 has no matching entry. The complete exclusive physical LIBCMT function in build/intel/mt_obj/frame.obj (SHA256 2b87b6fa3f780e75aa5c34ed7a8091416460a13053c1ebff2593df350396c934), section 14, independently supplies the full extent 0x00648E94-0x00648EBE. Every non-relocation byte and PE HIGHLOW site shape agrees, full linear decoding reaches its terminal instruction, and no previously owned span overlaps. Catalogue disagreement is retained, not silently resolved by trimming error paths or padding. Original archive retention, unresolved references and runtime equivalence remain obligations; no application recovery or matching claim is granted.", "origin": "0x00648E94", "spans": ["0x00648E94-0x00648EBE"], "symbol": "?ExFilterRethrow@@YAHPAU_EXCEPTION_POINTERS@@@Z", "unit": "build/intel/mt_obj/frame.obj"},
//     {"evidence": "Pinned IDA9.4 entry 0x00649913 has catalogue end 0x00649961; Ghidra12.1.2 has no matching entry. The complete exclusive physical LIBCMT function in ../build/intel/mt_obj/cvt.obj (SHA256 b222cce7bc13671f976e1a77a876d39399b1225cdac96d67740167407358b7c2), section 3, independently supplies the full extent 0x00649913-0x00649961. Every non-relocation byte and PE HIGHLOW site shape agrees, full linear decoding reaches its terminal instruction, and no previously owned span overlaps. Catalogue disagreement is retained, not silently resolved by trimming error paths or padding. Original archive retention, unresolved references and runtime equivalence remain obligations; no application recovery or matching claim is granted.", "origin": "0x00649913", "spans": ["0x00649913-0x00649961"], "symbol": "__cropzeros", "unit": "../build/intel/mt_obj/cvt.obj"},
//     {"evidence": "Pinned IDA9.4 entry 0x00649961 has catalogue end 0x00649979; Ghidra12.1.2 has no matching entry. The complete exclusive physical LIBCMT function in ../build/intel/mt_obj/cvt.obj (SHA256 b222cce7bc13671f976e1a77a876d39399b1225cdac96d67740167407358b7c2), section 5, independently supplies the full extent 0x00649961-0x00649979. Every non-relocation byte and PE HIGHLOW site shape agrees, full linear decoding reaches its terminal instruction, and no previously owned span overlaps. Catalogue disagreement is retained, not silently resolved by trimming error paths or padding. Original archive retention, unresolved references and runtime equivalence remain obligations; no application recovery or matching claim is granted.", "origin": "0x00649961", "spans": ["0x00649961-0x00649979"], "symbol": "__positive", "unit": "../build/intel/mt_obj/cvt.obj"},
//     {"evidence": "Pinned IDA9.4 entry 0x0064CAB3 has catalogue end 0x0064CB34; Ghidra12.1.2 has no matching entry. The complete exclusive physical LIBCMT function in build/intel/mt_obj/closeall.obj (SHA256 917f9c40727e038d7cf1a82886d5473261aea4065632f0454eda8b6194a0dd6f), section 1, independently supplies the full extent 0x0064CAB3-0x0064CB34. Every non-relocation byte and PE HIGHLOW site shape agrees, full linear decoding reaches its terminal instruction, and no previously owned span overlaps. Catalogue disagreement is retained, not silently resolved by trimming error paths or padding. Original archive retention, unresolved references and runtime equivalence remain obligations; no application recovery or matching claim is granted.", "origin": "0x0064CAB3", "spans": ["0x0064CAB3-0x0064CB34"], "symbol": "__fcloseall", "unit": "build/intel/mt_obj/closeall.obj"},
//     {"evidence": "Pinned IDA9.4 entry 0x0064CB7A has catalogue end 0x0064CB8B; Ghidra12.1.2 has no matching entry. The complete exclusive physical LIBCMT function in build/intel/mt_obj/unhandld.obj (SHA256 198280f1f19e4350f7d28346a8a66eed0b063dd4adec776044ae3fa3c723e6b4), section 6, independently supplies the full extent 0x0064CB7A-0x0064CB8B. Every non-relocation byte and PE HIGHLOW site shape agrees, full linear decoding reaches its terminal instruction, and no previously owned span overlaps. Catalogue disagreement is retained, not silently resolved by trimming error paths or padding. Original archive retention, unresolved references and runtime equivalence remain obligations; no application recovery or matching claim is granted.", "origin": "0x0064CB7A", "spans": ["0x0064CB7A-0x0064CB8B"], "symbol": "?__CxxSetUnhandledExceptionFilter@@YAXXZ", "unit": "build/intel/mt_obj/unhandld.obj"},
//     {"evidence": "Pinned IDA9.4 entry 0x0064CB8B has catalogue end 0x0064CB98; Ghidra12.1.2 has no matching entry. The complete exclusive physical LIBCMT function in build/intel/mt_obj/unhandld.obj (SHA256 198280f1f19e4350f7d28346a8a66eed0b063dd4adec776044ae3fa3c723e6b4), section 8, independently supplies the full extent 0x0064CB8B-0x0064CB98. Every non-relocation byte and PE HIGHLOW site shape agrees, full linear decoding reaches its terminal instruction, and no previously owned span overlaps. Catalogue disagreement is retained, not silently resolved by trimming error paths or padding. Original archive retention, unresolved references and runtime equivalence remain obligations; no application recovery or matching claim is granted.", "origin": "0x0064CB8B", "spans": ["0x0064CB8B-0x0064CB98"], "symbol": "?__CxxRestoreUnhandledExceptionFilter@@YAXXZ", "unit": "build/intel/mt_obj/unhandld.obj"},
//     {"evidence": "Pinned IDA9.4 entry 0x0064D934 has catalogue end 0x0064D93B; Ghidra12.1.2 ends it at 0x0064D93D. The complete exclusive physical LIBCMT function in build/intel/mt_obj/crt0fp.obj (SHA256 7d3c40aa8e692436c99d2a7d669457230ffb1205f8c018523611f10e728f8537), section 1, independently supplies the full extent 0x0064D934-0x0064D93D. Every non-relocation byte and PE HIGHLOW site shape agrees, full linear decoding reaches its terminal instruction, and no previously owned span overlaps. Catalogue disagreement is retained, not silently resolved by trimming error paths or padding. Original archive retention, unresolved references and runtime equivalence remain obligations; no application recovery or matching claim is granted.", "origin": "0x0064D934", "spans": ["0x0064D934-0x0064D93D"], "symbol": "__fptrap", "unit": "build/intel/mt_obj/crt0fp.obj"},
//     {"evidence": "Pinned IDA9.4/Ghidra12.1.2 entry and complete extent agree. The exclusive physical function in pinned LIBCMT member build/intel/mt_obj/fopen.obj (SHA256 6b624198122b05a59ea114ef15ef6514b0ff6e31390f356bfb1e960dabea35f4), section 1, supplies the symbol interpretation and complete extent. Its call at 0x00645631 targets independently bound __openfile at 0x00649608; the competing __wfsopen member instead calls __wopenfile at that same original target. The physical _wopen.obj::__wopenfile alternative is 374 bytes versus the 368-byte independently bounded target span and fails native boundary verification, contradicting the narrow helper identity. The paired _fopen entry calls this __fsopen identity. Original storage, archive selection/retention and runtime equivalence remain obligations; this is dependency attribution, not application recovery or a matching claim.", "origin": "0x00645615", "spans": ["0x00645615-0x00645646"], "symbol": "__fsopen", "unit": "build/intel/mt_obj/fopen.obj"},
//     {"evidence": "Pinned IDA9.4/Ghidra12.1.2 entry and complete extent agree. The exclusive physical function in pinned LIBCMT member build/intel/mt_obj/fopen.obj (SHA256 6b624198122b05a59ea114ef15ef6514b0ff6e31390f356bfb1e960dabea35f4), section 3, supplies the symbol interpretation and complete extent. Its call at 0x00645650 targets the independently bounded __fsopen entry at 0x00645615; the paired wide family instead resolves through __wfopen to __wfsopen and fails the independently selected __openfile helper reference. Original storage, archive selection/retention and runtime equivalence remain obligations; this is dependency attribution, not application recovery or a matching claim.", "origin": "0x00645646", "spans": ["0x00645646-0x00645659"], "symbol": "_fopen", "unit": "build/intel/mt_obj/fopen.obj"},
//     {"evidence": "Pinned IDA9.4/Ghidra12.1.2 entry and complete extent agree. The exclusive physical function in pinned LIBCMT member build/intel/mt_obj/output.obj (SHA256 aaabeb2d6637972ea62f282394b45972ec6e6bdb3ac31f590da1acc7d046cf29), section 7, supplies the symbol interpretation and complete extent. Its call at 0x0064B1D8 targets independently bound _write_char at 0x0064B189; the woutput.obj alternative's helper is only 32 bytes and cannot replace that independently bounded 53-byte target. Original storage, archive selection/retention and runtime equivalence remain obligations; this is dependency attribution, not application recovery or a matching claim.", "origin": "0x0064B1BE", "spans": ["0x0064B1BE-0x0064B1EF"], "symbol": "_write_multi_char", "unit": "build/intel/mt_obj/output.obj"},
//     {"evidence": "Pinned IDA9.4/Ghidra12.1.2 entry and complete extent agree. The exclusive physical function in pinned LIBCMT member build/intel/mt_obj/open.obj (SHA256 757581b80e90ffc823121b7120e1436cc26ca8ea1e8f4f79f1070533d493985a), section 1, supplies the symbol interpretation and complete extent. Its call at 0x0064CF81 targets independently bound __sopen at 0x0064CF8A; the competing __wopen alternative calls __wsopen, whose 720-byte physical function and 80 non-relocation-byte differences contradict the narrow target span. Original storage, archive selection/retention and runtime equivalence remain obligations; this is dependency attribution, not application recovery or a matching claim.", "origin": "0x0064CF73", "spans": ["0x0064CF73-0x0064CF8A"], "symbol": "__open", "unit": "build/intel/mt_obj/open.obj"},
//     {"evidence": "Original _exit calls this entry at 0x00644E07. IDA9.4 and Ghidra12.1.2 stop at 0x00644EC4 after the ExitProcess call, but native original instructions retain POP EDI at 0x00644EC4 and RET at 0x00644EC5 before independently bound __lockexit at 0x00644EC6. Preserve this non-returning-call extent disagreement and complete historical epilogue. The unique exclusive zero-offset function in pinned LIBCMT crt0dat.obj (SHA256 48be3defdca3560f39e7d593e4dd110cb2977874227eae911a707868f722b961), section 12, covers all 165 bytes; every non-relocation byte and HIGHLOW site shape agrees without alignment omission. Exit flags, onexit/pretermination/termination table bounds and unbound system references remain obligations. Original archive selection, final-link retention/allocation and runtime equivalence are unproved; this is dependency correspondence, not application recovery or a matching claim.", "origin": "0x00644E21", "spans": ["0x00644E21-0x00644EC6"], "symbol": "_doexit", "unit": "build/intel/mt_obj/crt0dat.obj"},
//     {"evidence": "Original _fread calls this entry at 0x00646190; pinned fread.obj section 1 carries the corresponding REL32 at offset 25 to __fread_lk. IDA9.4 and Ghidra12.1.2 agree the complete 232-byte extent, including the terminal backward jump at 0x0064628D into the return epilogue. The unique exclusive zero-offset function in pinned LIBCMT fread.obj (SHA256 47c22a066b67d5016169be5db695de59e81571ebdd95c7c5b25846b21fb2099f), section 2, agrees in every non-relocation byte and has no HIGHLOW sites. Independently bound __read and __filbuf targets agree; the _memcpy provider remains ambiguous and unresolved. Original archive selection, final-link retention/allocation and runtime equivalence are unproved; this is dependency correspondence, not application recovery or a matching claim.", "origin": "0x006461A7", "spans": ["0x006461A7-0x0064628F"], "symbol": "__fread_lk", "unit": "build/intel/mt_obj/fread.obj"},
//     {"evidence": "Original __getptd calls this entry at 0x006491E3; pinned tidtable.obj section 8 carries the corresponding REL32 at offset 33 to _calloc. IDA9.4 and Ghidra12.1.2 agree the complete 141-byte extent through the backward jump at 0x00646F5B into the return epilogue. The unique exclusive zero-offset function in pinned LIBCMT calloc.obj (SHA256 955dd6918e98e24016fc53bd1d21a4bf3dae3b73407ce3ec6b16e84f422c5fb9), section 1, agrees in every non-relocation byte and all four HIGHLOW sites. Lock, small-block allocation, HeapAlloc, new-handler and memset references agree; ___sbh_threshold, __crtheap and __newmode storage remains unresolved. Original archive selection, final-link retention/allocation and runtime equivalence are unproved; this is dependency correspondence, not application recovery or a matching claim.", "origin": "0x00646ED0", "spans": ["0x00646ED0-0x00646F5D"], "symbol": "_calloc", "unit": "build/intel/mt_obj/calloc.obj"},
//     {"evidence": "Original __threadstart@4 calls this entry at 0x0064702C; pinned thread.obj section 3 carries REL32 at offset 89 to __endthread. IDA9.4 and Ghidra12.1.2 stop at 0x006470A4 after ExitThread, but native original instructions retain POP ESI at 0x006470A4 and RET at 0x006470A5 before independently bound _malloc at 0x006470A6. Preserve this non-returning-call extent disagreement and complete historical epilogue. The unique exclusive zero-offset function in pinned LIBCMT thread.obj (SHA256 5cce4c839d1764f275e326b85b388f98e40622a9f2f2030843082c9023b2e596), section 5, covers all 63 bytes; every non-relocation byte and all three HIGHLOW sites agree without alignment omission. __getptd and __freeptd references agree; __FPmtterm storage, the multiple-provider __amsg_exit and unbound system references remain obligations. Original archive selection, final-link retention/allocation and runtime equivalence are unproved; this is dependency correspondence, not application recovery or a matching claim.", "origin": "0x00647067", "spans": ["0x00647067-0x006470A6"], "symbol": "__endthread", "unit": "build/intel/mt_obj/thread.obj"},
//     {"evidence": "Original application entry 0x006260F0 calls this entry at 0x00626147 and 0x00626176. IDA9.4 and Ghidra12.1.2 agree the complete 60-byte extent ending in RET at 0x00647850 before independently bound _floor. The unique exclusive zero-offset function in pinned LIBCMT fprintf.obj (SHA256 c156b413e757a9dc6a21700eb0efbb1fdf0bb13973c9bf1e787dd13b4bd37c6d), section 1, agrees in every non-relocation byte and has no HIGHLOW sites. Independently bound stream lock/unlock and buffering helpers agree; __output remains unresolved because its complete original tail is unestablished. Original archive selection, final-link retention/allocation and runtime equivalence are unproved; this is dependency correspondence, not application recovery or a matching claim.", "origin": "0x00647815", "spans": ["0x00647815-0x00647851"], "symbol": "_fprintf", "unit": "build/intel/mt_obj/fprintf.obj"},
//     {"evidence": "Original __NMSG_WRITE calls this entry at 0x0064BF18; pinned crt0msg.obj section 23 carries the corresponding REL32 at offset 288 to ___crtMessageBoxA. IDA9.4 and Ghidra12.1.2 agree the complete 137-byte extent through the backward jump at 0x0064F09A into the return epilogue. The unique exclusive zero-offset function in pinned LIBCMT crtmbox.obj (SHA256 bce736f205a9f942f8dd695a63e9a4100046e168ca6f1f2b84a431b4e64c24c4), section 2, agrees in every non-relocation byte and all 13 HIGHLOW sites. Its three cached function-pointer globals, four literal identities and LoadLibraryA/GetProcAddress import bindings remain unresolved; no address is inferred from their operands. Original archive selection, final-link retention/allocation and runtime equivalence are unproved; this is dependency correspondence, not application recovery or a matching claim.", "origin": "0x0064F013", "spans": ["0x0064F013-0x0064F09C"], "symbol": "___crtMessageBoxA", "unit": "build/intel/mt_obj/crtmbox.obj"}
//   ]
// }
// RECOVERY_COMPONENT_END
// Pinned thread.obj section 3 references this import pointer at offset 0x32; no CRT function is bound.
// RECOVERY_IMPORT: v1 __imp__TlsSetValue@8 KERNEL32.dll name:TlsSetValue
// ORIGINAL: 0x0064D725 sub_64d725 0x0064D725-0x0064D73B BYTE_EXACT
// ORIGINAL: 0x0064D73B sub_64d73b 0x0064D73B-0x0064D751 FILE BYTE_EXACT
// ORIGINAL: 0x0064D751 sub_64d751 0x0064D751-0x0064D77E BYTE_EXACT
// ORIGINAL: 0x0064D77E sub_64d77e 0x0064D77E-0x0064D7AB BYTE_EXACT

// Historical seed notes below are inert prose, not active source metadata:
// Superseded seed src/recovered/0064d725.cpp was retired; Git preserves its source history:
// Historical seed note (inert): catalogued seed symbol hypothesis: ?sub_64d725@@YAHHH@Z (historical only; not the current toolchain symbol)
// Historical seed note (inert): the seed declared sub_64d725 as __cdecl with two int parameters and forwarded both to __ld12cvt, appending the double descriptor address 0x006A6928 as a third argument; its note cites [esp+0xc] as the evidence for two incoming int-sized parameters
// Historical seed note (inert): catalogued seed call target: 0x0064D5B9 (__ld12cvt)
// Historical seed note (inert): historical seed prose called this a byte-exact Mizuchi match, while its current parsed marker had no BYTE_EXACT or SEMANTIC token
// Superseded seed src/recovered/units/0064d73b.cpp was retired; Git preserves its source history:
// Historical seed note (inert): catalogued seed symbol hypothesis: ?sub_64d73b@@YAHHH@Z (historical only; not the current toolchain symbol)
// Historical seed note (inert): the seed body forwarded two int parameters to __ld12cvt and appended its fixed pointer 0x006A6940 (the pinned _FloatFormat offset anchor)
// Historical seed note (inert): catalogued seed call target: 0x0064D5B9 (__ld12cvt)
// Historical seed note (inert): PRESERVED UNIT - measured BYTE_EXACT.
// Historical seed note (inert): measured tier  BYTE_EXACT
// Historical seed note (inert): the preceding BYTE_EXACT statements are retained historical prose only; the parsed ORIGINAL marker had no BYTE_EXACT or SEMANTIC token
// Superseded seed src/recovered/0064d751.cpp was retired; Git preserves its source history:
// Historical seed note (inert): catalogued seed symbol hypothesis: ?sub_64d751@@YAHPAX0@Z (historical only; not the current toolchain symbol)
// Historical seed note (inert): the seed declared a two-pointer __cdecl wrapper; it called ___strgtold12 with a 12-byte local, the address of its second argument, that argument, and four zero arguments, then called sub_64d725 with the local result and first input
// Historical seed note (inert): catalogued seed call targets: 0x0064F524 (___strgtold12) and 0x0064D725 (sub_64d725)
// Superseded seed src/recovered/0064d77e.cpp was retired; Git preserves its source history:
// Historical seed note (inert): catalogued seed symbol hypothesis: ?sub_64d77e@@YAHPAX0@Z (historical only; not the current toolchain symbol)
// Historical seed note (inert): the seed declared a two-pointer __cdecl wrapper; it called ___strgtold12 with a three-DWORD local, the address of its second argument, that argument, and four zero arguments, then called sub_64d73b with the local result and first input
// Historical seed note (inert): catalogued seed call targets: 0x0064F524 (___strgtold12) and 0x0064D73B (sub_64d73b)
/*
Purpose: Retain the original CRT vector-destructor runtime identity ??_M:
         destroy `count` elements of `size` bytes back to front, with the
         runtime's __ArrayUnwind exception behavior. The handwritten
         project loop was removed after its only direct source use moved
         to a typed WaveControlGroup member array. Runtime-provider
         equivalence to the pinned image remains unqualified.

// Dependency-owned iterator identity, not a project leaf implementation.
// Preserve provider selection, relocation closure and unwind-equivalence debt.
// ORIGINAL: 0x006456E4 ??_M@YGXPAXIHP6EX0@Z@Z 0x006456E4-0x00645764 FILE BYTE_EXACT
// Historical project symbol: ?VectorDtorIterator@@YGXPAXIHP6IX0@Z@Z
// Historical project-loop location: git:8f0ece1c8d9e9543d29dbed19d7f600c48000966:src/vector_teardown.cpp; no active
// project-defined VectorDtorIterator implementation remains.
// TRIED: explicit __thiscall keyword on a free-function-pointer typedef
//            (C4234 reserved keyword); member-function-pointer/union shim
//            instead. MISMATCH #12 'and' vs 'mov' remains open.
// size      128 bytes
// prototype void (__stdcall ??_M@YGXPAXIHP6EX0@Z@Z)(void*, unsigned int size, int count, void (__thiscall *)(void*))
// callers   160   call targets   2
// kind      library
// flags     lib;frame;sp_ready;purged_ok
// calls     0x006456E4 0x00645764
// indirect  0x00645726
Return Value: n/a
Status: Complete
*/
/*
Purpose: Retain the original CRT vector-constructor runtime identity ??_L:
         construct `count` elements of `size` bytes front to back and
         unwind the constructed prefix through __ArrayUnwind if a
         constructor throws. The handwritten project loop was removed
         after its only direct source use moved to a typed
         WaveControlGroup member array. Runtime-provider equivalence to
         the pinned image remains unqualified.

// Dependency-owned iterator identity, not a project leaf implementation.
// Preserve provider selection, relocation closure and unwind-equivalence debt.
// ORIGINAL: 0x006457C2 ??_L@YGXPAXIHP6EX0@Z1@Z 0x006457C2-0x00645844 FILE BYTE_EXACT
// Historical project symbol: ?VectorCtorIterator@@YGXPAXIHP6IX0@Z1@Z
// Historical project-loop location: git:8f0ece1c8d9e9543d29dbed19d7f600c48000966:src/vector_teardown.cpp; no active
// project-defined VectorCtorIterator implementation remains.
// size      130 bytes
// prototype void (__stdcall ??_L@YGXPAXIHP6EX0@Z1@Z)(void*, unsigned int size, int count, void (__thiscall *)(void*), void (__thiscall *)(void*))
// callers   132   call targets   2
// kind      library
// flags     lib;frame;hidden;sp_ready;purged_ok
// calls     0x00645764 0x006457C2
// indirect  0x006457FD
Return Value: n/a
Status: Complete
*/
