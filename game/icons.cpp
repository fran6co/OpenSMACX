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

// Recovered interface and fixed asset contribution. This inferred source
// correspondence does not prove a historical translation-unit filename.

#define DIALOGS_DTOR_CALLED  // stand-in: see ~Dialogs in dialogs.h
#include "stdafx.h"

#include "font.h"
#include "infowin.h"
#include "sprite.h"
#include "buffer.h"
#include "graphicwin.h"
#include "palette.h"
#include "texture.h"
#include "win.h"
#include "caviar.h"
#include "pushbutton.h"
#include "flatbutton.h"
#include "gamma.h"
#include "vector.h"
#include "cursors.h"
#include "faction.h"
#include "alpha.h"
#include "game.h"
#include "veh.h"
#include "mapwin.h"
#include "interface_palette.h"
#include "basepop.h"
#include "newtechwin.h"
#include "maininterface.h"
#include "text.h"
#include "worldwin.h"
#include <vfw.h>

typedef unsigned char VoxelRow[256];

static void extract_interface_box_sprite(Sprite &sprite, int x, int y, int width, int height) {
    sprite.extract(&PcxParseTemp1Surface, WinFillColour,
                   x, y, width, height, nullptr);
}

// Lifetime rationales retain earlier donor-object observations. The symbol
// facts below select the current emitted helpers, qualified through each
// real object, CRT entry, atexit registration and paired cleanup. The
// selected cohort order agrees with the pinned receiver sequence; full
// linked retention, array effects and runtime acceptance remain separate.
// Object names in this unit are inferred, not original: each describes the
// asset and is chosen so VC6's name-hashed storage order gives the image's.

// Typed asset storage follows its pinned CRT receiver order. This is
// source correspondence, not proof of historical filenames or full-link order.
// RECOVERY_OBJECT: v4 0x00798668 0x00798BF0 ?g_PCX_PARSE_TEMP_BUFFER1@@3VBuffer@@A 0x00454FC0 target ?PcxParseTemp1Surface@@3VBuffer@@A
Buffer PcxParseTemp1Surface;

// ORIGINAL: 0x00455F10 ??0FactionArt@@QAE@XZ 0x00455F10-0x0045600B;0x00654ED0-0x00654F71 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Earlier observation in the retired donor/seed: Retained seed src/recovered/units/00455f10.cpp supplies the original identity and both main/cleanup spans; complete original audit confirms the same member groups and their forward/reverse order.", "Original constructor455F10 and destructor456010 cover24 base Sprites,2 council logos,six individual Sprites,3 small report logos,2 report logos; current FactionArt declaration owns those objects with0x65C total extent.", "Original CRT6820B4 selects44CC50, which constructs8 elements at78E978 and registers44CC80 for reverse teardown. The compiled lifecycle is observed, but this binding is not a byte, exception-equivalence or linked-startup claim."], "reason": "Original FactionArt member construction/destruction has no additional application statements. Genuine C++ members own normal and partial-construction cleanup; the empty user body is not an unfinished placeholder."}
inline FactionArt::FactionArt() {}

// ORIGINAL: 0x00456010 ??1FactionArt@@QAE@XZ 0x00456010-0x004560FC;0x00654F80-0x00655021 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Earlier observation in the retired donor/seed: Retained seed src/recovered/units/00456010.cpp supplies the original identity and both main/cleanup spans; complete original audit confirms the same member groups and their forward/reverse order.", "Original constructor455F10 and destructor456010 cover24 base Sprites,2 council logos,six individual Sprites,3 small report logos,2 report logos; current FactionArt declaration owns those objects with0x65C total extent.", "Original CRT6820B4 selects44CC50, which constructs8 elements at78E978 and registers44CC80 for reverse teardown. The compiled lifecycle is observed, but this binding is not a byte, exception-equivalence or linked-startup claim."], "reason": "Original FactionArt member construction/destruction has no additional application statements. Genuine C++ members own normal and partial-construction cleanup; the empty user body is not an unfinished placeholder."}
inline FactionArt::~FactionArt() {}

// RECOVERY_OBJECT: v4 0x0078E978 0x00791C58 ?FactionsArt@@3PAUFactionArt@@A 0x00455F10 target ?FactionsImagesTable@@3PAUFactionArt@@A
FactionArt FactionsImagesTable[MaxPlayerNum];

// RECOVERY_OBJECT: v4 0x007794D8 0x0077955C ?g_IFACE_CLOSE_X_SPRITES@@3PAVSprite@@A 0x004DB080 target ?UiCloseXSprites@@3PAVSprite@@A
Sprite UiCloseXSprites[3];

// The extraction grid identifies four corners and four edges per style.
// Names are inferred from the grid and VC6 storage order.
// RECOVERY_OBJECT: v4 0x007AC290 0x007ACB54 ?g_IFACE_BOX_SPRITES1@@3PAVSprite@@A 0x00453A70 target ?TopLeftPanelRimImages@@3PAVSprite@@A
Sprite TopLeftPanelRimImages[51];

// RECOVERY_OBJECT: v4 0x0076DC98 0x0076E55C ?g_IFACE_BOX_SPRITES2@@3PAVSprite@@A 0x00453A70 target ?TopRightFrameBorderImages@@3PAVSprite@@A
Sprite TopRightFrameBorderImages[51];

// RECOVERY_OBJECT: v4 0x0078AE58 0x0078B71C ?g_IFACE_BOX_SPRITES3@@3PAVSprite@@A 0x00453A70 target ?BottomLeftBoxBorderImages@@3PAVSprite@@A
Sprite BottomLeftBoxBorderImages[51];

// RECOVERY_OBJECT: v4 0x0078CC60 0x0078D524 ?g_IFACE_BOX_SPRITES4@@3PAVSprite@@A 0x00453A70 target ?BottomBoxRightBorderImages@@3PAVSprite@@A
Sprite BottomBoxRightBorderImages[51];

// RECOVERY_OBJECT: v4 0x00779CB0 0x0077A574 ?g_IFACE_BOX_SPRITES5@@3PAVSprite@@A 0x00453A70 target ?TopBoxFrameArt@@3PAVSprite@@A
Sprite TopBoxFrameArt[51];

// RECOVERY_OBJECT: v4 0x007A6978 0x007A723C ?g_IFACE_BOX_SPRITES6@@3PAVSprite@@A 0x00453A70 target ?LowerFrameBorderPieces@@3PAVSprite@@A
Sprite LowerFrameBorderPieces[51];

// RECOVERY_OBJECT: v4 0x0078E0A0 0x0078E964 ?g_IFACE_BOX_SPRITES7@@3PAVSprite@@A 0x00453A70 target ?BoxLeftBorderImages@@3PAVSprite@@A
Sprite BoxLeftBorderImages[51];

// RECOVERY_OBJECT: v4 0x0075B950 0x0075C214 ?g_IFACE_BOX_SPRITES8@@3PAVSprite@@A 0x00453A70 target ?RightBoxRimPictures@@3PAVSprite@@A
Sprite RightBoxRimPictures[51];

// This mask bank and the six large color-table banks below are interleaved
// with individual artwork in the image. Their inferred names reflect usage
// and the order VC6 gives uninitialized globals, not original spellings.
// RECOVERY_OBJECT: v4 0x0075C218 0x0076DC30 ?g_IFACE_BOX_SPRITE_BUFFERS@@3PAVBuffer@@A 0x00453A70 target ?BorderUiMaskBuffers@@3PAVBuffer@@A
Buffer BorderUiMaskBuffers[51];

// RECOVERY_OBJECT: v4 0x007921E8 0x00792214 ?g_IFACE_STD_POPUPS_TOP_LEFT_SPRITE@@3VSprite@@A 0x00453A70 target ?StdPopupsTopLeftIcon@@3VSprite@@A
Sprite StdPopupsTopLeftIcon;

// RECOVERY_OBJECT: v4 0x00779478 0x007794A4 ?g_IFACE_STD_POPUPS_TOP_RIGHT_SPRITE@@3VSprite@@A 0x00453A70 target ?PopupTopRightPicture@@3VSprite@@A
Sprite PopupTopRightPicture;

// RECOVERY_OBJECT: v4 0x007AC1C0 0x007AC1EC ?g_IFACE_STD_POPUPS_BOT_LEFT_SPRITE@@3VSprite@@A 0x00453A70 target ?IfaceStandardDialogBottomLeftTile@@3VSprite@@A
Sprite IfaceStandardDialogBottomLeftTile;

// RECOVERY_OBJECT: v4 0x007AB400 0x007AB42C ?g_IFACE_STD_POPUPS_BOT_RIGHT_SPRITE@@3VSprite@@A 0x00453A70 target ?PopupBottomRightSprite@@3VSprite@@A
Sprite PopupBottomRightSprite;

// RECOVERY_OBJECT: v4 0x007793F0 0x0077941C ?g_IFACE_STD_POPUPS_TOP_MID_SPRITE@@3VSprite@@A 0x00453A70 target ?IfaceStandardPopupTopMiddleImage@@3VSprite@@A
Sprite IfaceStandardPopupTopMiddleImage;

// RECOVERY_OBJECT: v4 0x007871D0 0x007871FC ?g_IFACE_STD_POPUPS_BOT_MID_SPRITE@@3VSprite@@A 0x00453A70 target ?PopupBottomMiddleSprite@@3VSprite@@A
Sprite PopupBottomMiddleSprite;

// RECOVERY_OBJECT: v4 0x007ACFB0 0x007ACFDC ?g_IFACE_STD_POPUPS_MID_LEFT_SPRITE@@3VSprite@@A 0x00453A70 target ?WindowStandardDialogMiddleLeftImage@@3VSprite@@A
Sprite WindowStandardDialogMiddleLeftImage;

// RECOVERY_OBJECT: v4 0x0075B058 0x0075B084 ?g_IFACE_STD_POPUPS_MID_RIGHT_SPRITE@@3VSprite@@A 0x00453A70 target ?PopupCentreRightSprite@@3VSprite@@A
Sprite PopupCentreRightSprite;

// RECOVERY_OBJECT: v4 0x0077AA70 0x0077AFF8 ?g_IFACE_STD_POPUPS_MIDDLE_BUFFER@@3VBuffer@@A 0x00453A70 target ?StandardPopupMiddleImage@@3VBuffer@@A
Buffer StandardPopupMiddleImage;

// RECOVERY_OBJECT: v4 0x00791D68 ?g_UNUSED_CAVIARDATA_VAR1@@3UCaviarData@@A target ?ExtraModel1@@3UCaviarData@@A
CaviarData ExtraModel1;  // 0x00791D68

// RECOVERY_OBJECT: v4 0x007ACCA0 ?g_SSF_CAVIARDATA@@3UCaviarData@@A target ?SsfVoxelPart@@3UCaviarData@@A
CaviarData SsfVoxelPart;  // 0x007ACCA0

// RECOVERY_OBJECT: v4 0x0079A6A0 ?g_SDP_CAVIARDATA@@3UCaviarData@@A target ?UnitSdpPart@@3UCaviarData@@A
CaviarData UnitSdpPart;  // 0x0079A6A0

// RECOVERY_OBJECT: v4 0x00787E48 ?g_SAS_CAVIARDATA@@3UCaviarData@@A target ?CaviarObjectSas@@3UCaviarData@@A
CaviarData CaviarObjectSas;  // 0x00787E48

// RECOVERY_OBJECT: v4 0x00799228 ?g_SCD_CAVIARDATA@@3UCaviarData@@A target ?UnitSCDVoxelModel@@3UCaviarData@@A
CaviarData UnitSCDVoxelModel;  // 0x00799228

// Extent: compiled sizeof 0xc; next mapped object 0x007ACCA0, gap unreferenced.
// RECOVERY_OBJECT: v4 0x007ACC90 0x007ACC9C ?g_SCJ_CAVIARDATA@@3UCaviarData@@A 0x0044D260 target ?UnitScjVoxelObject@@3UCaviarData@@A
CaviarData UnitScjVoxelObject;  // 0x007ACC90

// RECOVERY_OBJECT: v1 0x0077A578 ?g_SAGS_CAVIARDATA@@3UCaviarData@@A
CaviarData g_SAGS_CAVIARDATA;  // 0x0077A578

// RECOVERY_OBJECT: v4 0x0079A6B0 ?g_SFT_CAVIARDATA@@3UCaviarData@@A target ?SftVoxelObject@@3UCaviarData@@A
CaviarData SftVoxelObject;  // 0x0079A6B0

// RECOVERY_OBJECT: v4 0x007765B0 ?g_VHR_CAVIARDATA1@@3UCaviarData@@A target ?UnitVhrCaviar1@@3UCaviarData@@A
CaviarData UnitVhrCaviar1;  // 0x007765B0

// Extent: compiled sizeof 0xc; next mapped object 0x0078A5F0, gap unreferenced.
// RECOVERY_OBJECT: v4 0x0078A5E0 0x0078A5EC ?g_SHT_CAVIARDATA@@3UCaviarData@@A 0x0044D320 target ?ShtCvr@@3UCaviarData@@A
CaviarData ShtCvr;  // 0x0078A5E0

// RECOVERY_OBJECT: v4 0x0078A300 ?g_SRB_CAVIARDATA@@3UCaviarData@@A target ?SrbVoxelObject@@3UCaviarData@@A
CaviarData SrbVoxelObject;  // 0x0078A300

// RECOVERY_OBJECT: v4 0x007AC030 ?g_ASAS_CAVIARDATA@@3UCaviarData@@A target ?AsasShape@@3UCaviarData@@A
CaviarData AsasShape;  // 0x007AC030

// Extent: compiled sizeof 0xc; next mapped object 0x007ACCD0, gap unreferenced.
// RECOVERY_OBJECT: v4 0x007ACCC0 0x007ACCCC ?g_RESLASER_CAVIARDATA@@3UCaviarData@@A 0x0044D3B0 target ?VoxReslaser@@3UCaviarData@@A
CaviarData VoxReslaser;  // 0x007ACCC0

// Extent: compiled sizeof 0xc; next mapped object 0x007A7910, gap unreferenced.
// RECOVERY_OBJECT: v4 0x007A7900 0x007A790C ?g_RESBOLT_CAVIARDATA@@3UCaviarData@@A 0x0044D3E0 target ?ResboltVoxelModel@@3UCaviarData@@A
CaviarData ResboltVoxelModel;  // 0x007A7900

// Extent: compiled sizeof 0xc; next mapped object 0x007ACC20, gap unreferenced.
// RECOVERY_OBJECT: v4 0x007ACC10 0x007ACC1C ?g_FUNLOAD_CAVIARDATA@@3UCaviarData@@A 0x00432DE5 target ?UnitFUNLOADVox@@3UCaviarData@@A
CaviarData UnitFUNLOADVox;  // 0x007ACC10

// Extent: compiled sizeof 0xc; next mapped object 0x00788038, gap unreferenced.
// RECOVERY_OBJECT: v4 0x00788028 0x00788034 ?g_TECLOAD_CAVIARDATA@@3UCaviarData@@A 0x00432DB7 target ?ModelTecload@@3UCaviarData@@A
CaviarData ModelTecload;  // 0x00788028

// RECOVERY_OBJECT: v4 0x00799E38 ?g_SP_DISSWAVE_CAVIARDATA@@3UCaviarData@@A target ?SpDisswaveModelData@@3UCaviarData@@A
CaviarData SpDisswaveModelData;  // 0x00799E38

// RECOVERY_OBJECT: v4 0x007792A0 ?g_SP_MARINED_CAVIARDATA@@3UCaviarData@@A target ?SpMarinedModelData@@3UCaviarData@@A
CaviarData SpMarinedModelData;  // 0x007792A0

// RECOVERY_OBJECT: v4 0x0075AEF0 ?g_SP_NANOO_CAVIARDATA@@3UCaviarData@@A target ?UnitSPNANOOVoxelModel@@3UCaviarData@@A
CaviarData UnitSPNANOOVoxelModel;  // 0x0075AEF0

// RECOVERY_OBJECT: v4 0x007AD130 ?g_SP_SOPORIFIC_CAVIARDATA@@3UCaviarData@@A target ?UnitSpSoporificCaviar@@3UCaviarData@@A
CaviarData UnitSpSoporificCaviar;  // 0x007AD130

// Extent: compiled sizeof 0xc; next mapped object 0x007AD050, gap unreferenced.
// RECOVERY_OBJECT: v4 0x007AD040 0x007AD04C ?g_AA01_CAVIARDATA@@3UCaviarData@@A 0x0044D530 target ?AA01Cvr@@3UCaviarData@@A
CaviarData AA01Cvr;  // 0x007AD040

// Extent: compiled sizeof 0xc; next mapped object 0x0075AFD0, gap unreferenced.
// RECOVERY_OBJECT: v4 0x0075AFC0 0x0075AFCC ?g_AA_ROVER_CAVIARDATA@@3UCaviarData@@A 0x0044D560 target ?VehAaRoverCaviar@@3UCaviarData@@A
CaviarData VehAaRoverCaviar;  // 0x0075AFC0

// Extent: compiled sizeof 0x18; next mapped object at 0x007792A0.
// RECOVERY_OBJECT: v4 0x00779288 0x007792A0 ?g_AA_WING_CAVIARDATA@@3PAUCaviarData@@A 0x0044D59E target ?AaWingCaviar@@3PAUCaviarData@@A
CaviarData AaWingCaviar[2];  // 0x00779288, 0xc stride

// Extent: compiled sizeof 0x30; next mapped object at 0x0078A640.
// RECOVERY_OBJECT: v4 0x0078A610 0x0078A640 ?g_ACP_CAVIARDATA@@3PAUCaviarData@@A 0x0044D5EE target ?CaviarModelAcp@@3PAUCaviarData@@A
CaviarData CaviarModelAcp[4];  // 0x0078A610, 0xc stride

// Extent: compiled sizeof 0xc; next mapped object 0x0079A700, gap unreferenced.
// RECOVERY_OBJECT: v4 0x0079A6F0 0x0079A6FC ?g_AX_CAVIARDATA@@3UCaviarData@@A 0x0044D630 target ?ObjectUnitAx@@3UCaviarData@@A
CaviarData ObjectUnitAx;  // 0x0079A6F0

// Extent: compiled sizeof 0xc; next mapped object 0x00789A60, gap unreferenced.
// RECOVERY_OBJECT: v4 0x00789A50 0x00789A5C ?g_AA_CAVIARDATA@@3UCaviarData@@A 0x004242AB target ?VehAAPart@@3UCaviarData@@A
CaviarData VehAAPart;  // 0x00789A50

// Extent: compiled sizeof 0xc; next mapped object 0x0078A610, gap unreferenced.
// RECOVERY_OBJECT: v4 0x0078A600 0x0078A60C ?g_ACOLPOD_CAVIARDATA@@3UCaviarData@@A 0x0044D690 target ?CaviarModelAcolpod@@3UCaviarData@@A
CaviarData CaviarModelAcolpod;  // 0x0078A600

// Extent: compiled sizeof 0xc; next mapped object 0x00787E70, gap unreferenced.
// RECOVERY_OBJECT: v4 0x00787E60 0x00787E6C ?g_AT_CAVIARDATA@@3UCaviarData@@A 0x0044D6C0 target ?VoxelShapeUnitAt@@3UCaviarData@@A
CaviarData VoxelShapeUnitAt;  // 0x00787E60

// Extent: compiled sizeof 0xc; next mapped object 0x007880D0, gap unreferenced.
// RECOVERY_OBJECT: v4 0x007880C0 0x007880CC ?g_VTA_CAVIARDATA@@3UCaviarData@@A 0x0044D6F0 target ?VTACaviarModel@@3UCaviarData@@A
CaviarData VTACaviarModel;  // 0x007880C0

// Extent: compiled sizeof 0xc; next mapped object 0x007ABFD0, gap unreferenced.
// RECOVERY_OBJECT: v4 0x007ABFC0 0x007ABFCC ?g_ATP_CAVIARDATA@@3UCaviarData@@A 0x0044D720 target ?AtpVoxelData@@3UCaviarData@@A
CaviarData AtpVoxelData;  // 0x007ABFC0

// RECOVERY_OBJECT: v4 0x0078A510 ?g_SSFA_CAVIARDATA@@3UCaviarData@@A target ?CvrDataSSFA@@3UCaviarData@@A
CaviarData CvrDataSSFA;  // 0x0078A510

// RECOVERY_OBJECT: v4 0x0079A640 ?g_SFTA_CAVIARDATA@@3UCaviarData@@A target ?VoxelVehSfta@@3UCaviarData@@A
CaviarData VoxelVehSfta;  // 0x0079A640

// RECOVERY_OBJECT: v4 0x007871C0 ?g_VW00_CAVIARDATA@@3UCaviarData@@A target ?Vw00VoxelPart@@3UCaviarData@@A
CaviarData Vw00VoxelPart;  // 0x007871C0

// Extent: compiled sizeof 0xc; next mapped object 0x0079A710, gap unreferenced.
// RECOVERY_OBJECT: v4 0x0079A700 0x0079A70C ?g_VIPTAWL_CAVIARDATA@@3UCaviarData@@A 0x0044D7E0 target ?ViptawlCaviarModel@@3UCaviarData@@A
CaviarData ViptawlCaviarModel;  // 0x0079A700

// Extent: compiled sizeof 0xc; next mapped object 0x007AB400, gap unreferenced.
// RECOVERY_OBJECT: v4 0x007AB3F0 0x007AB3FC ?g_VIPTASGN_CAVIARDATA@@3UCaviarData@@A 0x0044D810 target ?ObjectDataViptasgn@@3UCaviarData@@A
CaviarData ObjectDataViptasgn;  // 0x007AB3F0

// Extent: compiled sizeof 0xc; next mapped object 0x007795B0, gap unreferenced.
// RECOVERY_OBJECT: v4 0x007795A0 0x007795AC ?g_VIPTAPSI_CAVIARDATA@@3UCaviarData@@A 0x0044D840 target ?ViptapsiObj@@3UCaviarData@@A
CaviarData ViptapsiObj;  // 0x007795A0

// RECOVERY_OBJECT: v4 0x00799628 ?g_VIPTR_CAVIARDATA@@3PAUCaviarData@@A target ?VehViptrVoxelObj@@3PAUCaviarData@@A
CaviarData VehViptrVoxelObj[4];  // 0x00799628, 0xc stride

// Extent: compiled sizeof 0x18; next mapped object at 0x007791E8.
// RECOVERY_OBJECT: v4 0x007791D0 0x007791E8 ?g_VIPTA_CAVIARDATA@@3PAUCaviarData@@A 0x0044D8CE target ?VehicleVIPTAModel@@3PAUCaviarData@@A
CaviarData VehicleVIPTAModel[2];  // 0x007791D0, 0xc stride

// Extent: compiled sizeof 0xc; next mapped object 0x0078A510, gap unreferenced.
// RECOVERY_OBJECT: v4 0x0078A500 0x0078A50C ?g_PTMOD_CAVIARDATA@@3UCaviarData@@A 0x0044D910 target ?PtmodCaviarModel@@3UCaviarData@@A
CaviarData PtmodCaviarModel;  // 0x0078A500

// Extent: compiled sizeof 0xc; next mapped object 0x00779240, gap unreferenced.
// RECOVERY_OBJECT: v4 0x00779230 0x0077923C ?g_VB_CAVIARDATA@@3UCaviarData@@A 0x0044D940 target ?VbCaviar@@3UCaviarData@@A
CaviarData VbCaviar;  // 0x00779230

// Extent: compiled sizeof 0xc; next mapped object 0x0078E978, gap unreferenced.
// RECOVERY_OBJECT: v4 0x0078E968 0x0078E974 ?g_VBP_CAVIARDATA@@3UCaviarData@@A 0x00423422 target ?VbpCaviarData@@3UCaviarData@@A
CaviarData VbpCaviarData;

// Extent: compiled sizeof 0xc; next mapped object 0x0075AEE0, gap unreferenced.
// RECOVERY_OBJECT: v4 0x0075AED0 0x0075AEDC ?g_VGMC_CAVIARDATA@@3UCaviarData@@A 0x0044D9A0 target ?UnitVgmcShape@@3UCaviarData@@A
CaviarData UnitVgmcShape;  // 0x0075AED0

// Extent: compiled sizeof 0xc; no image references to the following 0x24 bytes.
// RECOVERY_OBJECT: v4 0x0076EBE0 0x0076EBEC ?g_VGMCP_CAVIARDATA@@3UCaviarData@@A 0x0044D9D0 target ?VoxelDataVgmcp@@3UCaviarData@@A
CaviarData VoxelDataVgmcp;  // 0x0076EBE0

// Extent: compiled sizeof 0xc; next mapped object 0x0075B858, gap unreferenced.
// RECOVERY_OBJECT: v4 0x0075B848 0x0075B854 ?g_VLIGHTS_CAVIARDATA@@3UCaviarData@@A 0x0044DA00 target ?VlightsVoxelModel@@3UCaviarData@@A
CaviarData VlightsVoxelModel;  // 0x0075B848

// Extent: compiled sizeof 0xc; next mapped object 0x007592E0, gap unreferenced.
// RECOVERY_OBJECT: v4 0x007592D0 0x007592DC ?g_VPT_CAVIARDATA@@3UCaviarData@@A 0x0044DA30 target ?VoxelModelVpt@@3UCaviarData@@A
CaviarData VoxelModelVpt;  // 0x007592D0

// Extent: compiled sizeof 0xc; next mapped object 0x0075AF10, gap unreferenced.
// RECOVERY_OBJECT: v4 0x0075AF00 0x0075AF0C ?g_A_CAVIARDATA@@3UCaviarData@@A 0x0044DA60 target ?AModel@@3UCaviarData@@A
CaviarData AModel;  // 0x0075AF00

// Extent: compiled sizeof 0xc; next mapped object 0x0078A4A0, gap unreferenced.
// RECOVERY_OBJECT: v4 0x0078A490 0x0078A49C ?g_APWALL_CAVIARDATA@@3UCaviarData@@A 0x0044DA90 target ?CaviarApwall@@3UCaviarData@@A
CaviarData CaviarApwall;  // 0x0078A490

// Extent: compiled sizeof 0xc; next mapped object 0x007AD130, gap unreferenced.
// RECOVERY_OBJECT: v4 0x007AD120 0x007AD12C ?g_ASGEN_CAVIARDATA@@3UCaviarData@@A 0x0044DAC0 target ?ASGENVoxelPart@@3UCaviarData@@A
CaviarData ASGENVoxelPart;  // 0x007AD120

// Extent: compiled sizeof 0xc; next mapped object 0x007ACCC0, gap unreferenced.
// RECOVERY_OBJECT: v4 0x007ACCB0 0x007ACCBC ?g_APSID_CAVIARDATA@@3UCaviarData@@A 0x0044DAF0 target ?ApsidVoxelModel@@3UCaviarData@@A
CaviarData ApsidVoxelModel;  // 0x007ACCB0

// Extent: compiled sizeof 0xc; next mapped object 0x007AD0F0, gap unreferenced.
// RECOVERY_OBJECT: v4 0x007AD0E0 0x007AD0EC ?g_VA01_CAVIARDATA@@3UCaviarData@@A 0x0044DB20 target ?VehVA01CvrModel@@3UCaviarData@@A
CaviarData VehVA01CvrModel;  // 0x007AD0E0

// RECOVERY_OBJECT: v4 0x0076E560 ?g_VR_CAVIARDATA@@3PAUCaviarData@@A target ?VehicleVRObject@@3PAUCaviarData@@A
CaviarData VehicleVRObject[4];  // 0x0076E560, 0xc stride

// RECOVERY_OBJECT: v4 0x00779560 ?g_VHR_CAVIARDATA2@@3UCaviarData@@A target ?PartVHR2@@3UCaviarData@@A
CaviarData PartVHR2;  // 0x00779560

// Extent: compiled sizeof 0x30; next mapped object at 0x0075ADE8.
// RECOVERY_OBJECT: v4 0x0075ADB8 0x0075ADE8 ?g_VRC_CAVIARDATA@@3PAUCaviarData@@A 0x0044DBDE target ?VehVrcModel@@3PAUCaviarData@@A
CaviarData VehVrcModel[4];  // 0x0075ADB8, 0xc stride

// Extent: compiled sizeof 0xc; next mapped object 0x0078B750, gap unreferenced.
// RECOVERY_OBJECT: v4 0x0078B740 0x0078B74C ?g_VI_CAVIARDATA@@3UCaviarData@@A 0x0044DC20 target ?VoxelVi@@3UCaviarData@@A
CaviarData VoxelVi;  // 0x0078B740

// Extent: compiled sizeof 0xc; next mapped object 0x0077A5C8, gap unreferenced.
// RECOVERY_OBJECT: v4 0x0077A5B8 0x0077A5C4 ?g_VGMT_CAVIARDATA@@3UCaviarData@@A 0x0044DC50 target ?VGMTCaviar@@3UCaviarData@@A
CaviarData VGMTCaviar;  // 0x0077A5B8

// Extent: compiled sizeof 0xc; next mapped object 0x0078B730, gap unreferenced.
// RECOVERY_OBJECT: v4 0x0078B720 0x0078B72C ?g_VGMTP_CAVIARDATA@@3UCaviarData@@A 0x0044DC80 target ?VgmtpVoxelShape@@3UCaviarData@@A
CaviarData VgmtpVoxelShape;  // 0x0078B720

// RECOVERY_OBJECT: v4 0x007ACF90 ?g_UNUSED_CAVIARDATA_VAR2@@3UCaviarData@@A target ?VoxelModelUnused2@@3UCaviarData@@A
CaviarData VoxelModelUnused2;  // 0x007ACF90

// Extent: compiled sizeof 0xc; next mapped object 0x007796B0, gap unreferenced.
// RECOVERY_OBJECT: v4 0x007796A0 0x007796AC ?g_VWNTU_CAVIARDATA@@3UCaviarData@@A 0x0044DCE0 target ?VwntuVoxelData@@3UCaviarData@@A
CaviarData VwntuVoxelData;  // 0x007796A0

// Extent: compiled sizeof 0xc; next mapped object 0x0075AD88, gap unreferenced.
// RECOVERY_OBJECT: v4 0x0075AD78 0x0075AD84 ?g_VT_CAVIARDATA@@3UCaviarData@@A 0x0044DD10 target ?VtVoxelModel@@3UCaviarData@@A
CaviarData VtVoxelModel;  // 0x0075AD78

// Extent: compiled sizeof 0xc; next mapped object 0x007ACD70, gap unreferenced.
// RECOVERY_OBJECT: v4 0x007ACD60 0x007ACD6C ?g_DROP_CAVIARDATA@@3UCaviarData@@A 0x0044DD40 target ?CaviarDROP@@3UCaviarData@@A
CaviarData CaviarDROP;  // 0x007ACD60

// Extent: compiled sizeof 0xc; next mapped object 0x0076EBE0, gap unreferenced.
// RECOVERY_OBJECT: v4 0x0076EBD0 0x0076EBDC ?g_DROPLET_CAVIARDATA@@3UCaviarData@@A 0x0044DD70 target ?DROPLETCaviar@@3UCaviarData@@A
CaviarData DROPLETCaviar;  // 0x0076EBD0

// Extent: compiled sizeof 0xc; next mapped object 0x007AD180, gap unreferenced.
// RECOVERY_OBJECT: v4 0x007AD170 0x007AD17C ?g_VCL_CAVIARDATA@@3UCaviarData@@A 0x0044DDA0 target ?VclVoxelPart@@3UCaviarData@@A
CaviarData VclVoxelPart;  // 0x007AD170

// RECOVERY_OBJECT: v4 0x007795F0 ?g_UNUSED_CAVIARDATA_VAR3@@3PAUCaviarData@@A target ?ReservedUnitVoxel3@@3PAUCaviarData@@A
CaviarData ReservedUnitVoxel3[2];  // 0x007795F0, 0xc stride

// Extent: compiled sizeof 0xc; next mapped object 0x00789B68, gap unreferenced.
// RECOVERY_OBJECT: v4 0x00789B58 0x00789B64 ?g_VCLT00_CAVIARDATA@@3UCaviarData@@A 0x0044DE20 target ?VoxVclt00@@3UCaviarData@@A
CaviarData VoxVclt00;  // 0x00789B58

// Extent: compiled sizeof 0xc; next mapped object 0x00779618, gap unreferenced.
// RECOVERY_OBJECT: v4 0x00779608 0x00779614 ?g_VHT_VBP_CAVIARDATA@@3UCaviarData@@A 0x0044DE50 target ?VHTVBPObject@@3UCaviarData@@A
CaviarData VHTVBPObject;  // 0x00779608

// Extent: compiled sizeof 0xc; next mapped object 0x0078A650, gap unreferenced.
// RECOVERY_OBJECT: v4 0x0078A640 0x0078A64C ?g_VHTP_CAVIARDATA@@3UCaviarData@@A 0x0044DE80 target ?VhtpMesh@@3UCaviarData@@A
CaviarData VhtpMesh;  // 0x0078A640

// Extent: compiled sizeof 0x18; next mapped object at 0x00779660.
// RECOVERY_OBJECT: v4 0x00779648 0x00779660 ?g_VHTA0_CAVIARDATA@@3PAUCaviarData@@A 0x0044DEBE target ?UnitVhta0Voxel@@3PAUCaviarData@@A
CaviarData UnitVhta0Voxel[2];  // 0x00779648, 0xc stride

// Extent: compiled sizeof 0xc; next mapped object 0x00759320, gap unreferenced.
// RECOVERY_OBJECT: v4 0x00759310 0x0075931C ?g_VHTTP_CAVIARDATA@@3UCaviarData@@A 0x0044DF00 target ?UnitVhttpModelObj@@3UCaviarData@@A
CaviarData UnitVhttpModelObj;  // 0x00759310

// Extent: compiled sizeof 0x24; next mapped object 0x0078B778, gap unreferenced.
// RECOVERY_OBJECT: v4 0x0078B750 0x0078B774 ?g_VHTTPA0_CAVIARDATA@@3PAUCaviarData@@A 0x0044DF3E target ?Vhttpa0Caviar@@3PAUCaviarData@@A
CaviarData Vhttpa0Caviar[3];  // 0x0078B750, 0xc stride

// Extent: compiled sizeof 0xc; next mapped object 0x007A6830, gap unreferenced.
// RECOVERY_OBJECT: v4 0x007A6820 0x007A682C ?g_VSP_CAVIARDATA@@3UCaviarData@@A 0x0044DF80 target ?VSPModelData@@3UCaviarData@@A
CaviarData VSPModelData;  // 0x007A6820

// Extent: compiled sizeof 0x18; next mapped object at 0x00779288.
// RECOVERY_OBJECT: v4 0x00779270 0x00779288 ?g_VSPA0_CAVIARDATA@@3PAUCaviarData@@A 0x0044DFBE target ?VSPA0Model@@3PAUCaviarData@@A
CaviarData VSPA0Model[2];  // 0x00779270, 0xc stride

// Extent: compiled sizeof 0xc; next mapped object 0x007A72A0, gap unreferenced.
// RECOVERY_OBJECT: v4 0x007A7290 0x007A729C ?g_VSPTF_CAVIARDATA@@3UCaviarData@@A 0x0044E000 target ?CvrVSPTF@@3UCaviarData@@A
CaviarData CvrVSPTF;  // 0x007A7290

// Extent: compiled sizeof 0xc; next mapped object 0x007A7290, gap unreferenced.
// RECOVERY_OBJECT: v4 0x007A7280 0x007A728C ?g_VSPTB_CAVIARDATA@@3UCaviarData@@A 0x0044E030 target ?VehVSPTBCaviarObj@@3UCaviarData@@A
CaviarData VehVSPTBCaviarObj;  // 0x007A7280

// Extent: compiled sizeof 0xc; next mapped object 0x007ACC60, gap unreferenced.
// RECOVERY_OBJECT: v4 0x007ACC50 0x007ACC5C ?g_VFL_CAVIARDATA@@3UCaviarData@@A 0x0044E060 target ?VehVflVoxelObject@@3UCaviarData@@A
CaviarData VehVflVoxelObject;  // 0x007ACC50

// Extent: compiled sizeof 0xc; next mapped object 0x007A7250, gap unreferenced.
// RECOVERY_OBJECT: v4 0x007A7240 0x007A724C ?g_VGS_CAVIARDATA@@3UCaviarData@@A 0x0044E090 target ?CaviarVehVGS@@3UCaviarData@@A
CaviarData CaviarVehVGS;  // 0x007A7240

// Extent: compiled sizeof 0xc; next mapped object 0x00798C00, gap unreferenced.
// RECOVERY_OBJECT: v4 0x00798BF0 0x00798BFC ?g_VGSP_CAVIARDATA@@3UCaviarData@@A 0x0044E0C0 target ?VGSPVoxel@@3UCaviarData@@A
CaviarData VGSPVoxel;  // 0x00798BF0

// Extent: compiled sizeof 0xc; next mapped object 0x007795C0, gap unreferenced.
// RECOVERY_OBJECT: v4 0x007795B0 0x007795BC ?g_VJTP_CAVIARDATA@@3UCaviarData@@A 0x0044E0F0 target ?VJTPCaviar@@3UCaviarData@@A
CaviarData VJTPCaviar;  // 0x007795B0

// Extent: compiled sizeof 0x18; next mapped object at 0x0078A2D0.
// RECOVERY_OBJECT: v4 0x0078A2B8 0x0078A2D0 ?g_VJT0_CAVIARDATA@@3PAUCaviarData@@A 0x0044E12E target ?Vjt0Voxel@@3PAUCaviarData@@A
CaviarData Vjt0Voxel[2];  // 0x0078A2B8, 0xc stride

// Extent: compiled sizeof 0xc; next mapped object 0x0075AEF0, gap unreferenced.
// RECOVERY_OBJECT: v2 0x0075AEE0 0x0075AEEC ?g_VCU_CAVIARDATA@@3UCaviarData@@A 0x0044E170
CaviarData g_VCU_CAVIARDATA;  // 0x0075AEE0

// Extent: compiled sizeof 0xc; next mapped object 0x0075B450, gap unreferenced.
// RECOVERY_OBJECT: v4 0x0075B440 0x0075B44C ?g_VCUP_CAVIARDATA@@3UCaviarData@@A 0x0044E1A0 target ?ObjectDataUnitVCUP@@3UCaviarData@@A
CaviarData ObjectDataUnitVCUP;  // 0x0075B440

// Extent: compiled sizeof 0x18; next mapped object at 0x0078CAD0.
// RECOVERY_OBJECT: v4 0x0078CAB8 0x0078CAD0 ?g_VCUA0_CAVIARDATA@@3PAUCaviarData@@A 0x0044E1DE target ?VehicleVcua0VoxelShape@@3PAUCaviarData@@A
CaviarData VehicleVcua0VoxelShape[2];  // 0x0078CAB8, 0xc stride

// Extent: compiled sizeof 0xc; next mapped object 0x0075B098, gap unreferenced.
// RECOVERY_OBJECT: v4 0x0075B088 0x0075B094 ?g_VCUW_CAVIARDATA@@3UCaviarData@@A 0x0044E220 target ?UnitVcuwVoxelPart@@3UCaviarData@@A
CaviarData UnitVcuwVoxelPart;  // 0x0075B088

// Extent: compiled sizeof 0xc; next mapped object 0x0079A690, gap unreferenced.
// RECOVERY_OBJECT: v4 0x0079A680 0x0079A68C ?g_VCT_CAVIARDATA@@3UCaviarData@@A 0x0044E250 target ?CaviarVCT@@3UCaviarData@@A
CaviarData CaviarVCT;  // 0x0079A680

// Extent: compiled sizeof 0xc; next mapped object 0x007ACFB0, gap unreferenced.
// RECOVERY_OBJECT: v4 0x007ACFA0 0x007ACFAC ?g_VCTP_CAVIARDATA@@3UCaviarData@@A 0x0044E280 target ?VctpCaviarModel@@3UCaviarData@@A
CaviarData VctpCaviarModel;  // 0x007ACFA0

// Extent: compiled sizeof 0xc; next mapped object 0x0076E8A0, gap unreferenced.
// RECOVERY_OBJECT: v2 0x0076E890 0x0076E89C ?g_VCTB_CAVIARDATA@@3UCaviarData@@A 0x0044E2B0
CaviarData g_VCTB_CAVIARDATA;  // 0x0076E890

// Extent: compiled sizeof 0x18; next mapped object at 0x0079A640.
// RECOVERY_OBJECT: v4 0x0079A628 0x0079A640 ?g_VCT0_CAVIARDATA@@3PAUCaviarData@@A 0x0044E2EE target ?VCT0Mesh@@3PAUCaviarData@@A
CaviarData VCT0Mesh[2];  // 0x0079A628, 0xc stride

// Extent: compiled sizeof 0xc; next mapped object 0x0078B740, gap unreferenced.
// RECOVERY_OBJECT: v4 0x0078B730 0x0078B73C ?g_VWNTT_CAVIARDATA@@3UCaviarData@@A 0x0044E330 target ?VwnttModelData@@3UCaviarData@@A
CaviarData VwnttModelData;  // 0x0078B730

// Extent: compiled sizeof 0xc; next mapped object 0x0078DE30, gap unreferenced.
// RECOVERY_OBJECT: v4 0x0078DE20 0x0078DE2C ?g_VWNST_CAVIARDATA@@3UCaviarData@@A 0x0044E360 target ?VwnstCaviar@@3UCaviarData@@A
CaviarData VwnstCaviar;  // 0x0078DE20

// Extent: compiled sizeof 0xc; next mapped object 0x007AC1B0, gap unreferenced.
// RECOVERY_OBJECT: v4 0x007AC1A0 0x007AC1AC ?g_VWNAA_CAVIARDATA@@3UCaviarData@@A 0x0044E390 target ?VWNAAMesh@@3UCaviarData@@A
CaviarData VWNAAMesh;  // 0x007AC1A0

// Extent: compiled sizeof 0xc0; next mapped object at 0x007871C0.
// RECOVERY_OBJECT: v4 0x00787100 0x007871C0 ?g_VW_CAVIARDATA@@3PAUCaviarData@@A 0x0044E3CE target ?VWCaviarModel@@3PAUCaviarData@@A
CaviarData VWCaviarModel[16];  // 0x00787100, 0xc stride

// Extent: compiled sizeof 0xc; next mapped object 0x00791D88, gap unreferenced.
// RECOVERY_OBJECT: v4 0x00791D78 0x00791D84 ?g_VM_CAVIARDATA@@3UCaviarData@@A 0x00432D86 target ?UnitVmModel@@3UCaviarData@@A
CaviarData UnitVmModel;  // 0x00791D78

// Extent: compiled sizeof 0xc; next mapped object 0x0078A600, gap unreferenced.
// RECOVERY_OBJECT: v4 0x0078A5F0 0x0078A5FC ?g_VM13_CAVIARDATA@@3UCaviarData@@A 0x00432D63 target ?ObjectVm13@@3UCaviarData@@A
CaviarData ObjectVm13;  // 0x0078A5F0

// RECOVERY_OBJECT: v4 0x0076E9B0 ?g_VPBR0_CAVIARDATA@@3PAUCaviarData@@A target ?CaviarDataVPBR0@@3PAUCaviarData@@A
CaviarData CaviarDataVPBR0[4];  // 0x0076E9B0, 0xc stride

// RECOVERY_OBJECT: v4 0x007791E8 ?g_UNUSED_CAVIARDATA_VAR4@@3PAUCaviarData@@A target ?UnusedVoxelObj4@@3PAUCaviarData@@A
CaviarData UnusedVoxelObj4[2];  // 0x007791E8, 0xc stride

// RECOVERY_OBJECT: v4 0x0079A690 ?g_NW_CAVIARDATA@@3UCaviarData@@A target ?CvrNW@@3UCaviarData@@A
CaviarData CvrNW;  // 0x0079A690

// RECOVERY_OBJECT: v4 0x007791C0 ?g_NI_CAVIARDATA@@3UCaviarData@@A target ?NICaviar@@3UCaviarData@@A
CaviarData NICaviar;  // 0x007791C0

// RECOVERY_OBJECT: v4 0x00779660 ?g_NLC_CAVIARDATA@@3UCaviarData@@A target ?CaviarModelNlc@@3UCaviarData@@A
CaviarData CaviarModelNlc;  // 0x00779660

// RECOVERY_OBJECT: v4 0x00787E08 ?g_UNUSED_CAVIARDATA_VAR5@@3PAUCaviarData@@A target ?Spare5Caviar@@3PAUCaviarData@@A
CaviarData Spare5Caviar[5];  // 0x00787E08, 0xc stride

// RECOVERY_OBJECT: v4 0x00787FB8 0x00788028 ?g_RADIUS1_TEXTURE@@3VTexture@@A 0x0044E5F0 target ?Radius1Surface@@3VTexture@@A
Texture Radius1Surface;

// RECOVERY_OBJECT: v4 0x0075B858 0x0075B8C8 ?g_RADIUS2_TEXTURE@@3VTexture@@A 0x0044E620 target ?GroundRadius2Texture@@3VTexture@@A
Texture GroundRadius2Texture;

// RECOVERY_OBJECT: v4 0x0076E9E0 0x0076EBA0 ?g_ROCKY_TEXTURES@@3PAVTexture@@A 0x00451C50 target ?PlanetRockySurfaces@@3PAVTexture@@A
Texture PlanetRockySurfaces[4];

// RECOVERY_OBJECT: v4 0x007A7820 0x007A7900 ?g_OCEAN_TEXTURES@@3PAVTexture@@A 0x00451C50 target ?OceanGroundTextures@@3PAVTexture@@A
Texture OceanGroundTextures[2];

// RECOVERY_OBJECT: v4 0x00799E48 0x00799EB8 ?g_FLAT_ARID_LAND_TEXTURE@@3VTexture@@A 0x00451C50 target ?MaterialLandscapeFlatAridLand@@3VTexture@@A
Texture MaterialLandscapeFlatAridLand;

// RECOVERY_OBJECT: v4 0x00799EB8 0x0079A5B8 ?g_MOIST_LAND_TEXTURES@@3PAVTexture@@A 0x00451C50 target ?MoistLandLandscapeGround@@3PAVTexture@@A
Texture MoistLandLandscapeGround[16];

// RECOVERY_OBJECT: v4 0x00799738 0x00799E38 ?g_RAINY_LAND_TEXTURES@@3PAVTexture@@A 0x00451C50 target ?RainyLandMaterials@@3PAVTexture@@A
Texture RainyLandMaterials[16];

// RECOVERY_OBJECT: v4 0x00789C28 0x0078A2B8 ?g_JUNGLE_LAND_TEXTURES@@3PAVTexture@@A 0x00451C50 target ?JungleLandMapSkins@@3PAVTexture@@A
Texture JungleLandMapSkins[15];

// RECOVERY_OBJECT: v4 0x007AC220 0x007AC290 ?g_DUNE_LAND_TEXTURE@@3VTexture@@A 0x00451C50 target ?TileTextureDuneLandOverlay@@3VTexture@@A
Texture TileTextureDuneLandOverlay;

// RECOVERY_OBJECT: v2 0x007797F8 0x00779B78 ?g_SUNNY_MESA_TEXTURES@@3PAVTexture@@A 0x00451C50
Texture g_SUNNY_MESA_TEXTURES[8];

// RECOVERY_OBJECT: v4 0x0076E8A0 0x0076E980 ?g_RAINFALL_SINGLE_TILE_TEXTURES@@3PAVTexture@@A 0x00451C50 target ?RainfallSingleSquareMaterials@@3PAVTexture@@A
Texture RainfallSingleSquareMaterials[2];

// RECOVERY_OBJECT: v4 0x00792218 0x00792608 ?g_ROAD_TEXTURES@@3PAVTexture@@A 0x00451C50 target ?RoadLandscapeTexs@@3PAVTexture@@A
Texture RoadLandscapeTexs[9];

// RECOVERY_OBJECT: v4 0x00798E08 0x007991F8 ?g_MAGTUBE_TEXTURES@@3PAVTexture@@A 0x00451C50 target ?MagtubeMaterials@@3PAVTexture@@A
Texture MagtubeMaterials[9];

// RECOVERY_OBJECT: v4 0x007A7AA0 0x007A81A0 ?g_RIVER_TEXTURES@@3PAVTexture@@A 0x00451C50 target ?RiverLandscapeTerrains@@3PAVTexture@@A
Texture RiverLandscapeTerrains[16];

// RECOVERY_OBJECT: v4 0x0078A340 0x0078A490 ?g_MOUNT_PLANET_TEXTURES@@3PAVTexture@@A 0x00451C50 target ?TerrainMountPlanetTexs@@3PAVTexture@@A
Texture TerrainMountPlanetTexs[3];

// RECOVERY_OBJECT: v4 0x00788100 0x00788250 ?g_GARLAND_CRATER_TEXTURES@@3PAVTexture@@A 0x00451C50 target ?GarlandCraterPlanetTileTextures@@3PAVTexture@@A
Texture GarlandCraterPlanetTileTextures[3];

// RECOVERY_OBJECT: v4 0x00776A80 0x007777A0 ?g_FUNGUS_TEXTURES@@3PAVTexture@@A 0x00451C50 target ?FungusMaterials@@3PAVTexture@@A
Texture FungusMaterials[30];

// RECOVERY_OBJECT: v4 0x00799238 0x00799628 ?g_FARM_TEXTURES@@3PAVTexture@@A 0x00451C50 target ?FarmLandscapeTextures@@3PAVTexture@@A
Texture FarmLandscapeTextures[9];

// RECOVERY_OBJECT: v4 0x0078A758 0x0078AE58 ?g_FOREST_TEXTURES@@3PAVTexture@@A 0x00451C50 target ?ForestTexs@@3PAVTexture@@A
Texture ForestTexs[16];

// RECOVERY_OBJECT: v4 0x0078DD80 0x0078DDF0 ?g_RAINFALL_SINGLE_TILE_TEXTURE@@3VTexture@@A 0x00451C50 target ?OverlayRainfallSingleTileTileTexture@@3VTexture@@A
Texture OverlayRainfallSingleTileTileTexture;

// RECOVERY_OBJECT: v4 0x00791C58 0x00791D60 ?g_TER1_WHITE_ORG_YEL_TILE_SPRITES@@3PAVSprite@@A 0x00451C50 target ?TerrainWhiteOrangeYellowCellTiles@@3PAVSprite@@A
Sprite TerrainWhiteOrangeYellowCellTiles[6];

// RECOVERY_OBJECT: v4 0x007A99A0 0x007A9B2C ?g_TER1_BOTTOM_LEFT_TILE_SPRITES@@3PAVSprite@@A 0x00451C50 target ?MapBottomLeftTileImages@@3PAVSprite@@A
Sprite MapBottomLeftTileImages[9];

// RECOVERY_OBJECT: v4 0x00779420 0x00779478 ?g_TER1_UNUSED_SPRITES2@@3PAVSprite@@A 0x00451C50 target ?TerrainUnusedAnimatedPictures2@@3PAVSprite@@A
Sprite TerrainUnusedAnimatedPictures2[2];

// RECOVERY_OBJECT: v4 0x00776A50 0x00776A7C ?g_TER1_MINE_SPRITE@@3VSprite@@A 0x00451C50 target ?IfaceTerrainMineCel@@3VSprite@@A
Sprite IfaceTerrainMineCel;

// RECOVERY_OBJECT: v4 0x007991F8 0x00799224 ?g_TER1_SOLAR_COLLECTOR_SPRITE@@3VSprite@@A 0x00451C50 target ?TerSolarCollectorImage@@3VSprite@@A
Sprite TerSolarCollectorImage;

// RECOVERY_OBJECT: v4 0x0078A5B0 0x0078A5DC ?g_TER1_TIDAL_HARNESS_SPRITE@@3VSprite@@A 0x00451C50 target ?WorldTerrainTidalHarnessSprite@@3VSprite@@A
Sprite WorldTerrainTidalHarnessSprite;

// RECOVERY_OBJECT: v4 0x00789B68 0x00789B94 ?g_TER1_MINING_PLATFORM_SPRITE@@3VSprite@@A 0x00451C50 target ?TerrainMiningPlatformShape@@3VSprite@@A
Sprite TerrainMiningPlatformShape;

// RECOVERY_OBJECT: v4 0x00798C40 0x00798C6C ?g_TER1_TUT_BLANK_SPRITE@@3VSprite@@A 0x00451C50 target ?SpriteTerrainTutorialBlank@@3VSprite@@A
Sprite SpriteTerrainTutorialBlank;

// RECOVERY_OBJECT: v4 0x007A6860 0x007A688C ?g_TER1_KELP_FARM_SPRITE@@3VSprite@@A 0x00451C50 target ?InterfaceTerrainKelpFarmPicture@@3VSprite@@A
Sprite InterfaceTerrainKelpFarmPicture;

// RECOVERY_OBJECT: v4 0x00779390 0x007793BC ?g_TER1_CONDENSER_SPRITE@@3VSprite@@A 0x00451C50 target ?CondenserIfaceSymbol@@3VSprite@@A
Sprite CondenserIfaceSymbol;

// RECOVERY_OBJECT: v4 0x007ABF60 0x007ABF8C ?g_TER1_ECHELON_MIRROR_SPRITE@@3VSprite@@A 0x00451C50 target ?UiLandEchelonMirrorSprite@@3VSprite@@A
Sprite UiLandEchelonMirrorSprite;

// RECOVERY_OBJECT: v4 0x0078DD20 0x0078DD4C ?g_TER1_BOREHOLE_SPRITE@@3VSprite@@A 0x00451C50 target ?TerrainBoreholeBitmap@@3VSprite@@A
Sprite TerrainBoreholeBitmap;

// RECOVERY_OBJECT: v4 0x007ACB88 0x007ACBB4 ?g_TER1_BOREHOLE_CLUSTER_SPRITE@@3VSprite@@A 0x00451C50 target ?TerrainBoreholeClusterSprite@@3VSprite@@A
Sprite TerrainBoreholeClusterSprite;

// RECOVERY_OBJECT: v4 0x007AC098 0x007AC1A0 ?g_TER1_MANIFOLD_NEXUS_SPRITES@@3PAVSprite@@A 0x00451C50 target ?SmTerrainManifoldNexusIcons@@3PAVSprite@@A
Sprite SmTerrainManifoldNexusIcons[6];

// RECOVERY_OBJECT: v4 0x00776758 0x007769EC ?g_TER1WRECK_UNITY_WRECKAGE_SPRITES@@3PAVSprite@@A 0x00451C50 target ?WreckUnityDebrisUiImages@@3PAVSprite@@A
Sprite WreckUnityDebrisUiImages[15];

// RECOVERY_OBJECT: v4 0x00799658 0x00799708 ?g_TER1WRECK_UNITY_WRECKAGE_ALT_SPRITES@@3PAVSprite@@A 0x00451C50 target ?MarkerWreckUnityWreckageAltSprites@@3PAVSprite@@A
Sprite MarkerWreckUnityWreckageAltSprites[4];

// RECOVERY_OBJECT: v4 0x007ACD70 0x007ACE78 ?g_FOSSIL_FIELD_RIDGE_SPRITES@@3PAVSprite@@A 0x00451C50 target ?FossilFieldRidgeDrawings@@3PAVSprite@@A
Sprite FossilFieldRidgeDrawings[6];

// RECOVERY_OBJECT: v4 0x007792B0 0x0077938C ?g_TER1_UNUSED_SPRITES1@@3PAVSprite@@A 0x00451C50 target ?TerrainUnusedMapSprites1@@3PAVSprite@@A
Sprite TerrainUnusedMapSprites1[5];

// RECOVERY_OBJECT: v4 0x00791FC8 0x007920A4 ?g_TER1_FARM_SPRITES@@3PAVSprite@@A 0x00451C50 target ?IfaceTerrainFarmPictures@@3PAVSprite@@A
Sprite IfaceTerrainFarmPictures[5];

// RECOVERY_OBJECT: v4 0x0079A710 0x0079A7EC ?g_TER1_SOIL_ENRICHER_SPRITES@@3PAVSprite@@A 0x00451C50 target ?PicturesUiTerrainSoilEnricher@@3PAVSprite@@A
Sprite PicturesUiTerrainSoilEnricher[5];

// RECOVERY_OBJECT: v4 0x0075B230 0x0075B440 ?g_TER1_SEA_LAND_RESOURCE_SPRITES@@3PAVSprite@@A 0x00451C50 target ?LandSeaLandResourceSymbols@@3PAVSprite@@A
Sprite LandSeaLandResourceSymbols[12];

// RECOVERY_OBJECT: v4 0x0078A650 0x0078A758 ?g_TER1_LANDMARK_RESOURCE_SPRITES@@3PAVSprite@@A 0x00451C50 target ?GraphicsTerrainLandmarkResource@@3PAVSprite@@A
Sprite GraphicsTerrainLandmarkResource[6];

// RECOVERY_OBJECT: v4 0x00779770 0x007797C8 ?g_GLOW_SPRITES@@3PAVSprite@@A 0x00451C50 target ?UiGlowImages@@3PAVSprite@@A
Sprite UiGlowImages[2];

// RECOVERY_OBJECT: v4 0x0077AFF8 0x0077B100 ?g_TER1_UNITY_POD_SPRITES@@3PAVSprite@@A 0x00451C50 target ?TerrainUnityPodInterfaceGraphics@@3PAVSprite@@A
Sprite TerrainUnityPodInterfaceGraphics[6];

// RECOVERY_OBJECT: v4 0x0075B098 0x0075B0C4 ?g_TER1_MONOLITH_SPRITE@@3VSprite@@A 0x00451C50 target ?AnimTerrainMonolithSprite@@3VSprite@@A
Sprite AnimTerrainMonolithSprite;

// RECOVERY_OBJECT: v4 0x007AD010 0x007AD03C ?g_TER1_BUNKER_SPRITE@@3VSprite@@A 0x00451C50 target ?BunkerAnimSprite@@3VSprite@@A
Sprite BunkerAnimSprite;

// RECOVERY_OBJECT: v4 0x007ACC60 0x007ACC8C ?g_TER1_AIRBASE_SPRITE@@3VSprite@@A 0x00451C50 target ?WorldAirbaseSprite@@3VSprite@@A
Sprite WorldAirbaseSprite;

// RECOVERY_OBJECT: v4 0x007A6830 0x007A685C ?g_TER1_SENSOR_ARRAY_SPRITE@@3VSprite@@A 0x00451C50 target ?MapSensorArrayTile@@3VSprite@@A
Sprite MapSensorArrayTile;

// RECOVERY_OBJECT: v4 0x007ACBB8 0x007ACC10 ?g_RAINFALL_DOUBLE_TILE_SPRITES@@3PAVSprite@@A 0x00451C50 target ?RainDoubleTileSymbols@@3PAVSprite@@A
Sprite RainDoubleTileSymbols[2];

// RECOVERY_OBJECT: v4 0x007777A0 0x007791C0 ?g_VEH_SPRITES@@3PAVSprite@@A 0x00454270 target ?WorldVehicleTiles@@3PAVSprite@@A
Sprite WorldVehicleTiles[152];

// RECOVERY_OBJECT: v4 0x0078B778 0x0078CAB8 ?g_FLAGS_VEH_SPRITES@@3PAVSprite@@A 0x00453F70 target ?MarkerFlagsVehicleArt@@3PAVSprite@@A
Sprite MarkerFlagsVehicleArt[112];

// RECOVERY_OBJECT: v4 0x0075B450 0x0075B710 ?g_ICONS_GENERAL_SPRITES@@3PAVSprite@@A 0x004547E0 target ?TerIconSprites@@3PAVSprite@@A
Sprite TerIconSprites[16];

// RECOVERY_OBJECT: v4 0x007A72A0 0x007A7820 ?g_RESOURCE_ICON_SPRITES@@3PAVSprite@@A 0x004547E0 target ?ResourceIfaceImages@@3PAVSprite@@A
Sprite ResourceIfaceImages[32];

// RECOVERY_OBJECT: v4 0x0078CAD0 0x0078CC30 ?g_CITIZEN_LG_CURSOR_SPRITES@@3PAVSprite@@A 0x00454FC0 target ?CitizenLargeCursorSprites@@3PAVSprite@@A
Sprite CitizenLargeCursorSprites[8];

// RECOVERY_OBJECT: v4 0x007765C0 0x007766F4 ?g_SPECIALIST_LG_CURSOR_SPRITES@@3PAVSprite@@A 0x00454FC0 target ?SpecialistLargeCursorAnimatedSprites@@3PAVSprite@@A
Sprite SpecialistLargeCursorAnimatedSprites[7];

// RECOVERY_OBJECT: v4 0x00776420 0x00776580 ?g_CITIZEN_SM_CURSOR_SPRITES@@3PAVSprite@@A 0x00454FC0 target ?CitizenSmallPointerSprites@@3PAVSprite@@A
Sprite CitizenSmallPointerSprites[8];

// RECOVERY_OBJECT: v4 0x00779B78 0x00779CAC ?g_SPECIALIST_SM_CURSOR_SPRITES@@3PAVSprite@@A 0x00454FC0 target ?SpecialistMiniCursorGraphics@@3PAVSprite@@A
Sprite SpecialistMiniCursorGraphics[7];

// RECOVERY_OBJECT: v4 0x007AD1B0 0x007AD260 ?g_AL_CITIZEN_LG_CURSOR_SPRITES@@3PAVSprite@@A 0x00454FC0 target ?AlienCitizenLargePointerPictures@@3PAVSprite@@A
Sprite AlienCitizenLargePointerPictures[4];

// RECOVERY_OBJECT: v4 0x00798CD0 0x00798E04 ?g_AL_SPECIALIST_LG_CURSOR_SPRITES@@3PAVSprite@@A 0x00454FC0 target ?MapAlienSpecialistBigCursorPictures@@3PAVSprite@@A
Sprite MapAlienSpecialistBigCursorPictures[7];

// RECOVERY_OBJECT: v4 0x0075B180 0x0075B230 ?g_AL_CITIZEN_SM_CURSOR_SPRITES@@3PAVSprite@@A 0x00454FC0 target ?AlienPopSmallCursorSymbols@@3PAVSprite@@A
Sprite AlienPopSmallCursorSymbols[4];

// RECOVERY_OBJECT: v4 0x0075B710 0x0075B844 ?g_AL_SPECIALIST_SM_CURSOR_SPRITES@@3PAVSprite@@A 0x00454FC0 target ?MapAlienSpecialistSmallCursorGraphics@@3PAVSprite@@A
Sprite MapAlienSpecialistSmallCursorGraphics[7];

// RECOVERY_OBJECT: v4 0x00791F98 0x00791FC4 ?g_RED_ALIEN_HEAD_ICON_SPRITE@@3VSprite@@A 0x004547E0 target ?RedAlFacePic@@3VSprite@@A
Sprite RedAlFacePic;

// RECOVERY_OBJECT: v4 0x0075AE20 0x0075AED0 ?g_SILVER_MENU_ICON_SPRITES@@3PAVSprite@@A 0x004547E0 target ?SilverMenuTiles@@3PAVSprite@@A
Sprite SilverMenuTiles[4];

// RECOVERY_OBJECT: v4 0x0075AF68 0x0075AFC0 ?g_SILVER_CHECKBOX_ICON_SPRITES@@3PAVSprite@@A 0x004547E0 target ?SilverCheckboxAnimatedPictures@@3PAVSprite@@A
Sprite SilverCheckboxAnimatedPictures[2];

// RECOVERY_OBJECT: v4 0x0075AD88 0x0075ADB4 ?g_RED_MALE_HEAD_ICON_SPRITE@@3VSprite@@A 0x004547E0 target ?SmallRedMaleHeadTile@@3VSprite@@A
Sprite SmallRedMaleHeadTile;

// RECOVERY_OBJECT: v4 0x0078A520 0x0078A54C ?g_NULL_RESOURCE_ICON_SPRITE@@3VSprite@@A 0x004547E0 target ?NullYieldTerSprite@@3VSprite@@A
Sprite NullYieldTerSprite;

// RECOVERY_OBJECT: v4 0x0075AF10 0x0075AF68 ?g_PEACE_SIGN_SPRITES@@3PAVSprite@@A 0x004547E0 target ?UiPeaceSignIcons@@3PAVSprite@@A
Sprite UiPeaceSignIcons[2];

// RECOVERY_OBJECT: v4 0x00776728 0x00776754 ?g_ICON_TILE_SQUARE_SPRITE@@3VSprite@@A 0x004547E0 target ?TileSquareUiIcon@@3VSprite@@A
Sprite TileSquareUiIcon;

// RECOVERY_OBJECT: v4 0x007A9B30 0x007AB3F0 ?g_XI_BOOM_VEH_SPRITES@@3PAVSprite@@A 0x00454270 target ?LargeBoomVehicleSmallImages@@3PAVSprite@@A
Sprite LargeBoomVehicleSmallImages[144];

// RECOVERY_OBJECT: v4 0x007AB460 0x007ABF60 ?g_XF_BOOM_VEH_SPRITES@@3PAVSprite@@A 0x00454270 target ?SmallBoomUnitTerSprites@@3PAVSprite@@A
Sprite SmallBoomUnitTerSprites[64];

// RECOVERY_OBJECT: v4 0x00779200 0x0077922C ?g_BATTLE_MIND_WORM_SPRITE@@3VSprite@@A 0x00454D10 target ?SmallBattleMindWormSprite@@3VSprite@@A
Sprite SmallBattleMindWormSprite;

// RECOVERY_OBJECT: v4 0x0076DC30 0x0076DC5C ?g_BATTLE_ISLE_DEEP_SPRITE@@3VSprite@@A 0x00454D10 target ?WorldBattleIsleDeepTile@@3VSprite@@A
Sprite WorldBattleIsleDeepTile;

// RECOVERY_OBJECT: v4 0x0078A4A0 0x0078A4CC ?g_BATTLE_LOCUSTS_CHIRON_SPRITE@@3VSprite@@A 0x00454D10 target ?BattleLocustsChironWorldPicture@@3VSprite@@A
Sprite BattleLocustsChironWorldPicture;

// RECOVERY_OBJECT: v4 0x00787E70 0x00787E9C ?g_BATTLE_FUNGAL_TOWER_SPRITE@@3VSprite@@A 0x00454D10 target ?CombatFungalTowerFrame@@3VSprite@@A
Sprite CombatFungalTowerFrame;

// RECOVERY_OBJECT: v4 0x007AC000 0x007AC02C ?g_BATTLE_SPORE_LAUNCHER_SPRITE@@3VSprite@@A 0x00454D10 target ?BattleSporeLauncherIfaceImage@@3VSprite@@A
Sprite BattleSporeLauncherIfaceImage;

// RECOVERY_OBJECT: v4 0x00779570 0x0077959C ?g_BATTLE_SEALURK_SPRITE@@3VSprite@@A 0x00454D10 target ?AttackSealurkSmallIcon@@3VSprite@@A
Sprite AttackSealurkSmallIcon;

// RECOVERY_OBJECT: v4 0x00759E28 0x0075AD74 ?g_TECH_ICON_SPRITES@@3PAVSprite@@A 0x00454D10 target ?WorldTechnologySymbols@@3PAVSprite@@A
Sprite WorldTechnologySymbols[89];

// RECOVERY_OBJECT: v4 0x00787200 0x00787E08 ?g_FACILITY_ICON_SPRITES@@3PAVSprite@@A 0x00454D10 target ?FacilityTerGraphics@@3PAVSprite@@A
Sprite FacilityTerGraphics[70];

// RECOVERY_OBJECT: v4 0x00759320 0x00759E20 ?g_SECRET_PROJECT_ICON_SPRITES@@3PAVSprite@@A 0x00454D10 target ?SecretProjMapShapes@@3PAVSprite@@A
Sprite SecretProjMapShapes[64];

// RECOVERY_OBJECT: v4 0x00788038 0x007880BC ?g_IFACE_MP_COMBO_ARROW_SPRITES@@3PAVSprite@@A 0x00453A70 target ?MultiplayerComboArrowShapes@@3PAVSprite@@A
Sprite MultiplayerComboArrowShapes[3];

// RECOVERY_OBJECT: v2 0x00791D88 0x00791F98 ?g_SCROLL_BAR_ARROW_ICON_SPRITES@@3PAVSprite@@A 0x004547E0
Sprite g_SCROLL_BAR_ARROW_ICON_SPRITES[12];

// RECOVERY_OBJECT: v4 0x0078DE30 0x0078E040 ?g_SCROLL_BAR_SMALL_ARROW_ICON_SPRITES@@3PAVSprite@@A 0x004547E0 target ?UiScrollBarSmallArrowsIcons@@3PAVSprite@@A
Sprite UiScrollBarSmallArrowsIcons[12];

// RECOVERY_OBJECT: v4 0x0079A5E8 0x0079A614 ?g_SCROLL_BAR_FILLER_ICON_SPRITES@@3VSprite@@A 0x004547E0 target ?ScrollBarFillerCels@@3VSprite@@A
Sprite ScrollBarFillerCels;

// RECOVERY_OBJECT: v4 0x007796B0 0x007796DC ?g_SCROLL_BAR_SMALL_FILLER_ICON_SPRITE@@3VSprite@@A 0x004547E0 target ?ScrollBarSmFillerDrawing@@3VSprite@@A
Sprite ScrollBarSmFillerDrawing;

// RECOVERY_OBJECT: v4 0x007AC040 0x007AC098 ?g_IFACE_LOCK_SPRITES@@3PAVSprite@@A 0x00453A70 target ?AnimatedInterfaceLockSprites@@3PAVSprite@@A
Sprite AnimatedInterfaceLockSprites[2];

// RECOVERY_OBJECT: v4 0x007A7940 0x007A7AA0 ?g_UNUSED_SPRITES_VAR01@@3PAVSprite@@A 0x0044FCA0 target ?UnusedGuiTiles01@@3PAVSprite@@A
Sprite UnusedGuiTiles01[8];

// RECOVERY_OBJECT: v4 0x0078DD50 ?g_IFACE_GENERAL_WINDOWS_TOP_LEFT_SPRITE@@3VSprite@@A target ?InterfaceGeneralWindowTopLeftGlyph@@3VSprite@@A
Sprite InterfaceGeneralWindowTopLeftGlyph;  // 0x0078DD50

// RECOVERY_OBJECT: v4 0x00789BC8 ?g_IFACE_GENERAL_WINDOWS_TOP_RIGHT_SPRITE@@3VSprite@@A target ?IfaceMainWindowTopRightSprite@@3VSprite@@A
Sprite IfaceMainWindowTopRightSprite;  // 0x00789BC8

// RECOVERY_OBJECT: v4 0x00776580 ?g_IFACE_GENERAL_WINDOWS_BOT_LEFT_SPRITE@@3VSprite@@A target ?InterfaceCommonWindowBottomLeftTile@@3VSprite@@A
Sprite InterfaceCommonWindowBottomLeftTile;  // 0x00776580

// RECOVERY_OBJECT: v4 0x007ABFD0 ?g_IFACE_GENERAL_WINDOWS_BOT_RIGHT_SPRITE@@3VSprite@@A target ?InterfaceGeneralWindowsLowerRightSprite@@3VSprite@@A
Sprite InterfaceGeneralWindowsLowerRightSprite;  // 0x007ABFD0

// RECOVERY_OBJECT: v4 0x00787F88 ?g_IFACE_GENERAL_WINDOWS_MID_LEFT_SPRITE@@3VSprite@@A target ?IfaceGeneralPanelMiddleLeftPicture@@3VSprite@@A
Sprite IfaceGeneralPanelMiddleLeftPicture;  // 0x00787F88

// RECOVERY_OBJECT: v4 0x0078A2D0 ?g_IFACE_GENERAL_WINDOWS_MID_RIGHT_SPRITE@@3VSprite@@A target ?InterfaceGeneralWindowMiddleRightCel@@3VSprite@@A
Sprite InterfaceGeneralWindowMiddleRightCel;  // 0x0078A2D0

// RECOVERY_OBJECT: v4 0x0078E070 ?g_IFACE_GENERAL_WINDOWS_TOP_MID_SPRITE@@3VSprite@@A target ?InterfaceGeneralWindowUpperMiddleImage@@3VSprite@@A
Sprite InterfaceGeneralWindowUpperMiddleImage;  // 0x0078E070

// RECOVERY_OBJECT: v4 0x0078A550 ?g_IFACE_GENERAL_WINDOWS_BOT_MID_SPRITE@@3VSprite@@A target ?InterfaceCommonWindowLowerMiddleSprite@@3VSprite@@A
Sprite InterfaceCommonWindowLowerMiddleSprite;  // 0x0078A550

// RECOVERY_OBJECT: v1 0x00789BF8 ?g_IFACE_GENERAL_WINDOWS_NONCAP_MID_SPRITE@@3VSprite@@A
Sprite g_IFACE_GENERAL_WINDOWS_NONCAP_MID_SPRITE;  // 0x00789BF8

// RECOVERY_OBJECT: v1 0x0075B150 ?g_IFACE_GENERAL_WINDOWS_NONCAP_LEFT_SPRITE@@3VSprite@@A
Sprite g_IFACE_GENERAL_WINDOWS_NONCAP_LEFT_SPRITE;  // 0x0075B150

// RECOVERY_OBJECT: v4 0x007AD180 ?g_IFACE_GENERAL_WINDOWS_NONCAP_RIGHT_SPRITE@@3VSprite@@A target ?IfaceGeneralWindowsUncaptionedRightIcon@@3VSprite@@A
Sprite IfaceGeneralWindowsUncaptionedRightIcon;  // 0x007AD180

// RECOVERY_OBJECT: v4 0x007880D0 ?g_UNUSED_SPRITE_VAR23@@3VSprite@@A target ?UnusedButtonTile23@@3VSprite@@A
Sprite UnusedButtonTile23;  // 0x007880D0

// RECOVERY_OBJECT: v4 0x0079A5B8 ?g_UNUSED_SPRITE_VAR24@@3VSprite@@A target ?ExtraButtonSprite24@@3VSprite@@A
Sprite ExtraButtonSprite24;  // 0x0079A5B8

// RECOVERY_OBJECT: v4 0x007797C8 ?g_UNUSED_SPRITE_VAR25@@3VSprite@@A target ?UnusedButtonGraphic25@@3VSprite@@A
Sprite UnusedButtonGraphic25;  // 0x007797C8

// RECOVERY_OBJECT: v4 0x00792638 ?g_UNUSED_SPRITE_VAR26@@3VSprite@@A target ?ReservedBorderImage26@@3VSprite@@A
Sprite ReservedBorderImage26;  // 0x00792638

// RECOVERY_OBJECT: v4 0x0079A650 ?g_UNUSED_SPRITE_VAR27@@3VSprite@@A target ?SpareFrame27@@3VSprite@@A
Sprite SpareFrame27;  // 0x0079A650

// RECOVERY_OBJECT: v4 0x00799708 ?g_UNUSED_SPRITE_VAR28@@3VSprite@@A target ?Spare28Graphic@@3VSprite@@A
Sprite Spare28Graphic;  // 0x00799708

// RECOVERY_OBJECT: v4 0x007ACFE0 ?g_UNUSED_SPRITE_VAR29@@3VSprite@@A target ?ReservedIcon29@@3VSprite@@A
Sprite ReservedIcon29;  // 0x007ACFE0

// RECOVERY_OBJECT: v4 0x007A7910 ?g_UNUSED_SPRITE_VAR30@@3VSprite@@A target ?UnusedIcon30@@3VSprite@@A
Sprite UnusedIcon30;  // 0x007A7910

// RECOVERY_OBJECT: v4 0x00779240 ?g_UNUSED_SPRITE_VAR31@@3VSprite@@A target ?SpareButtonSprite31@@3VSprite@@A
Sprite SpareButtonSprite31;  // 0x00779240

// RECOVERY_OBJECT: v4 0x007ACD00 ?g_UNUSED_SPRITE_VAR32@@3VSprite@@A target ?UnusedButton32Tile@@3VSprite@@A
Sprite UnusedButton32Tile;  // 0x007ACD00

// RECOVERY_OBJECT: v4 0x00776A20 ?g_UNUSED_SPRITE_VAR33@@3VSprite@@A target ?SpareGraphic33@@3VSprite@@A
Sprite SpareGraphic33;  // 0x00776A20

// RECOVERY_OBJECT: v4 0x007769F0 ?g_UNUSED_SPRITE_VAR34@@3VSprite@@A target ?SpareGraphic34@@3VSprite@@A
Sprite SpareGraphic34;  // 0x007769F0

// RECOVERY_OBJECT: v4 0x007796E0 ?g_UNUSED_SPRITE_VAR35@@3VSprite@@A target ?UnusedButtonGlyph35@@3VSprite@@A
Sprite UnusedButtonGlyph35;  // 0x007796E0

// RECOVERY_OBJECT: v4 0x007AC1F0 ?g_UNUSED_SPRITE_VAR36@@3VSprite@@A target ?UnusedEdgeGraphic36@@3VSprite@@A
Sprite UnusedEdgeGraphic36;  // 0x007AC1F0

// RECOVERY_OBJECT: v4 0x00789A60 ?g_UNUSED_SPRITE_VAR37@@3VSprite@@A target ?UnusedButtonTile37@@3VSprite@@A
Sprite UnusedButtonTile37;  // 0x00789A60

// RECOVERY_OBJECT: v4 0x0078CC30 ?g_UNUSED_SPRITE_VAR38@@3VSprite@@A target ?UnusedEdgeSprite38@@3VSprite@@A
Sprite UnusedEdgeSprite38;  // 0x0078CC30

// RECOVERY_OBJECT: v4 0x00787F58 ?g_UNUSED_SPRITE_VAR39@@3VSprite@@A target ?UnusedButtonTile39@@3VSprite@@A
Sprite UnusedButtonTile39;  // 0x00787F58

// RECOVERY_OBJECT: v4 0x00798C00 ?g_UNUSED_SPRITE_VAR40@@3VSprite@@A target ?UnusedButtonCel40@@3VSprite@@A
Sprite UnusedButtonCel40;  // 0x00798C00

// RECOVERY_OBJECT: v4 0x0078A580 ?g_UNUSED_SPRITE_VAR41@@3VSprite@@A target ?UnusedBorderTile41@@3VSprite@@A
Sprite UnusedBorderTile41;  // 0x0078A580

// RECOVERY_OBJECT: v4 0x007AD0F0 ?g_UNUSED_SPRITE_VAR42@@3VSprite@@A target ?SpareButtonFrame42@@3VSprite@@A
Sprite SpareButtonFrame42;  // 0x007AD0F0

// RECOVERY_OBJECT: v4 0x007AD080 ?g_UNUSED_SPRITE_VAR43@@3VSprite@@A target ?UnusedIfaceImage43@@3VSprite@@A
Sprite UnusedIfaceImage43;  // 0x007AD080

// RECOVERY_OBJECT: v4 0x00792608 ?g_UNUSED_SPRITE_VAR44@@3VSprite@@A target ?Unused44Frame@@3VSprite@@A
Sprite Unused44Frame;  // 0x00792608

// RECOVERY_OBJECT: v4 0x00787EA0 ?g_UNUSED_SPRITE_VAR45@@3VSprite@@A target ?UnusedSymbol45@@3VSprite@@A
Sprite UnusedSymbol45;  // 0x00787EA0

// RECOVERY_OBJECT: v4 0x007ACCD0 ?g_UNUSED_SPRITE_VAR46@@3VSprite@@A target ?SpareInterfaceGraphic46@@3VSprite@@A
Sprite SpareInterfaceGraphic46;  // 0x007ACCD0

// RECOVERY_OBJECT: v4 0x0075AFD0 0x0075B054 ?g_IFACE_TECH_TREE_ARROW_SPRITES@@3PAVSprite@@A 0x00453A70 target ?TechTreeArrowsIcons@@3PAVSprite@@A
Sprite TechTreeArrowsIcons[3];

// RECOVERY_OBJECT: v4 0x00779740 ?g_UNUSED_SPRITE_VAR47@@3VSprite@@A target ?ReservedIfaceSprite47@@3VSprite@@A
Sprite ReservedIfaceSprite47;  // 0x00779740

// RECOVERY_OBJECT: v4 0x0078A4D0 ?g_UNUSED_SPRITE_VAR48@@3VSprite@@A target ?UnusedImage48@@3VSprite@@A
Sprite UnusedImage48;  // 0x0078A4D0

// RECOVERY_OBJECT: v4 0x007AD140 ?g_UNUSED_SPRITE_VAR49@@3VSprite@@A target ?UnusedGui49Image@@3VSprite@@A
Sprite UnusedGui49Image;  // 0x007AD140

// RECOVERY_OBJECT: v4 0x007793C0 ?g_UNUSED_SPRITE_VAR50@@3VSprite@@A target ?UnusedInterface50Graphic@@3VSprite@@A
Sprite UnusedInterface50Graphic;  // 0x007793C0

// RECOVERY_OBJECT: v4 0x00789B98 ?g_UNUSED_SPRITE_VAR51@@3VSprite@@A target ?UnusedInterfaceIcon51@@3VSprite@@A
Sprite UnusedInterfaceIcon51;  // 0x00789B98

// RECOVERY_OBJECT: v4 0x007766F8 ?g_UNUSED_SPRITE_VAR52@@3VSprite@@A target ?SpriteUnusedBorder52@@3VSprite@@A
Sprite SpriteUnusedBorder52;  // 0x007766F8

// RECOVERY_OBJECT: v4 0x00798C70 ?g_UNUSED_SPRITE_VAR53@@3VSprite@@A target ?Reserved53Image@@3VSprite@@A
Sprite Reserved53Image;  // 0x00798C70

// RECOVERY_OBJECT: v4 0x0076EBA0 ?g_UNUSED_SPRITE_VAR54@@3VSprite@@A target ?Reserved54Tile@@3VSprite@@A
Sprite Reserved54Tile;  // 0x0076EBA0

// RECOVERY_OBJECT: v4 0x007592E0 ?g_UNUSED_SPRITE_VAR55@@3VSprite@@A target ?ImageUnusedBorder55@@3VSprite@@A
Sprite ImageUnusedBorder55;  // 0x007592E0

// RECOVERY_OBJECT: v4 0x007795C0 ?g_UNUSED_SPRITE_VAR56@@3VSprite@@A target ?ReservedWindowSprite56@@3VSprite@@A
Sprite ReservedWindowSprite56;  // 0x007795C0

// RECOVERY_OBJECT: v4 0x00792130 ?g_UNUSED_SPRITE_VAR57@@3VSprite@@A target ?SpareImage57@@3VSprite@@A
Sprite SpareImage57;  // 0x00792130

// RECOVERY_OBJECT: v4 0x0075ADF0 ?g_UNUSED_SPRITE_VAR58@@3VSprite@@A target ?UnusedBorderSprite58@@3VSprite@@A
Sprite UnusedBorderSprite58;  // 0x0075ADF0

// RECOVERY_OBJECT: v4 0x0076E980 ?g_UNUSED_SPRITE_VAR59@@3VSprite@@A target ?ReservedWindowPicture59@@3VSprite@@A
Sprite ReservedWindowPicture59;  // 0x0076E980

// RECOVERY_OBJECT: v4 0x0078A310 ?g_UNUSED_SPRITE_VAR60@@3VSprite@@A target ?ReservedFrame60@@3VSprite@@A
Sprite ReservedFrame60;  // 0x0078A310

// RECOVERY_OBJECT: v4 0x0076DC60 ?g_UNUSED_SPRITE_VAR61@@3VSprite@@A target ?UnusedShape61@@3VSprite@@A
Sprite UnusedShape61;  // 0x0076DC60

// RECOVERY_OBJECT: v4 0x00789B18 ?g_UNUSED_SPRITE_VAR62@@3VSprite@@A target ?UnusedBorderPic62@@3VSprite@@A
Sprite UnusedBorderPic62;  // 0x00789B18

// RECOVERY_OBJECT: v1 0x007A68C0 ?g_UNUSED_SPRITE_VAR63@@3VSprite@@A
Sprite g_UNUSED_SPRITE_VAR63;  // 0x007A68C0

// RECOVERY_OBJECT: v4 0x0077A588 ?g_UNUSED_SPRITE_VAR64@@3VSprite@@A target ?ReservedSprite64@@3VSprite@@A
Sprite ReservedSprite64;  // 0x0077A588

// RECOVERY_OBJECT: v4 0x00779710 ?g_UNUSED_SPRITE_VAR65@@3VSprite@@A target ?UnusedButtonGlyph65@@3VSprite@@A
Sprite UnusedButtonGlyph65;  // 0x00779710

// RECOVERY_OBJECT: v4 0x0079A6C0 ?g_UNUSED_SPRITE_VAR66@@3VSprite@@A target ?UnusedFramePicture66@@3VSprite@@A
Sprite UnusedFramePicture66;  // 0x0079A6C0

// RECOVERY_OBJECT: v4 0x0078DDF0 ?g_UNUSED_SPRITE_VAR67@@3VSprite@@A target ?SpareCel67@@3VSprite@@A
Sprite SpareCel67;  // 0x0078DDF0

// RECOVERY_OBJECT: v4 0x007A7250 ?g_UNUSED_SPRITE_VAR68@@3VSprite@@A target ?UnusedBorder68Drawing@@3VSprite@@A
Sprite UnusedBorder68Drawing;  // 0x007A7250

// RECOVERY_OBJECT: v4 0x007AD0B0 ?g_UNUSED_SPRITE_VAR69@@3VSprite@@A target ?Unused69Sprite@@3VSprite@@A
Sprite Unused69Sprite;  // 0x007AD0B0

// RECOVERY_OBJECT: v4 0x007AD050 ?g_UNUSED_SPRITE_VAR70@@3VSprite@@A target ?Unused70Image@@3VSprite@@A
Sprite Unused70Image;  // 0x007AD050

// RECOVERY_OBJECT: v4 0x007A6890 ?g_UNUSED_SPRITE_VAR71@@3VSprite@@A target ?UnusedBorderPicture71@@3VSprite@@A
Sprite UnusedBorderPicture71;  // 0x007A6890

// RECOVERY_OBJECT: v4 0x007763F0 ?g_UNUSED_SPRITE_VAR72@@3VSprite@@A target ?UnusedArt72@@3VSprite@@A
Sprite UnusedArt72;  // 0x007763F0

// RECOVERY_OBJECT: v4 0x007ACD30 ?g_UNUSED_SPRITE_VAR73@@3VSprite@@A target ?SpareWindowImage73@@3VSprite@@A
Sprite SpareWindowImage73;  // 0x007ACD30

// RECOVERY_OBJECT: v4 0x007ABF90 ?g_UNUSED_SPRITE_VAR74@@3VSprite@@A target ?UnusedTile74@@3VSprite@@A
Sprite UnusedTile74;  // 0x007ABF90

// RECOVERY_OBJECT: v4 0x007A68F0 0x007A6974 ?g_UNUSED_SPRITES_VAR02@@3PAVSprite@@A 0x00450910 target ?UnusedButtonSprites02@@3PAVSprite@@A
Sprite UnusedButtonSprites02[3];

// RECOVERY_OBJECT: v4 0x00789A90 0x00789B14 ?g_UNUSED_SPRITES_VAR03@@3PAVSprite@@A 0x00450960 target ?ReservedWindowIcons03@@3PAVSprite@@A
Sprite ReservedWindowIcons03[3];

// RECOVERY_OBJECT: v4 0x00792160 0x007921E4 ?g_UNUSED_SPRITES_VAR04@@3PAVSprite@@A 0x004509B0 target ?UnusedImages04@@3PAVSprite@@A
Sprite UnusedImages04[3];

// RECOVERY_OBJECT: v4 0x0075B0C8 0x0075B14C ?g_UNUSED_SPRITES_VAR05@@3PAVSprite@@A 0x00450A00 target ?UnusedCels05@@3PAVSprite@@A
Sprite UnusedCels05[3];

// RECOVERY_OBJECT: v4 0x0075B8C8 0x0075B94C ?g_UNUSED_SPRITES_VAR06@@3PAVSprite@@A 0x00450A50 target ?SpareButtonCels06@@3PAVSprite@@A
Sprite SpareButtonCels06[3];

// RECOVERY_OBJECT: v4 0x00787ED0 0x00787F54 ?g_UNUSED_SPRITES_VAR07@@3PAVSprite@@A 0x00450AA0 target ?Extra07Sprites@@3PAVSprite@@A
Sprite Extra07Sprites[3];

// RECOVERY_OBJECT: v4 0x007ACE80 0x007ACF04 ?g_UNUSED_SPRITES_VAR08@@3PAVSprite@@A 0x00450AF0 target ?ExtraIfaceSprites08@@3PAVSprite@@A
Sprite ExtraIfaceSprites08[3];

// RECOVERY_OBJECT: v4 0x007920A8 0x0079212C ?g_UNUSED_SPRITES_VAR09@@3PAVSprite@@A 0x00450B40 target ?UnusedImages09@@3PAVSprite@@A
Sprite UnusedImages09[3];

// RECOVERY_OBJECT: v4 0x007ACF08 0x007ACF8C ?g_UNUSED_SPRITES_VAR10@@3PAVSprite@@A 0x00450B90 target ?Extra10Images@@3PAVSprite@@A
Sprite Extra10Images[3];

// RECOVERY_OBJECT: v4 0x007794A8 ?g_UNUSED_SPRITE_VAR75@@3VSprite@@A target ?SpareGlyph75@@3VSprite@@A
Sprite SpareGlyph75;  // 0x007794A8

// RECOVERY_OBJECT: v4 0x00779670 ?g_UNUSED_SPRITE_VAR76@@3VSprite@@A target ?UnusedButton76Drawing@@3VSprite@@A
Sprite UnusedButton76Drawing;  // 0x00779670

// RECOVERY_OBJECT: v4 0x007AB430 ?g_UNUSED_SPRITE_VAR77@@3VSprite@@A target ?UnusedIfaceIcon77@@3VSprite@@A
Sprite UnusedIfaceIcon77;  // 0x007AB430

// RECOVERY_OBJECT: v4 0x00798CA0 ?g_UNUSED_SPRITE_VAR78@@3VSprite@@A target ?SpareInterfaceTile78@@3VSprite@@A
Sprite SpareInterfaceTile78;  // 0x00798CA0

// RECOVERY_OBJECT: v4 0x0078E040 ?g_UNUSED_SPRITE_VAR79@@3VSprite@@A target ?UnusedWindowSprite79@@3VSprite@@A
Sprite UnusedWindowSprite79;  // 0x0078E040

// RECOVERY_OBJECT: v1 0x007A67F0 ?g_UNUSED_SPRITE_VAR80@@3VSprite@@A
Sprite g_UNUSED_SPRITE_VAR80;  // 0x007A67F0

// RECOVERY_OBJECT: v4 0x00779618 ?g_UNUSED_SPRITE_VAR81@@3VSprite@@A target ?SpareButtonGraphic81@@3VSprite@@A
Sprite SpareButtonGraphic81;  // 0x00779618

// RECOVERY_OBJECT: v4 0x007ACB58 ?g_UNUSED_SPRITE_VAR82@@3VSprite@@A target ?UnusedWindowPic82@@3VSprite@@A
Sprite UnusedWindowPic82;  // 0x007ACB58

// RECOVERY_OBJECT: v4 0x007ACC20 ?g_UNUSED_SPRITE_VAR83@@3VSprite@@A target ?SpareButtonImage83@@3VSprite@@A
Sprite SpareButtonImage83;  // 0x007ACC20

// RECOVERY_OBJECT: v4 0x0077A5C8 0x0077AA6C ?g_BASEWIN_SPRITES@@3PAVSprite@@A 0x00450D90 target ?IfaceBasewinGraphics@@3PAVSprite@@A
Sprite IfaceBasewinGraphics[27];

// ORIGINAL: 0x0044CC20 _$E31 0x0044CC20-0x0044CC36 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot0x6820b0 selects initializer0x44cc20..0x44cc36, registering exit0x44cc40..0x44cc4a. Root independent complete decode confirms exclusive RET/JMP bounds; original/source-owned storage is0x798668 bound to?g_PCX_PARSE_TEMP_BUFFER1@@3VBuffer@@A.", "Original startup instruction evidence: [[\"0x44cc20\", \"mov\", \"ecx, 0x798668\"], [\"0x44cc25\", \"call\", \"0x5d7210\"], [\"0x44cc2a\", \"push\", \"0x44cc40\"], [\"0x44cc2f\", \"call\", \"0x645398\"], [\"0x44cc34\", \"pop\", \"ecx\"], [\"0x44cc35\", \"ret\", \"\"]]. Original exit instruction evidence: [[\"0x44cc40\", \"mov\", \"ecx, 0x798668\"], [\"0x44cc45\", \"jmp\", \"0x5d7410\"]]. Preserve constructor arguments, array counts/strides, registration and reverse destruction without authored callback stand-ins.", "Earlier complete build-iveupb5l physical src/buffer.cpp COFF selects _$E31 via .CRT$XCU, registering _$E29. Startup relocation targets: [\"?g_PCX_PARSE_TEMP_BUFFER1@@3VBuffer@@A\", \"??0Buffer@@QAE@XZ\", \"_$E29\", \"_atexit\"]; exit targets: [\"?g_PCX_PARSE_TEMP_BUFFER1@@3VBuffer@@A\", \"??1Buffer@@UAE@XZ\"]. Actual linked helper occurs once at CRT slot0x63f07c; selected same-owner order agrees with the pinned order.", "BaseWin/DesignWin definitions now precede their Wave globals as pinned. Existing DesignWin Wave mappings retain original names/spans and current helper overrides after fresh emission proof. Scalar constructor effects and array construction/cleanup belong to genuine source globals, classes and compiler-generated lifetime machinery.", "Current local labels are emission interpretations, not original debug names or recovered historical TU boundaries. Start bindings grant no allocation extent. Selected same-owner linked order is not full CRT/global-order, retained-selection, reference-target, dependency-provider, runtime or full-game acceptance. Guarded callbacks excluded; no claim grant or bug fix."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned ?g_PCX_PARSE_TEMP_BUFFER1@@3VBuffer@@A; preserve complete original identity and remaining restoration/structure obligations."}
// symbol    _$E116

// ORIGINAL: 0x0044CC40 _$E29 0x0044CC40-0x0044CC4A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot0x6820b0 selects initializer0x44cc20..0x44cc36, registering exit0x44cc40..0x44cc4a. Root independent complete decode confirms exclusive RET/JMP bounds; original/source-owned storage is0x798668 bound to?g_PCX_PARSE_TEMP_BUFFER1@@3VBuffer@@A.", "Original startup instruction evidence: [[\"0x44cc20\", \"mov\", \"ecx, 0x798668\"], [\"0x44cc25\", \"call\", \"0x5d7210\"], [\"0x44cc2a\", \"push\", \"0x44cc40\"], [\"0x44cc2f\", \"call\", \"0x645398\"], [\"0x44cc34\", \"pop\", \"ecx\"], [\"0x44cc35\", \"ret\", \"\"]]. Original exit instruction evidence: [[\"0x44cc40\", \"mov\", \"ecx, 0x798668\"], [\"0x44cc45\", \"jmp\", \"0x5d7410\"]]. Preserve constructor arguments, array counts/strides, registration and reverse destruction without authored callback stand-ins.", "Earlier complete build-iveupb5l physical src/buffer.cpp COFF selects _$E31 via .CRT$XCU, registering _$E29. Startup relocation targets: [\"?g_PCX_PARSE_TEMP_BUFFER1@@3VBuffer@@A\", \"??0Buffer@@QAE@XZ\", \"_$E29\", \"_atexit\"]; exit targets: [\"?g_PCX_PARSE_TEMP_BUFFER1@@3VBuffer@@A\", \"??1Buffer@@UAE@XZ\"]. Actual linked helper occurs once at CRT slot0x63f07c; selected same-owner order agrees with the pinned order.", "BaseWin/DesignWin definitions now precede their Wave globals as pinned. Existing DesignWin Wave mappings retain original names/spans and current helper overrides after fresh emission proof. Scalar constructor effects and array construction/cleanup belong to genuine source globals, classes and compiler-generated lifetime machinery.", "Current local labels are emission interpretations, not original debug names or recovered historical TU boundaries. Start bindings grant no allocation extent. Selected same-owner linked order is not full CRT/global-order, retained-selection, reference-target, dependency-provider, runtime or full-game acceptance. Guarded callbacks excluded; no claim grant or bug fix."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned ?g_PCX_PARSE_TEMP_BUFFER1@@3VBuffer@@A; preserve complete original identity and remaining restoration/structure obligations."}
// symbol    _$E114

// ORIGINAL: 0x0044CC50 _$E21 0x0044CC50-0x0044CC77 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot0x6820b4 selects initializer0x44cc50..0x44cc77, registering exit0x44cc80..0x44cc97. Root independent complete decode confirms exclusive RET/JMP bounds; original/source-owned storage is0x78e978 bound to?FactionsArt@@3PAUFactionArt@@A.", "Original startup instruction evidence: [[\"0x44cc50\", \"push\", \"0x456010\"], [\"0x44cc55\", \"push\", \"0x455f10\"], [\"0x44cc5a\", \"push\", \"8\"], [\"0x44cc5c\", \"push\", \"0x65c\"], [\"0x44cc61\", \"push\", \"0x78e978\"], [\"0x44cc66\", \"call\", \"0x6457c2\"], [\"0x44cc6b\", \"push\", \"0x44cc80\"], [\"0x44cc70\", \"call\", \"0x645398\"], [\"0x44cc75\", \"pop\", \"ecx\"], [\"0x44cc76\", \"ret\", \"\"]]. Original exit instruction evidence: [[\"0x44cc80\", \"push\", \"0x456010\"], [\"0x44cc85\", \"push\", \"8\"], [\"0x44cc87\", \"push\", \"0x65c\"], [\"0x44cc8c\", \"push\", \"0x78e978\"], [\"0x44cc91\", \"call\", \"0x6456e4\"], [\"0x44cc96\", \"ret\", \"\"]]. Preserve constructor arguments, array counts/strides, registration and reverse destruction without authored callback stand-ins.", "Earlier complete build-iveupb5l physical src/faction.cpp COFF selects _$E21 via .CRT$XCU, registering _$E19. Startup relocation targets: [\"??1FactionArt@@QAE@XZ\", \"??0FactionArt@@QAE@XZ\", \"?FactionsArt@@3PAUFactionArt@@A\", \"??_L@YGXPAXIHP6EX0@Z1@Z\", \"_$E19\", \"_atexit\"]; exit targets: [\"??1FactionArt@@QAE@XZ\", \"?FactionsArt@@3PAUFactionArt@@A\", \"??_M@YGXPAXIHP6EX0@Z@Z\"]. Actual linked helper occurs once at CRT slot0x63f240; selected same-owner order agrees with the pinned order.", "BaseWin/DesignWin definitions now precede their Wave globals as pinned. Existing DesignWin Wave mappings retain original names/spans and current helper overrides after fresh emission proof. Scalar constructor effects and array construction/cleanup belong to genuine source globals, classes and compiler-generated lifetime machinery.", "Current local labels are emission interpretations, not original debug names or recovered historical TU boundaries. Start bindings grant no allocation extent. Selected same-owner linked order is not full CRT/global-order, retained-selection, reference-target, dependency-provider, runtime or full-game acceptance. Guarded callbacks excluded; no claim grant or bug fix."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned ?FactionsArt@@3PAUFactionArt@@A; preserve complete original identity and remaining restoration/structure obligations."}
// symbol    _$E121

// ORIGINAL: 0x0044CC80 _$E19 0x0044CC80-0x0044CC97 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot0x6820b4 selects initializer0x44cc50..0x44cc77, registering exit0x44cc80..0x44cc97. Root independent complete decode confirms exclusive RET/JMP bounds; original/source-owned storage is0x78e978 bound to?FactionsArt@@3PAUFactionArt@@A.", "Original startup instruction evidence: [[\"0x44cc50\", \"push\", \"0x456010\"], [\"0x44cc55\", \"push\", \"0x455f10\"], [\"0x44cc5a\", \"push\", \"8\"], [\"0x44cc5c\", \"push\", \"0x65c\"], [\"0x44cc61\", \"push\", \"0x78e978\"], [\"0x44cc66\", \"call\", \"0x6457c2\"], [\"0x44cc6b\", \"push\", \"0x44cc80\"], [\"0x44cc70\", \"call\", \"0x645398\"], [\"0x44cc75\", \"pop\", \"ecx\"], [\"0x44cc76\", \"ret\", \"\"]]. Original exit instruction evidence: [[\"0x44cc80\", \"push\", \"0x456010\"], [\"0x44cc85\", \"push\", \"8\"], [\"0x44cc87\", \"push\", \"0x65c\"], [\"0x44cc8c\", \"push\", \"0x78e978\"], [\"0x44cc91\", \"call\", \"0x6456e4\"], [\"0x44cc96\", \"ret\", \"\"]]. Preserve constructor arguments, array counts/strides, registration and reverse destruction without authored callback stand-ins.", "Earlier complete build-iveupb5l physical src/faction.cpp COFF selects _$E21 via .CRT$XCU, registering _$E19. Startup relocation targets: [\"??1FactionArt@@QAE@XZ\", \"??0FactionArt@@QAE@XZ\", \"?FactionsArt@@3PAUFactionArt@@A\", \"??_L@YGXPAXIHP6EX0@Z1@Z\", \"_$E19\", \"_atexit\"]; exit targets: [\"??1FactionArt@@QAE@XZ\", \"?FactionsArt@@3PAUFactionArt@@A\", \"??_M@YGXPAXIHP6EX0@Z@Z\"]. Actual linked helper occurs once at CRT slot0x63f240; selected same-owner order agrees with the pinned order.", "BaseWin/DesignWin definitions now precede their Wave globals as pinned. Existing DesignWin Wave mappings retain original names/spans and current helper overrides after fresh emission proof. Scalar constructor effects and array construction/cleanup belong to genuine source globals, classes and compiler-generated lifetime machinery.", "Current local labels are emission interpretations, not original debug names or recovered historical TU boundaries. Start bindings grant no allocation extent. Selected same-owner linked order is not full CRT/global-order, retained-selection, reference-target, dependency-provider, runtime or full-game acceptance. Guarded callbacks excluded; no claim grant or bug fix."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned ?FactionsArt@@3PAUFactionArt@@A; preserve complete original identity and remaining restoration/structure obligations."}
// symbol    _$E119

// ORIGINAL: 0x0044CCA0 _$E136 0x0044CCA0-0x0044CCC4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006820B8 selects init 0x0044CCA0-0x0044CCC4, registering fini 0x0044CCD0-0x0044CCE4; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007794D8; array count 3, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E136 via .CRT$XCU and registers _$E134, with relocations naming ?g_IFACE_CLOSE_X_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_IFACE_CLOSE_X_SPRITES; no callback body is authored."}
// symbol    _$E126

// ORIGINAL: 0x0044CCD0 _$E134 0x0044CCD0-0x0044CCE4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006820B8 selects init 0x0044CCA0-0x0044CCC4, registering fini 0x0044CCD0-0x0044CCE4; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007794D8; array count 3, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E136 via .CRT$XCU and registers _$E134, with relocations naming ?g_IFACE_CLOSE_X_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_IFACE_CLOSE_X_SPRITES; no callback body is authored."}
// symbol    _$E124

// ORIGINAL: 0x0044CCF0 _$E141 0x0044CCF0-0x0044CD14 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006820BC selects init 0x0044CCF0-0x0044CD14, registering fini 0x0044CD20-0x0044CD34; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007AC290; array count 51, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E141 via .CRT$XCU and registers _$E139, with relocations naming ?g_IFACE_BOX_SPRITES1@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_IFACE_BOX_SPRITES1; no callback body is authored."}
// symbol    _$E131

// ORIGINAL: 0x0044CD20 _$E139 0x0044CD20-0x0044CD34 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006820BC selects init 0x0044CCF0-0x0044CD14, registering fini 0x0044CD20-0x0044CD34; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007AC290; array count 51, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E141 via .CRT$XCU and registers _$E139, with relocations naming ?g_IFACE_BOX_SPRITES1@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_IFACE_BOX_SPRITES1; no callback body is authored."}
// symbol    _$E129

// ORIGINAL: 0x0044CD40 _$E146 0x0044CD40-0x0044CD64 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006820C0 selects init 0x0044CD40-0x0044CD64, registering fini 0x0044CD70-0x0044CD84; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0076DC98; array count 51, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E146 via .CRT$XCU and registers _$E144, with relocations naming ?g_IFACE_BOX_SPRITES2@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_IFACE_BOX_SPRITES2; no callback body is authored."}
// symbol    _$E136

// ORIGINAL: 0x0044CD70 _$E144 0x0044CD70-0x0044CD84 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006820C0 selects init 0x0044CD40-0x0044CD64, registering fini 0x0044CD70-0x0044CD84; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0076DC98; array count 51, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E146 via .CRT$XCU and registers _$E144, with relocations naming ?g_IFACE_BOX_SPRITES2@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_IFACE_BOX_SPRITES2; no callback body is authored."}
// symbol    _$E134

// ORIGINAL: 0x0044CD90 _$E151 0x0044CD90-0x0044CDB4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006820C4 selects init 0x0044CD90-0x0044CDB4, registering fini 0x0044CDC0-0x0044CDD4; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078AE58; array count 51, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E151 via .CRT$XCU and registers _$E149, with relocations naming ?g_IFACE_BOX_SPRITES3@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_IFACE_BOX_SPRITES3; no callback body is authored."}
// symbol    _$E141

// ORIGINAL: 0x0044CDC0 _$E149 0x0044CDC0-0x0044CDD4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006820C4 selects init 0x0044CD90-0x0044CDB4, registering fini 0x0044CDC0-0x0044CDD4; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078AE58; array count 51, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E151 via .CRT$XCU and registers _$E149, with relocations naming ?g_IFACE_BOX_SPRITES3@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_IFACE_BOX_SPRITES3; no callback body is authored."}
// symbol    _$E139

// ORIGINAL: 0x0044CDE0 _$E156 0x0044CDE0-0x0044CE04 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006820C8 selects init 0x0044CDE0-0x0044CE04, registering fini 0x0044CE10-0x0044CE24; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078CC60; array count 51, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E156 via .CRT$XCU and registers _$E154, with relocations naming ?g_IFACE_BOX_SPRITES4@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_IFACE_BOX_SPRITES4; no callback body is authored."}
// symbol    _$E146

// ORIGINAL: 0x0044CE10 _$E154 0x0044CE10-0x0044CE24 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006820C8 selects init 0x0044CDE0-0x0044CE04, registering fini 0x0044CE10-0x0044CE24; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078CC60; array count 51, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E156 via .CRT$XCU and registers _$E154, with relocations naming ?g_IFACE_BOX_SPRITES4@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_IFACE_BOX_SPRITES4; no callback body is authored."}
// symbol    _$E144

// ORIGINAL: 0x0044CE30 _$E161 0x0044CE30-0x0044CE54 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006820CC selects init 0x0044CE30-0x0044CE54, registering fini 0x0044CE60-0x0044CE74; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00779CB0; array count 51, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E161 via .CRT$XCU and registers _$E159, with relocations naming ?g_IFACE_BOX_SPRITES5@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_IFACE_BOX_SPRITES5; no callback body is authored."}
// symbol    _$E151

// ORIGINAL: 0x0044CE60 _$E159 0x0044CE60-0x0044CE74 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006820CC selects init 0x0044CE30-0x0044CE54, registering fini 0x0044CE60-0x0044CE74; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00779CB0; array count 51, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E161 via .CRT$XCU and registers _$E159, with relocations naming ?g_IFACE_BOX_SPRITES5@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_IFACE_BOX_SPRITES5; no callback body is authored."}
// symbol    _$E149

// ORIGINAL: 0x0044CE80 _$E166 0x0044CE80-0x0044CEA4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006820D0 selects init 0x0044CE80-0x0044CEA4, registering fini 0x0044CEB0-0x0044CEC4; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007A6978; array count 51, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E166 via .CRT$XCU and registers _$E164, with relocations naming ?g_IFACE_BOX_SPRITES6@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_IFACE_BOX_SPRITES6; no callback body is authored."}
// symbol    _$E156

// ORIGINAL: 0x0044CEB0 _$E164 0x0044CEB0-0x0044CEC4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006820D0 selects init 0x0044CE80-0x0044CEA4, registering fini 0x0044CEB0-0x0044CEC4; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007A6978; array count 51, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E166 via .CRT$XCU and registers _$E164, with relocations naming ?g_IFACE_BOX_SPRITES6@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_IFACE_BOX_SPRITES6; no callback body is authored."}
// symbol    _$E154

// ORIGINAL: 0x0044CED0 _$E171 0x0044CED0-0x0044CEF4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006820D4 selects init 0x0044CED0-0x0044CEF4, registering fini 0x0044CF00-0x0044CF14; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078E0A0; array count 51, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E171 via .CRT$XCU and registers _$E169, with relocations naming ?g_IFACE_BOX_SPRITES7@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_IFACE_BOX_SPRITES7; no callback body is authored."}
// symbol    _$E161

// ORIGINAL: 0x0044CF00 _$E169 0x0044CF00-0x0044CF14 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006820D4 selects init 0x0044CED0-0x0044CEF4, registering fini 0x0044CF00-0x0044CF14; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078E0A0; array count 51, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E171 via .CRT$XCU and registers _$E169, with relocations naming ?g_IFACE_BOX_SPRITES7@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_IFACE_BOX_SPRITES7; no callback body is authored."}
// symbol    _$E159

// ORIGINAL: 0x0044CF20 _$E176 0x0044CF20-0x0044CF44 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006820D8 selects init 0x0044CF20-0x0044CF44, registering fini 0x0044CF50-0x0044CF64; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0075B950; array count 51, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E176 via .CRT$XCU and registers _$E174, with relocations naming ?g_IFACE_BOX_SPRITES8@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_IFACE_BOX_SPRITES8; no callback body is authored."}
// symbol    _$E166

// ORIGINAL: 0x0044CF50 _$E174 0x0044CF50-0x0044CF64 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006820D8 selects init 0x0044CF20-0x0044CF44, registering fini 0x0044CF50-0x0044CF64; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0075B950; array count 51, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E176 via .CRT$XCU and registers _$E174, with relocations naming ?g_IFACE_BOX_SPRITES8@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_IFACE_BOX_SPRITES8; no callback body is authored."}
// symbol    _$E164

// ORIGINAL: 0x0044CF70 _$E36 0x0044CF70-0x0044CF97 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot0x6820dc selects initializer0x44cf70..0x44cf97, registering exit0x44cfa0..0x44cfb7. Root independent complete decode confirms exclusive RET/JMP bounds; original/source-owned storage is0x75c218 bound to?g_IFACE_BOX_SPRITE_BUFFERS@@3PAVBuffer@@A.", "Original startup instruction evidence: [[\"0x44cf70\", \"push\", \"0x5d7410\"], [\"0x44cf75\", \"push\", \"0x5d7210\"], [\"0x44cf7a\", \"push\", \"0x33\"], [\"0x44cf7c\", \"push\", \"0x588\"], [\"0x44cf81\", \"push\", \"0x75c218\"], [\"0x44cf86\", \"call\", \"0x6457c2\"], [\"0x44cf8b\", \"push\", \"0x44cfa0\"], [\"0x44cf90\", \"call\", \"0x645398\"], [\"0x44cf95\", \"pop\", \"ecx\"], [\"0x44cf96\", \"ret\", \"\"]]. Original exit instruction evidence: [[\"0x44cfa0\", \"push\", \"0x5d7410\"], [\"0x44cfa5\", \"push\", \"0x33\"], [\"0x44cfa7\", \"push\", \"0x588\"], [\"0x44cfac\", \"push\", \"0x75c218\"], [\"0x44cfb1\", \"call\", \"0x6456e4\"], [\"0x44cfb6\", \"ret\", \"\"]]. Preserve constructor arguments, array counts/strides, registration and reverse destruction without authored callback stand-ins.", "Earlier complete build-iveupb5l physical src/buffer.cpp COFF selects _$E36 via .CRT$XCU, registering _$E34. Startup relocation targets: [\"??1Buffer@@UAE@XZ\", \"??0Buffer@@QAE@XZ\", \"?g_IFACE_BOX_SPRITE_BUFFERS@@3PAVBuffer@@A\", \"??_L@YGXPAXIHP6EX0@Z1@Z\", \"_$E34\", \"_atexit\"]; exit targets: [\"??1Buffer@@UAE@XZ\", \"?g_IFACE_BOX_SPRITE_BUFFERS@@3PAVBuffer@@A\", \"??_M@YGXPAXIHP6EX0@Z@Z\"]. Actual linked helper occurs once at CRT slot0x63f080; selected same-owner order agrees with the pinned order.", "BaseWin/DesignWin definitions now precede their Wave globals as pinned. Existing DesignWin Wave mappings retain original names/spans and current helper overrides after fresh emission proof. Scalar constructor effects and array construction/cleanup belong to genuine source globals, classes and compiler-generated lifetime machinery.", "Current local labels are emission interpretations, not original debug names or recovered historical TU boundaries. Start bindings grant no allocation extent. Selected same-owner linked order is not full CRT/global-order, retained-selection, reference-target, dependency-provider, runtime or full-game acceptance. Guarded callbacks excluded; no claim grant or bug fix."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned ?g_IFACE_BOX_SPRITE_BUFFERS@@3PAVBuffer@@A; preserve complete original identity and remaining restoration/structure obligations."}
// symbol    _$E171

// ORIGINAL: 0x0044CFA0 _$E34 0x0044CFA0-0x0044CFB7 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot0x6820dc selects initializer0x44cf70..0x44cf97, registering exit0x44cfa0..0x44cfb7. Root independent complete decode confirms exclusive RET/JMP bounds; original/source-owned storage is0x75c218 bound to?g_IFACE_BOX_SPRITE_BUFFERS@@3PAVBuffer@@A.", "Original startup instruction evidence: [[\"0x44cf70\", \"push\", \"0x5d7410\"], [\"0x44cf75\", \"push\", \"0x5d7210\"], [\"0x44cf7a\", \"push\", \"0x33\"], [\"0x44cf7c\", \"push\", \"0x588\"], [\"0x44cf81\", \"push\", \"0x75c218\"], [\"0x44cf86\", \"call\", \"0x6457c2\"], [\"0x44cf8b\", \"push\", \"0x44cfa0\"], [\"0x44cf90\", \"call\", \"0x645398\"], [\"0x44cf95\", \"pop\", \"ecx\"], [\"0x44cf96\", \"ret\", \"\"]]. Original exit instruction evidence: [[\"0x44cfa0\", \"push\", \"0x5d7410\"], [\"0x44cfa5\", \"push\", \"0x33\"], [\"0x44cfa7\", \"push\", \"0x588\"], [\"0x44cfac\", \"push\", \"0x75c218\"], [\"0x44cfb1\", \"call\", \"0x6456e4\"], [\"0x44cfb6\", \"ret\", \"\"]]. Preserve constructor arguments, array counts/strides, registration and reverse destruction without authored callback stand-ins.", "Earlier complete build-iveupb5l physical src/buffer.cpp COFF selects _$E36 via .CRT$XCU, registering _$E34. Startup relocation targets: [\"??1Buffer@@UAE@XZ\", \"??0Buffer@@QAE@XZ\", \"?g_IFACE_BOX_SPRITE_BUFFERS@@3PAVBuffer@@A\", \"??_L@YGXPAXIHP6EX0@Z1@Z\", \"_$E34\", \"_atexit\"]; exit targets: [\"??1Buffer@@UAE@XZ\", \"?g_IFACE_BOX_SPRITE_BUFFERS@@3PAVBuffer@@A\", \"??_M@YGXPAXIHP6EX0@Z@Z\"]. Actual linked helper occurs once at CRT slot0x63f080; selected same-owner order agrees with the pinned order.", "BaseWin/DesignWin definitions now precede their Wave globals as pinned. Existing DesignWin Wave mappings retain original names/spans and current helper overrides after fresh emission proof. Scalar constructor effects and array construction/cleanup belong to genuine source globals, classes and compiler-generated lifetime machinery.", "Current local labels are emission interpretations, not original debug names or recovered historical TU boundaries. Start bindings grant no allocation extent. Selected same-owner linked order is not full CRT/global-order, retained-selection, reference-target, dependency-provider, runtime or full-game acceptance. Guarded callbacks excluded; no claim grant or bug fix."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned ?g_IFACE_BOX_SPRITE_BUFFERS@@3PAVBuffer@@A; preserve complete original identity and remaining restoration/structure obligations."}
// symbol    _$E169

// ORIGINAL: 0x0044CFC0 _$E181 0x0044CFC0-0x0044CFD6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006820E0 selects init 0x0044CFC0-0x0044CFD6, registering fini 0x0044CFE0-0x0044CFEA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007921E8; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E181 via .CRT$XCU and registers _$E179, with relocations naming ?g_IFACE_STD_POPUPS_TOP_LEFT_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_IFACE_STD_POPUPS_TOP_LEFT_SPRITE; no callback body is authored."}
// symbol    _$E176

// ORIGINAL: 0x0044CFE0 _$E179 0x0044CFE0-0x0044CFEA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006820E0 selects init 0x0044CFC0-0x0044CFD6, registering fini 0x0044CFE0-0x0044CFEA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007921E8; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E181 via .CRT$XCU and registers _$E179, with relocations naming ?g_IFACE_STD_POPUPS_TOP_LEFT_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_IFACE_STD_POPUPS_TOP_LEFT_SPRITE; no callback body is authored."}
// symbol    _$E174

// ORIGINAL: 0x0044CFF0 _$E186 0x0044CFF0-0x0044D006 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006820E4 selects init 0x0044CFF0-0x0044D006, registering fini 0x0044D010-0x0044D01A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00779478; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E186 via .CRT$XCU and registers _$E184, with relocations naming ?g_IFACE_STD_POPUPS_TOP_RIGHT_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_IFACE_STD_POPUPS_TOP_RIGHT_SPRITE; no callback body is authored."}
// symbol    _$E181

// ORIGINAL: 0x0044D010 _$E184 0x0044D010-0x0044D01A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006820E4 selects init 0x0044CFF0-0x0044D006, registering fini 0x0044D010-0x0044D01A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00779478; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E186 via .CRT$XCU and registers _$E184, with relocations naming ?g_IFACE_STD_POPUPS_TOP_RIGHT_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_IFACE_STD_POPUPS_TOP_RIGHT_SPRITE; no callback body is authored."}
// symbol    _$E179

// ORIGINAL: 0x0044D020 _$E191 0x0044D020-0x0044D036 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006820E8 selects init 0x0044D020-0x0044D036, registering fini 0x0044D040-0x0044D04A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007AC1C0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E191 via .CRT$XCU and registers _$E189, with relocations naming ?g_IFACE_STD_POPUPS_BOT_LEFT_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_IFACE_STD_POPUPS_BOT_LEFT_SPRITE; no callback body is authored."}
// symbol    _$E186

// ORIGINAL: 0x0044D040 _$E189 0x0044D040-0x0044D04A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006820E8 selects init 0x0044D020-0x0044D036, registering fini 0x0044D040-0x0044D04A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007AC1C0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E191 via .CRT$XCU and registers _$E189, with relocations naming ?g_IFACE_STD_POPUPS_BOT_LEFT_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_IFACE_STD_POPUPS_BOT_LEFT_SPRITE; no callback body is authored."}
// symbol    _$E184

// ORIGINAL: 0x0044D050 _$E196 0x0044D050-0x0044D066 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006820EC selects init 0x0044D050-0x0044D066, registering fini 0x0044D070-0x0044D07A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007AB400; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E196 via .CRT$XCU and registers _$E194, with relocations naming ?g_IFACE_STD_POPUPS_BOT_RIGHT_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_IFACE_STD_POPUPS_BOT_RIGHT_SPRITE; no callback body is authored."}
// symbol    _$E191

// ORIGINAL: 0x0044D070 _$E194 0x0044D070-0x0044D07A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006820EC selects init 0x0044D050-0x0044D066, registering fini 0x0044D070-0x0044D07A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007AB400; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E196 via .CRT$XCU and registers _$E194, with relocations naming ?g_IFACE_STD_POPUPS_BOT_RIGHT_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_IFACE_STD_POPUPS_BOT_RIGHT_SPRITE; no callback body is authored."}
// symbol    _$E189

// ORIGINAL: 0x0044D080 _$E201 0x0044D080-0x0044D096 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006820F0 selects init 0x0044D080-0x0044D096, registering fini 0x0044D0A0-0x0044D0AA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007793F0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E201 via .CRT$XCU and registers _$E199, with relocations naming ?g_IFACE_STD_POPUPS_TOP_MID_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_IFACE_STD_POPUPS_TOP_MID_SPRITE; no callback body is authored."}
// symbol    _$E196

// ORIGINAL: 0x0044D0A0 _$E199 0x0044D0A0-0x0044D0AA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006820F0 selects init 0x0044D080-0x0044D096, registering fini 0x0044D0A0-0x0044D0AA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007793F0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E201 via .CRT$XCU and registers _$E199, with relocations naming ?g_IFACE_STD_POPUPS_TOP_MID_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_IFACE_STD_POPUPS_TOP_MID_SPRITE; no callback body is authored."}
// symbol    _$E194

// ORIGINAL: 0x0044D0B0 _$E206 0x0044D0B0-0x0044D0C6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006820F4 selects init 0x0044D0B0-0x0044D0C6, registering fini 0x0044D0D0-0x0044D0DA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007871D0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E206 via .CRT$XCU and registers _$E204, with relocations naming ?g_IFACE_STD_POPUPS_BOT_MID_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_IFACE_STD_POPUPS_BOT_MID_SPRITE; no callback body is authored."}
// symbol    _$E201

// ORIGINAL: 0x0044D0D0 _$E204 0x0044D0D0-0x0044D0DA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006820F4 selects init 0x0044D0B0-0x0044D0C6, registering fini 0x0044D0D0-0x0044D0DA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007871D0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E206 via .CRT$XCU and registers _$E204, with relocations naming ?g_IFACE_STD_POPUPS_BOT_MID_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_IFACE_STD_POPUPS_BOT_MID_SPRITE; no callback body is authored."}
// symbol    _$E199

// ORIGINAL: 0x0044D0E0 _$E211 0x0044D0E0-0x0044D0F6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006820F8 selects init 0x0044D0E0-0x0044D0F6, registering fini 0x0044D100-0x0044D10A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007ACFB0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E211 via .CRT$XCU and registers _$E209, with relocations naming ?g_IFACE_STD_POPUPS_MID_LEFT_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_IFACE_STD_POPUPS_MID_LEFT_SPRITE; no callback body is authored."}
// symbol    _$E206

// ORIGINAL: 0x0044D100 _$E209 0x0044D100-0x0044D10A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006820F8 selects init 0x0044D0E0-0x0044D0F6, registering fini 0x0044D100-0x0044D10A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007ACFB0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E211 via .CRT$XCU and registers _$E209, with relocations naming ?g_IFACE_STD_POPUPS_MID_LEFT_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_IFACE_STD_POPUPS_MID_LEFT_SPRITE; no callback body is authored."}
// symbol    _$E204

// ORIGINAL: 0x0044D110 _$E216 0x0044D110-0x0044D126 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006820FC selects init 0x0044D110-0x0044D126, registering fini 0x0044D130-0x0044D13A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0075B058; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E216 via .CRT$XCU and registers _$E214, with relocations naming ?g_IFACE_STD_POPUPS_MID_RIGHT_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_IFACE_STD_POPUPS_MID_RIGHT_SPRITE; no callback body is authored."}
// symbol    _$E211

// ORIGINAL: 0x0044D130 _$E214 0x0044D130-0x0044D13A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006820FC selects init 0x0044D110-0x0044D126, registering fini 0x0044D130-0x0044D13A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0075B058; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E216 via .CRT$XCU and registers _$E214, with relocations naming ?g_IFACE_STD_POPUPS_MID_RIGHT_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_IFACE_STD_POPUPS_MID_RIGHT_SPRITE; no callback body is authored."}
// symbol    _$E209

// ORIGINAL: 0x0044D140 _$E41 0x0044D140-0x0044D156 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot0x682100 selects initializer0x44d140..0x44d156, registering exit0x44d160..0x44d16a. Root independent complete decode confirms exclusive RET/JMP bounds; original/source-owned storage is0x77aa70 bound to?g_IFACE_STD_POPUPS_MIDDLE_BUFFER@@3VBuffer@@A.", "Original startup instruction evidence: [[\"0x44d140\", \"mov\", \"ecx, 0x77aa70\"], [\"0x44d145\", \"call\", \"0x5d7210\"], [\"0x44d14a\", \"push\", \"0x44d160\"], [\"0x44d14f\", \"call\", \"0x645398\"], [\"0x44d154\", \"pop\", \"ecx\"], [\"0x44d155\", \"ret\", \"\"]]. Original exit instruction evidence: [[\"0x44d160\", \"mov\", \"ecx, 0x77aa70\"], [\"0x44d165\", \"jmp\", \"0x5d7410\"]]. Preserve constructor arguments, array counts/strides, registration and reverse destruction without authored callback stand-ins.", "Earlier complete build-iveupb5l physical src/buffer.cpp COFF selects _$E41 via .CRT$XCU, registering _$E39. Startup relocation targets: [\"?g_IFACE_STD_POPUPS_MIDDLE_BUFFER@@3VBuffer@@A\", \"??0Buffer@@QAE@XZ\", \"_$E39\", \"_atexit\"]; exit targets: [\"?g_IFACE_STD_POPUPS_MIDDLE_BUFFER@@3VBuffer@@A\", \"??1Buffer@@UAE@XZ\"]. Actual linked helper occurs once at CRT slot0x63f084; selected same-owner order agrees with the pinned order.", "BaseWin/DesignWin definitions now precede their Wave globals as pinned. Existing DesignWin Wave mappings retain original names/spans and current helper overrides after fresh emission proof. Scalar constructor effects and array construction/cleanup belong to genuine source globals, classes and compiler-generated lifetime machinery.", "Current local labels are emission interpretations, not original debug names or recovered historical TU boundaries. Start bindings grant no allocation extent. Selected same-owner linked order is not full CRT/global-order, retained-selection, reference-target, dependency-provider, runtime or full-game acceptance. Guarded callbacks excluded; no claim grant or bug fix."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned ?g_IFACE_STD_POPUPS_MIDDLE_BUFFER@@3VBuffer@@A; preserve complete original identity and remaining restoration/structure obligations."}
// symbol    _$E216

// ORIGINAL: 0x0044D160 _$E39 0x0044D160-0x0044D16A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot0x682100 selects initializer0x44d140..0x44d156, registering exit0x44d160..0x44d16a. Root independent complete decode confirms exclusive RET/JMP bounds; original/source-owned storage is0x77aa70 bound to?g_IFACE_STD_POPUPS_MIDDLE_BUFFER@@3VBuffer@@A.", "Original startup instruction evidence: [[\"0x44d140\", \"mov\", \"ecx, 0x77aa70\"], [\"0x44d145\", \"call\", \"0x5d7210\"], [\"0x44d14a\", \"push\", \"0x44d160\"], [\"0x44d14f\", \"call\", \"0x645398\"], [\"0x44d154\", \"pop\", \"ecx\"], [\"0x44d155\", \"ret\", \"\"]]. Original exit instruction evidence: [[\"0x44d160\", \"mov\", \"ecx, 0x77aa70\"], [\"0x44d165\", \"jmp\", \"0x5d7410\"]]. Preserve constructor arguments, array counts/strides, registration and reverse destruction without authored callback stand-ins.", "Earlier complete build-iveupb5l physical src/buffer.cpp COFF selects _$E41 via .CRT$XCU, registering _$E39. Startup relocation targets: [\"?g_IFACE_STD_POPUPS_MIDDLE_BUFFER@@3VBuffer@@A\", \"??0Buffer@@QAE@XZ\", \"_$E39\", \"_atexit\"]; exit targets: [\"?g_IFACE_STD_POPUPS_MIDDLE_BUFFER@@3VBuffer@@A\", \"??1Buffer@@UAE@XZ\"]. Actual linked helper occurs once at CRT slot0x63f084; selected same-owner order agrees with the pinned order.", "BaseWin/DesignWin definitions now precede their Wave globals as pinned. Existing DesignWin Wave mappings retain original names/spans and current helper overrides after fresh emission proof. Scalar constructor effects and array construction/cleanup belong to genuine source globals, classes and compiler-generated lifetime machinery.", "Current local labels are emission interpretations, not original debug names or recovered historical TU boundaries. Start bindings grant no allocation extent. Selected same-owner linked order is not full CRT/global-order, retained-selection, reference-target, dependency-provider, runtime or full-game acceptance. Guarded callbacks excluded; no claim grant or bug fix."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned ?g_IFACE_STD_POPUPS_MIDDLE_BUFFER@@3VBuffer@@A; preserve complete original identity and remaining restoration/structure obligations."}
// symbol    _$E214

// ORIGINAL: 0x0044D170 _$E36 0x0044D170-0x0044D186 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682104 selects init 0x0044D170-0x0044D186, registering fini 0x0044D190-0x0044D19A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00791D68; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_CAVIARDATA_VAR1; no callback body is authored."}
// symbol    _$E221

// ORIGINAL: 0x0044D190 _$E34 0x0044D190-0x0044D19A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682104 selects init 0x0044D170-0x0044D186, registering fini 0x0044D190-0x0044D19A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00791D68; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_CAVIARDATA_VAR1; no callback body is authored."}
// symbol    _$E219

// ORIGINAL: 0x0044D1A0 _$E41 0x0044D1A0-0x0044D1B6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682108 selects init 0x0044D1A0-0x0044D1B6, registering fini 0x0044D1C0-0x0044D1CA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007ACCA0; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_SSF_CAVIARDATA; no callback body is authored."}
// symbol    _$E226

// ORIGINAL: 0x0044D1C0 _$E39 0x0044D1C0-0x0044D1CA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682108 selects init 0x0044D1A0-0x0044D1B6, registering fini 0x0044D1C0-0x0044D1CA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007ACCA0; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_SSF_CAVIARDATA; no callback body is authored."}
// symbol    _$E224

// ORIGINAL: 0x0044D1D0 _$E46 0x0044D1D0-0x0044D1E6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068210C selects init 0x0044D1D0-0x0044D1E6, registering fini 0x0044D1F0-0x0044D1FA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0079A6A0; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_SDP_CAVIARDATA; no callback body is authored."}
// symbol    _$E231

// ORIGINAL: 0x0044D1F0 _$E44 0x0044D1F0-0x0044D1FA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068210C selects init 0x0044D1D0-0x0044D1E6, registering fini 0x0044D1F0-0x0044D1FA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0079A6A0; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_SDP_CAVIARDATA; no callback body is authored."}
// symbol    _$E229

// ORIGINAL: 0x0044D200 _$E51 0x0044D200-0x0044D216 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682110 selects init 0x0044D200-0x0044D216, registering fini 0x0044D220-0x0044D22A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00787E48; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_SAS_CAVIARDATA; no callback body is authored."}
// symbol    _$E236

// ORIGINAL: 0x0044D220 _$E49 0x0044D220-0x0044D22A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682110 selects init 0x0044D200-0x0044D216, registering fini 0x0044D220-0x0044D22A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00787E48; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_SAS_CAVIARDATA; no callback body is authored."}
// symbol    _$E234

// ORIGINAL: 0x0044D230 _$E56 0x0044D230-0x0044D246 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682114 selects init 0x0044D230-0x0044D246, registering fini 0x0044D250-0x0044D25A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00799228; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_SCD_CAVIARDATA; no callback body is authored."}
// symbol    _$E241

// ORIGINAL: 0x0044D250 _$E54 0x0044D250-0x0044D25A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682114 selects init 0x0044D230-0x0044D246, registering fini 0x0044D250-0x0044D25A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00799228; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_SCD_CAVIARDATA; no callback body is authored."}
// symbol    _$E239

// ORIGINAL: 0x0044D260 _$E61 0x0044D260-0x0044D276 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682118 selects init 0x0044D260-0x0044D276, registering fini 0x0044D280-0x0044D28A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007ACC90; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_SCJ_CAVIARDATA; no callback body is authored."}
// symbol    _$E246

// ORIGINAL: 0x0044D280 _$E59 0x0044D280-0x0044D28A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682118 selects init 0x0044D260-0x0044D276, registering fini 0x0044D280-0x0044D28A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007ACC90; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_SCJ_CAVIARDATA; no callback body is authored."}
// symbol    _$E244

// ORIGINAL: 0x0044D290 _$E66 0x0044D290-0x0044D2A6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068211C selects init 0x0044D290-0x0044D2A6, registering fini 0x0044D2B0-0x0044D2BA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0077A578; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_SAGS_CAVIARDATA; no callback body is authored."}
// symbol    _$E251

// ORIGINAL: 0x0044D2B0 _$E64 0x0044D2B0-0x0044D2BA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068211C selects init 0x0044D290-0x0044D2A6, registering fini 0x0044D2B0-0x0044D2BA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0077A578; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_SAGS_CAVIARDATA; no callback body is authored."}
// symbol    _$E249

// ORIGINAL: 0x0044D2C0 _$E71 0x0044D2C0-0x0044D2D6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682120 selects init 0x0044D2C0-0x0044D2D6, registering fini 0x0044D2E0-0x0044D2EA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0079A6B0; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_SFT_CAVIARDATA; no callback body is authored."}
// symbol    _$E256

// ORIGINAL: 0x0044D2E0 _$E69 0x0044D2E0-0x0044D2EA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682120 selects init 0x0044D2C0-0x0044D2D6, registering fini 0x0044D2E0-0x0044D2EA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0079A6B0; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_SFT_CAVIARDATA; no callback body is authored."}
// symbol    _$E254

// ORIGINAL: 0x0044D2F0 _$E76 0x0044D2F0-0x0044D306 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682124 selects init 0x0044D2F0-0x0044D306, registering fini 0x0044D310-0x0044D31A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007765B0; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_VHR_CAVIARDATA1; no callback body is authored."}
// symbol    _$E261

// ORIGINAL: 0x0044D310 _$E74 0x0044D310-0x0044D31A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682124 selects init 0x0044D2F0-0x0044D306, registering fini 0x0044D310-0x0044D31A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007765B0; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_VHR_CAVIARDATA1; no callback body is authored."}
// symbol    _$E259

// ORIGINAL: 0x0044D320 _$E81 0x0044D320-0x0044D336 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682128 selects init 0x0044D320-0x0044D336, registering fini 0x0044D340-0x0044D34A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078A5E0; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_SHT_CAVIARDATA; no callback body is authored."}
// symbol    _$E266

// ORIGINAL: 0x0044D340 _$E79 0x0044D340-0x0044D34A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682128 selects init 0x0044D320-0x0044D336, registering fini 0x0044D340-0x0044D34A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078A5E0; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_SHT_CAVIARDATA; no callback body is authored."}
// symbol    _$E264

// ORIGINAL: 0x0044D350 _$E86 0x0044D350-0x0044D366 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068212C selects init 0x0044D350-0x0044D366, registering fini 0x0044D370-0x0044D37A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078A300; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_SRB_CAVIARDATA; no callback body is authored."}
// symbol    _$E271

// ORIGINAL: 0x0044D370 _$E84 0x0044D370-0x0044D37A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068212C selects init 0x0044D350-0x0044D366, registering fini 0x0044D370-0x0044D37A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078A300; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_SRB_CAVIARDATA; no callback body is authored."}
// symbol    _$E269

// ORIGINAL: 0x0044D380 _$E91 0x0044D380-0x0044D396 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682130 selects init 0x0044D380-0x0044D396, registering fini 0x0044D3A0-0x0044D3AA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007AC030; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_ASAS_CAVIARDATA; no callback body is authored."}
// symbol    _$E276

// ORIGINAL: 0x0044D3A0 _$E89 0x0044D3A0-0x0044D3AA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682130 selects init 0x0044D380-0x0044D396, registering fini 0x0044D3A0-0x0044D3AA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007AC030; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_ASAS_CAVIARDATA; no callback body is authored."}
// symbol    _$E274

// ORIGINAL: 0x0044D3B0 _$E96 0x0044D3B0-0x0044D3C6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682134 selects init 0x0044D3B0-0x0044D3C6, registering fini 0x0044D3D0-0x0044D3DA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007ACCC0; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_RESLASER_CAVIARDATA; no callback body is authored."}
// symbol    _$E281

// ORIGINAL: 0x0044D3D0 _$E94 0x0044D3D0-0x0044D3DA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682134 selects init 0x0044D3B0-0x0044D3C6, registering fini 0x0044D3D0-0x0044D3DA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007ACCC0; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_RESLASER_CAVIARDATA; no callback body is authored."}
// symbol    _$E279

// ORIGINAL: 0x0044D3E0 _$E101 0x0044D3E0-0x0044D3F6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682138 selects init 0x0044D3E0-0x0044D3F6, registering fini 0x0044D400-0x0044D40A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007A7900; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_RESBOLT_CAVIARDATA; no callback body is authored."}
// symbol    _$E286

// ORIGINAL: 0x0044D400 _$E99 0x0044D400-0x0044D40A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682138 selects init 0x0044D3E0-0x0044D3F6, registering fini 0x0044D400-0x0044D40A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007A7900; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_RESBOLT_CAVIARDATA; no callback body is authored."}
// symbol    _$E284

// ORIGINAL: 0x0044D410 _$E106 0x0044D410-0x0044D426 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068213C selects init 0x0044D410-0x0044D426, registering fini 0x0044D430-0x0044D43A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007ACC10; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_FUNLOAD_CAVIARDATA; no callback body is authored."}
// symbol    _$E291

// ORIGINAL: 0x0044D430 _$E104 0x0044D430-0x0044D43A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068213C selects init 0x0044D410-0x0044D426, registering fini 0x0044D430-0x0044D43A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007ACC10; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_FUNLOAD_CAVIARDATA; no callback body is authored."}
// symbol    _$E289

// ORIGINAL: 0x0044D440 _$E111 0x0044D440-0x0044D456 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682140 selects init 0x0044D440-0x0044D456, registering fini 0x0044D460-0x0044D46A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00788028; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_TECLOAD_CAVIARDATA; no callback body is authored."}
// symbol    _$E296

// ORIGINAL: 0x0044D460 _$E109 0x0044D460-0x0044D46A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682140 selects init 0x0044D440-0x0044D456, registering fini 0x0044D460-0x0044D46A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00788028; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_TECLOAD_CAVIARDATA; no callback body is authored."}
// symbol    _$E294

// ORIGINAL: 0x0044D470 _$E116 0x0044D470-0x0044D486 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682144 selects init 0x0044D470-0x0044D486, registering fini 0x0044D490-0x0044D49A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00799E38; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_SP_DISSWAVE_CAVIARDATA; no callback body is authored."}
// symbol    _$E301

// ORIGINAL: 0x0044D490 _$E114 0x0044D490-0x0044D49A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682144 selects init 0x0044D470-0x0044D486, registering fini 0x0044D490-0x0044D49A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00799E38; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_SP_DISSWAVE_CAVIARDATA; no callback body is authored."}
// symbol    _$E299

// ORIGINAL: 0x0044D4A0 _$E121 0x0044D4A0-0x0044D4B6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682148 selects init 0x0044D4A0-0x0044D4B6, registering fini 0x0044D4C0-0x0044D4CA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007792A0; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_SP_MARINED_CAVIARDATA; no callback body is authored."}
// symbol    _$E306

// ORIGINAL: 0x0044D4C0 _$E119 0x0044D4C0-0x0044D4CA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682148 selects init 0x0044D4A0-0x0044D4B6, registering fini 0x0044D4C0-0x0044D4CA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007792A0; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_SP_MARINED_CAVIARDATA; no callback body is authored."}
// symbol    _$E304

// ORIGINAL: 0x0044D4D0 _$E126 0x0044D4D0-0x0044D4E6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068214C selects init 0x0044D4D0-0x0044D4E6, registering fini 0x0044D4F0-0x0044D4FA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0075AEF0; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_SP_NANOO_CAVIARDATA; no callback body is authored."}
// symbol    _$E311

// ORIGINAL: 0x0044D4F0 _$E124 0x0044D4F0-0x0044D4FA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068214C selects init 0x0044D4D0-0x0044D4E6, registering fini 0x0044D4F0-0x0044D4FA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0075AEF0; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_SP_NANOO_CAVIARDATA; no callback body is authored."}
// symbol    _$E309

// ORIGINAL: 0x0044D500 _$E131 0x0044D500-0x0044D516 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682150 selects init 0x0044D500-0x0044D516, registering fini 0x0044D520-0x0044D52A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007AD130; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_SP_SOPORIFIC_CAVIARDATA; no callback body is authored."}
// symbol    _$E316

// ORIGINAL: 0x0044D520 _$E129 0x0044D520-0x0044D52A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682150 selects init 0x0044D500-0x0044D516, registering fini 0x0044D520-0x0044D52A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007AD130; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_SP_SOPORIFIC_CAVIARDATA; no callback body is authored."}
// symbol    _$E314

// ORIGINAL: 0x0044D530 _$E136 0x0044D530-0x0044D546 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682154 selects init 0x0044D530-0x0044D546, registering fini 0x0044D550-0x0044D55A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007AD040; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_AA01_CAVIARDATA; no callback body is authored."}
// symbol    _$E321

// ORIGINAL: 0x0044D550 _$E134 0x0044D550-0x0044D55A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682154 selects init 0x0044D530-0x0044D546, registering fini 0x0044D550-0x0044D55A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007AD040; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_AA01_CAVIARDATA; no callback body is authored."}
// symbol    _$E319

// ORIGINAL: 0x0044D560 _$E141 0x0044D560-0x0044D576 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682158 selects init 0x0044D560-0x0044D576, registering fini 0x0044D580-0x0044D58A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0075AFC0; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_AA_ROVER_CAVIARDATA; no callback body is authored."}
// symbol    _$E326

// ORIGINAL: 0x0044D580 _$E139 0x0044D580-0x0044D58A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682158 selects init 0x0044D560-0x0044D576, registering fini 0x0044D580-0x0044D58A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0075AFC0; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_AA_ROVER_CAVIARDATA; no callback body is authored."}
// symbol    _$E324

// ORIGINAL: 0x0044D590 _$E146 0x0044D590-0x0044D5B4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068215C selects init 0x0044D590-0x0044D5B4, registering fini 0x0044D5C0-0x0044D5D4; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00779288; array count 2, stride 0xC, constructor/destructor 0x00616BC0/0x00456100, vector helpers 0x006457C2/0x006456E4.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_AA_WING_CAVIARDATA; no callback body is authored."}
// symbol    _$E331

// ORIGINAL: 0x0044D5C0 _$E144 0x0044D5C0-0x0044D5D4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068215C selects init 0x0044D590-0x0044D5B4, registering fini 0x0044D5C0-0x0044D5D4; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00779288; array count 2, stride 0xC, constructor/destructor 0x00616BC0/0x00456100, vector helpers 0x006457C2/0x006456E4.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_AA_WING_CAVIARDATA; no callback body is authored."}
// symbol    _$E329

// ORIGINAL: 0x0044D5E0 _$E151 0x0044D5E0-0x0044D604 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682160 selects init 0x0044D5E0-0x0044D604, registering fini 0x0044D610-0x0044D624; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078A610; array count 4, stride 0xC, constructor/destructor 0x00616BC0/0x00456100, vector helpers 0x006457C2/0x006456E4.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_ACP_CAVIARDATA; no callback body is authored."}
// symbol    _$E336

// ORIGINAL: 0x0044D610 _$E149 0x0044D610-0x0044D624 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682160 selects init 0x0044D5E0-0x0044D604, registering fini 0x0044D610-0x0044D624; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078A610; array count 4, stride 0xC, constructor/destructor 0x00616BC0/0x00456100, vector helpers 0x006457C2/0x006456E4.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_ACP_CAVIARDATA; no callback body is authored."}
// symbol    _$E334

// ORIGINAL: 0x0044D630 _$E156 0x0044D630-0x0044D646 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682164 selects init 0x0044D630-0x0044D646, registering fini 0x0044D650-0x0044D65A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0079A6F0; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_AX_CAVIARDATA; no callback body is authored."}
// symbol    _$E341

// ORIGINAL: 0x0044D650 _$E154 0x0044D650-0x0044D65A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682164 selects init 0x0044D630-0x0044D646, registering fini 0x0044D650-0x0044D65A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0079A6F0; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_AX_CAVIARDATA; no callback body is authored."}
// symbol    _$E339

// ORIGINAL: 0x0044D660 _$E161 0x0044D660-0x0044D676 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682168 selects init 0x0044D660-0x0044D676, registering fini 0x0044D680-0x0044D68A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00789A50; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_AA_CAVIARDATA; no callback body is authored."}
// symbol    _$E346

// ORIGINAL: 0x0044D680 _$E159 0x0044D680-0x0044D68A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682168 selects init 0x0044D660-0x0044D676, registering fini 0x0044D680-0x0044D68A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00789A50; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_AA_CAVIARDATA; no callback body is authored."}
// symbol    _$E344

// ORIGINAL: 0x0044D690 _$E166 0x0044D690-0x0044D6A6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068216C selects init 0x0044D690-0x0044D6A6, registering fini 0x0044D6B0-0x0044D6BA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078A600; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_ACOLPOD_CAVIARDATA; no callback body is authored."}
// symbol    _$E351

// ORIGINAL: 0x0044D6B0 _$E164 0x0044D6B0-0x0044D6BA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068216C selects init 0x0044D690-0x0044D6A6, registering fini 0x0044D6B0-0x0044D6BA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078A600; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_ACOLPOD_CAVIARDATA; no callback body is authored."}
// symbol    _$E349

// ORIGINAL: 0x0044D6C0 _$E171 0x0044D6C0-0x0044D6D6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682170 selects init 0x0044D6C0-0x0044D6D6, registering fini 0x0044D6E0-0x0044D6EA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00787E60; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_AT_CAVIARDATA; no callback body is authored."}
// symbol    _$E356

// ORIGINAL: 0x0044D6E0 _$E169 0x0044D6E0-0x0044D6EA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682170 selects init 0x0044D6C0-0x0044D6D6, registering fini 0x0044D6E0-0x0044D6EA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00787E60; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_AT_CAVIARDATA; no callback body is authored."}
// symbol    _$E354

// ORIGINAL: 0x0044D6F0 _$E176 0x0044D6F0-0x0044D706 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682174 selects init 0x0044D6F0-0x0044D706, registering fini 0x0044D710-0x0044D71A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007880C0; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_VTA_CAVIARDATA; no callback body is authored."}
// symbol    _$E361

// ORIGINAL: 0x0044D710 _$E174 0x0044D710-0x0044D71A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682174 selects init 0x0044D6F0-0x0044D706, registering fini 0x0044D710-0x0044D71A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007880C0; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_VTA_CAVIARDATA; no callback body is authored."}
// symbol    _$E359

// ORIGINAL: 0x0044D720 _$E181 0x0044D720-0x0044D736 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682178 selects init 0x0044D720-0x0044D736, registering fini 0x0044D740-0x0044D74A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007ABFC0; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_ATP_CAVIARDATA; no callback body is authored."}
// symbol    _$E366

// ORIGINAL: 0x0044D740 _$E179 0x0044D740-0x0044D74A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682178 selects init 0x0044D720-0x0044D736, registering fini 0x0044D740-0x0044D74A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007ABFC0; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_ATP_CAVIARDATA; no callback body is authored."}
// symbol    _$E364

// ORIGINAL: 0x0044D750 _$E186 0x0044D750-0x0044D766 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068217C selects init 0x0044D750-0x0044D766, registering fini 0x0044D770-0x0044D77A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078A510; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_SSFA_CAVIARDATA; no callback body is authored."}
// symbol    _$E371

// ORIGINAL: 0x0044D770 _$E184 0x0044D770-0x0044D77A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068217C selects init 0x0044D750-0x0044D766, registering fini 0x0044D770-0x0044D77A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078A510; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_SSFA_CAVIARDATA; no callback body is authored."}
// symbol    _$E369

// ORIGINAL: 0x0044D780 _$E191 0x0044D780-0x0044D796 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682180 selects init 0x0044D780-0x0044D796, registering fini 0x0044D7A0-0x0044D7AA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0079A640; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_SFTA_CAVIARDATA; no callback body is authored."}
// symbol    _$E376

// ORIGINAL: 0x0044D7A0 _$E189 0x0044D7A0-0x0044D7AA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682180 selects init 0x0044D780-0x0044D796, registering fini 0x0044D7A0-0x0044D7AA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0079A640; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_SFTA_CAVIARDATA; no callback body is authored."}
// symbol    _$E374

// ORIGINAL: 0x0044D7B0 _$E196 0x0044D7B0-0x0044D7C6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682184 selects init 0x0044D7B0-0x0044D7C6, registering fini 0x0044D7D0-0x0044D7DA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007871C0; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_VW00_CAVIARDATA; no callback body is authored."}
// symbol    _$E381

// ORIGINAL: 0x0044D7D0 _$E194 0x0044D7D0-0x0044D7DA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682184 selects init 0x0044D7B0-0x0044D7C6, registering fini 0x0044D7D0-0x0044D7DA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007871C0; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_VW00_CAVIARDATA; no callback body is authored."}
// symbol    _$E379

// ORIGINAL: 0x0044D7E0 _$E201 0x0044D7E0-0x0044D7F6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682188 selects init 0x0044D7E0-0x0044D7F6, registering fini 0x0044D800-0x0044D80A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0079A700; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_VIPTAWL_CAVIARDATA; no callback body is authored."}
// symbol    _$E386

// ORIGINAL: 0x0044D800 _$E199 0x0044D800-0x0044D80A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682188 selects init 0x0044D7E0-0x0044D7F6, registering fini 0x0044D800-0x0044D80A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0079A700; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_VIPTAWL_CAVIARDATA; no callback body is authored."}
// symbol    _$E384

// ORIGINAL: 0x0044D810 _$E206 0x0044D810-0x0044D826 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068218C selects init 0x0044D810-0x0044D826, registering fini 0x0044D830-0x0044D83A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007AB3F0; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_VIPTASGN_CAVIARDATA; no callback body is authored."}
// symbol    _$E391

// ORIGINAL: 0x0044D830 _$E204 0x0044D830-0x0044D83A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068218C selects init 0x0044D810-0x0044D826, registering fini 0x0044D830-0x0044D83A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007AB3F0; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_VIPTASGN_CAVIARDATA; no callback body is authored."}
// symbol    _$E389

// ORIGINAL: 0x0044D840 _$E211 0x0044D840-0x0044D856 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682190 selects init 0x0044D840-0x0044D856, registering fini 0x0044D860-0x0044D86A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007795A0; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_VIPTAPSI_CAVIARDATA; no callback body is authored."}
// symbol    _$E396

// ORIGINAL: 0x0044D860 _$E209 0x0044D860-0x0044D86A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682190 selects init 0x0044D840-0x0044D856, registering fini 0x0044D860-0x0044D86A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007795A0; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_VIPTAPSI_CAVIARDATA; no callback body is authored."}
// symbol    _$E394

// ORIGINAL: 0x0044D870 _$E216 0x0044D870-0x0044D894 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682194 selects init 0x0044D870-0x0044D894, registering fini 0x0044D8A0-0x0044D8B4; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00799628; array count 4, stride 0xC, constructor/destructor 0x00616BC0/0x00456100, vector helpers 0x006457C2/0x006456E4.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_VIPTR_CAVIARDATA; no callback body is authored."}
// symbol    _$E401

// ORIGINAL: 0x0044D8A0 _$E214 0x0044D8A0-0x0044D8B4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682194 selects init 0x0044D870-0x0044D894, registering fini 0x0044D8A0-0x0044D8B4; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00799628; array count 4, stride 0xC, constructor/destructor 0x00616BC0/0x00456100, vector helpers 0x006457C2/0x006456E4.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_VIPTR_CAVIARDATA; no callback body is authored."}
// symbol    _$E399

// ORIGINAL: 0x0044D8C0 _$E221 0x0044D8C0-0x0044D8E4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682198 selects init 0x0044D8C0-0x0044D8E4, registering fini 0x0044D8F0-0x0044D904; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007791D0; array count 2, stride 0xC, constructor/destructor 0x00616BC0/0x00456100, vector helpers 0x006457C2/0x006456E4.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_VIPTA_CAVIARDATA; no callback body is authored."}
// symbol    _$E406

// ORIGINAL: 0x0044D8F0 _$E219 0x0044D8F0-0x0044D904 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682198 selects init 0x0044D8C0-0x0044D8E4, registering fini 0x0044D8F0-0x0044D904; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007791D0; array count 2, stride 0xC, constructor/destructor 0x00616BC0/0x00456100, vector helpers 0x006457C2/0x006456E4.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_VIPTA_CAVIARDATA; no callback body is authored."}
// symbol    _$E404

// ORIGINAL: 0x0044D910 _$E226 0x0044D910-0x0044D926 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068219C selects init 0x0044D910-0x0044D926, registering fini 0x0044D930-0x0044D93A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078A500; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_PTMOD_CAVIARDATA; no callback body is authored."}
// symbol    _$E411

// ORIGINAL: 0x0044D930 _$E224 0x0044D930-0x0044D93A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068219C selects init 0x0044D910-0x0044D926, registering fini 0x0044D930-0x0044D93A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078A500; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_PTMOD_CAVIARDATA; no callback body is authored."}
// symbol    _$E409

// ORIGINAL: 0x0044D940 _$E231 0x0044D940-0x0044D956 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006821A0 selects init 0x0044D940-0x0044D956, registering fini 0x0044D960-0x0044D96A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00779230; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_VB_CAVIARDATA; no callback body is authored."}
// symbol    _$E416

// ORIGINAL: 0x0044D960 _$E229 0x0044D960-0x0044D96A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006821A0 selects init 0x0044D940-0x0044D956, registering fini 0x0044D960-0x0044D96A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00779230; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_VB_CAVIARDATA; no callback body is authored."}
// symbol    _$E414

// ORIGINAL: 0x0044D970 _$E236 0x0044D970-0x0044D986 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006821A4 selects init 0x0044D970-0x0044D986, registering fini 0x0044D990-0x0044D99A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078E968; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_VBP_CAVIARDATA; no callback body is authored."}
// symbol    _$E421

// ORIGINAL: 0x0044D990 _$E234 0x0044D990-0x0044D99A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006821A4 selects init 0x0044D970-0x0044D986, registering fini 0x0044D990-0x0044D99A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078E968; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_VBP_CAVIARDATA; no callback body is authored."}
// symbol    _$E419

// ORIGINAL: 0x0044D9A0 _$E241 0x0044D9A0-0x0044D9B6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006821A8 selects init 0x0044D9A0-0x0044D9B6, registering fini 0x0044D9C0-0x0044D9CA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0075AED0; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_VGMC_CAVIARDATA; no callback body is authored."}
// symbol    _$E426

// ORIGINAL: 0x0044D9C0 _$E239 0x0044D9C0-0x0044D9CA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006821A8 selects init 0x0044D9A0-0x0044D9B6, registering fini 0x0044D9C0-0x0044D9CA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0075AED0; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_VGMC_CAVIARDATA; no callback body is authored."}
// symbol    _$E424

// ORIGINAL: 0x0044D9D0 _$E246 0x0044D9D0-0x0044D9E6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006821AC selects init 0x0044D9D0-0x0044D9E6, registering fini 0x0044D9F0-0x0044D9FA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0076EBE0; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_VGMCP_CAVIARDATA; no callback body is authored."}
// symbol    _$E431

// ORIGINAL: 0x0044D9F0 _$E244 0x0044D9F0-0x0044D9FA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006821AC selects init 0x0044D9D0-0x0044D9E6, registering fini 0x0044D9F0-0x0044D9FA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0076EBE0; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_VGMCP_CAVIARDATA; no callback body is authored."}
// symbol    _$E429

// ORIGINAL: 0x0044DA00 _$E251 0x0044DA00-0x0044DA16 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006821B0 selects init 0x0044DA00-0x0044DA16, registering fini 0x0044DA20-0x0044DA2A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0075B848; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_VLIGHTS_CAVIARDATA; no callback body is authored."}
// symbol    _$E436

// ORIGINAL: 0x0044DA20 _$E249 0x0044DA20-0x0044DA2A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006821B0 selects init 0x0044DA00-0x0044DA16, registering fini 0x0044DA20-0x0044DA2A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0075B848; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_VLIGHTS_CAVIARDATA; no callback body is authored."}
// symbol    _$E434

// ORIGINAL: 0x0044DA30 _$E256 0x0044DA30-0x0044DA46 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006821B4 selects init 0x0044DA30-0x0044DA46, registering fini 0x0044DA50-0x0044DA5A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007592D0; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_VPT_CAVIARDATA; no callback body is authored."}
// symbol    _$E441

// ORIGINAL: 0x0044DA50 _$E254 0x0044DA50-0x0044DA5A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006821B4 selects init 0x0044DA30-0x0044DA46, registering fini 0x0044DA50-0x0044DA5A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007592D0; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_VPT_CAVIARDATA; no callback body is authored."}
// symbol    _$E439

// ORIGINAL: 0x0044DA60 _$E261 0x0044DA60-0x0044DA76 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006821B8 selects init 0x0044DA60-0x0044DA76, registering fini 0x0044DA80-0x0044DA8A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0075AF00; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_A_CAVIARDATA; no callback body is authored."}
// symbol    _$E446

// ORIGINAL: 0x0044DA80 _$E259 0x0044DA80-0x0044DA8A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006821B8 selects init 0x0044DA60-0x0044DA76, registering fini 0x0044DA80-0x0044DA8A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0075AF00; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_A_CAVIARDATA; no callback body is authored."}
// symbol    _$E444

// ORIGINAL: 0x0044DA90 _$E266 0x0044DA90-0x0044DAA6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006821BC selects init 0x0044DA90-0x0044DAA6, registering fini 0x0044DAB0-0x0044DABA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078A490; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_APWALL_CAVIARDATA; no callback body is authored."}
// symbol    _$E451

// ORIGINAL: 0x0044DAB0 _$E264 0x0044DAB0-0x0044DABA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006821BC selects init 0x0044DA90-0x0044DAA6, registering fini 0x0044DAB0-0x0044DABA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078A490; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_APWALL_CAVIARDATA; no callback body is authored."}
// symbol    _$E449

// ORIGINAL: 0x0044DAC0 _$E271 0x0044DAC0-0x0044DAD6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006821C0 selects init 0x0044DAC0-0x0044DAD6, registering fini 0x0044DAE0-0x0044DAEA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007AD120; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_ASGEN_CAVIARDATA; no callback body is authored."}
// symbol    _$E456

// ORIGINAL: 0x0044DAE0 _$E269 0x0044DAE0-0x0044DAEA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006821C0 selects init 0x0044DAC0-0x0044DAD6, registering fini 0x0044DAE0-0x0044DAEA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007AD120; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_ASGEN_CAVIARDATA; no callback body is authored."}
// symbol    _$E454

// ORIGINAL: 0x0044DAF0 _$E276 0x0044DAF0-0x0044DB06 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006821C4 selects init 0x0044DAF0-0x0044DB06, registering fini 0x0044DB10-0x0044DB1A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007ACCB0; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_APSID_CAVIARDATA; no callback body is authored."}
// symbol    _$E461

// ORIGINAL: 0x0044DB10 _$E274 0x0044DB10-0x0044DB1A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006821C4 selects init 0x0044DAF0-0x0044DB06, registering fini 0x0044DB10-0x0044DB1A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007ACCB0; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_APSID_CAVIARDATA; no callback body is authored."}
// symbol    _$E459

// ORIGINAL: 0x0044DB20 _$E281 0x0044DB20-0x0044DB36 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006821C8 selects init 0x0044DB20-0x0044DB36, registering fini 0x0044DB40-0x0044DB4A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007AD0E0; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_VA01_CAVIARDATA; no callback body is authored."}
// symbol    _$E466

// ORIGINAL: 0x0044DB40 _$E279 0x0044DB40-0x0044DB4A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006821C8 selects init 0x0044DB20-0x0044DB36, registering fini 0x0044DB40-0x0044DB4A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007AD0E0; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_VA01_CAVIARDATA; no callback body is authored."}
// symbol    _$E464

// ORIGINAL: 0x0044DB50 _$E286 0x0044DB50-0x0044DB74 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006821CC selects init 0x0044DB50-0x0044DB74, registering fini 0x0044DB80-0x0044DB94; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0076E560; array count 4, stride 0xC, constructor/destructor 0x00616BC0/0x00456100, vector helpers 0x006457C2/0x006456E4.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_VR_CAVIARDATA; no callback body is authored."}
// symbol    _$E471

// ORIGINAL: 0x0044DB80 _$E284 0x0044DB80-0x0044DB94 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006821CC selects init 0x0044DB50-0x0044DB74, registering fini 0x0044DB80-0x0044DB94; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0076E560; array count 4, stride 0xC, constructor/destructor 0x00616BC0/0x00456100, vector helpers 0x006457C2/0x006456E4.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_VR_CAVIARDATA; no callback body is authored."}
// symbol    _$E469

// ORIGINAL: 0x0044DBA0 _$E291 0x0044DBA0-0x0044DBB6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006821D0 selects init 0x0044DBA0-0x0044DBB6, registering fini 0x0044DBC0-0x0044DBCA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00779560; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_VHR_CAVIARDATA2; no callback body is authored."}
// symbol    _$E476

// ORIGINAL: 0x0044DBC0 _$E289 0x0044DBC0-0x0044DBCA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006821D0 selects init 0x0044DBA0-0x0044DBB6, registering fini 0x0044DBC0-0x0044DBCA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00779560; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_VHR_CAVIARDATA2; no callback body is authored."}
// symbol    _$E474

// ORIGINAL: 0x0044DBD0 _$E296 0x0044DBD0-0x0044DBF4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006821D4 selects init 0x0044DBD0-0x0044DBF4, registering fini 0x0044DC00-0x0044DC14; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0075ADB8; array count 4, stride 0xC, constructor/destructor 0x00616BC0/0x00456100, vector helpers 0x006457C2/0x006456E4.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_VRC_CAVIARDATA; no callback body is authored."}
// symbol    _$E481

// ORIGINAL: 0x0044DC00 _$E294 0x0044DC00-0x0044DC14 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006821D4 selects init 0x0044DBD0-0x0044DBF4, registering fini 0x0044DC00-0x0044DC14; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0075ADB8; array count 4, stride 0xC, constructor/destructor 0x00616BC0/0x00456100, vector helpers 0x006457C2/0x006456E4.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_VRC_CAVIARDATA; no callback body is authored."}
// symbol    _$E479

// ORIGINAL: 0x0044DC20 _$E301 0x0044DC20-0x0044DC36 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006821D8 selects init 0x0044DC20-0x0044DC36, registering fini 0x0044DC40-0x0044DC4A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078B740; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_VI_CAVIARDATA; no callback body is authored."}
// symbol    _$E486

// ORIGINAL: 0x0044DC40 _$E299 0x0044DC40-0x0044DC4A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006821D8 selects init 0x0044DC20-0x0044DC36, registering fini 0x0044DC40-0x0044DC4A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078B740; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_VI_CAVIARDATA; no callback body is authored."}
// symbol    _$E484

// ORIGINAL: 0x0044DC50 _$E306 0x0044DC50-0x0044DC66 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006821DC selects init 0x0044DC50-0x0044DC66, registering fini 0x0044DC70-0x0044DC7A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0077A5B8; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_VGMT_CAVIARDATA; no callback body is authored."}
// symbol    _$E491

// ORIGINAL: 0x0044DC70 _$E304 0x0044DC70-0x0044DC7A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006821DC selects init 0x0044DC50-0x0044DC66, registering fini 0x0044DC70-0x0044DC7A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0077A5B8; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_VGMT_CAVIARDATA; no callback body is authored."}
// symbol    _$E489

// ORIGINAL: 0x0044DC80 _$E311 0x0044DC80-0x0044DC96 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006821E0 selects init 0x0044DC80-0x0044DC96, registering fini 0x0044DCA0-0x0044DCAA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078B720; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_VGMTP_CAVIARDATA; no callback body is authored."}
// symbol    _$E496

// ORIGINAL: 0x0044DCA0 _$E309 0x0044DCA0-0x0044DCAA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006821E0 selects init 0x0044DC80-0x0044DC96, registering fini 0x0044DCA0-0x0044DCAA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078B720; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_VGMTP_CAVIARDATA; no callback body is authored."}
// symbol    _$E494

// ORIGINAL: 0x0044DCB0 _$E316 0x0044DCB0-0x0044DCC6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006821E4 selects init 0x0044DCB0-0x0044DCC6, registering fini 0x0044DCD0-0x0044DCDA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007ACF90; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_CAVIARDATA_VAR2; no callback body is authored."}
// symbol    _$E501

// ORIGINAL: 0x0044DCD0 _$E314 0x0044DCD0-0x0044DCDA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006821E4 selects init 0x0044DCB0-0x0044DCC6, registering fini 0x0044DCD0-0x0044DCDA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007ACF90; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_CAVIARDATA_VAR2; no callback body is authored."}
// symbol    _$E499

// ORIGINAL: 0x0044DCE0 _$E321 0x0044DCE0-0x0044DCF6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006821E8 selects init 0x0044DCE0-0x0044DCF6, registering fini 0x0044DD00-0x0044DD0A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007796A0; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_VWNTU_CAVIARDATA; no callback body is authored."}
// symbol    _$E506

// ORIGINAL: 0x0044DD00 _$E319 0x0044DD00-0x0044DD0A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006821E8 selects init 0x0044DCE0-0x0044DCF6, registering fini 0x0044DD00-0x0044DD0A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007796A0; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_VWNTU_CAVIARDATA; no callback body is authored."}
// symbol    _$E504

// ORIGINAL: 0x0044DD10 _$E326 0x0044DD10-0x0044DD26 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006821EC selects init 0x0044DD10-0x0044DD26, registering fini 0x0044DD30-0x0044DD3A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0075AD78; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_VT_CAVIARDATA; no callback body is authored."}
// symbol    _$E511

// ORIGINAL: 0x0044DD30 _$E324 0x0044DD30-0x0044DD3A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006821EC selects init 0x0044DD10-0x0044DD26, registering fini 0x0044DD30-0x0044DD3A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0075AD78; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_VT_CAVIARDATA; no callback body is authored."}
// symbol    _$E509

// ORIGINAL: 0x0044DD40 _$E331 0x0044DD40-0x0044DD56 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006821F0 selects init 0x0044DD40-0x0044DD56, registering fini 0x0044DD60-0x0044DD6A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007ACD60; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_DROP_CAVIARDATA; no callback body is authored."}
// symbol    _$E516

// ORIGINAL: 0x0044DD60 _$E329 0x0044DD60-0x0044DD6A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006821F0 selects init 0x0044DD40-0x0044DD56, registering fini 0x0044DD60-0x0044DD6A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007ACD60; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_DROP_CAVIARDATA; no callback body is authored."}
// symbol    _$E514

// ORIGINAL: 0x0044DD70 _$E336 0x0044DD70-0x0044DD86 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006821F4 selects init 0x0044DD70-0x0044DD86, registering fini 0x0044DD90-0x0044DD9A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0076EBD0; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_DROPLET_CAVIARDATA; no callback body is authored."}
// symbol    _$E521

// ORIGINAL: 0x0044DD90 _$E334 0x0044DD90-0x0044DD9A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006821F4 selects init 0x0044DD70-0x0044DD86, registering fini 0x0044DD90-0x0044DD9A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0076EBD0; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_DROPLET_CAVIARDATA; no callback body is authored."}
// symbol    _$E519

// ORIGINAL: 0x0044DDA0 _$E341 0x0044DDA0-0x0044DDB6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006821F8 selects init 0x0044DDA0-0x0044DDB6, registering fini 0x0044DDC0-0x0044DDCA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007AD170; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_VCL_CAVIARDATA; no callback body is authored."}
// symbol    _$E526

// ORIGINAL: 0x0044DDC0 _$E339 0x0044DDC0-0x0044DDCA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006821F8 selects init 0x0044DDA0-0x0044DDB6, registering fini 0x0044DDC0-0x0044DDCA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007AD170; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_VCL_CAVIARDATA; no callback body is authored."}
// symbol    _$E524

// ORIGINAL: 0x0044DDD0 _$E346 0x0044DDD0-0x0044DDF4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006821FC selects init 0x0044DDD0-0x0044DDF4, registering fini 0x0044DE00-0x0044DE14; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007795F0; array count 2, stride 0xC, constructor/destructor 0x00616BC0/0x00456100, vector helpers 0x006457C2/0x006456E4.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_CAVIARDATA_VAR3; no callback body is authored."}
// symbol    _$E531

// ORIGINAL: 0x0044DE00 _$E344 0x0044DE00-0x0044DE14 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006821FC selects init 0x0044DDD0-0x0044DDF4, registering fini 0x0044DE00-0x0044DE14; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007795F0; array count 2, stride 0xC, constructor/destructor 0x00616BC0/0x00456100, vector helpers 0x006457C2/0x006456E4.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_CAVIARDATA_VAR3; no callback body is authored."}
// symbol    _$E529

// ORIGINAL: 0x0044DE20 _$E351 0x0044DE20-0x0044DE36 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682200 selects init 0x0044DE20-0x0044DE36, registering fini 0x0044DE40-0x0044DE4A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00789B58; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_VCLT00_CAVIARDATA; no callback body is authored."}
// symbol    _$E536

// ORIGINAL: 0x0044DE40 _$E349 0x0044DE40-0x0044DE4A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682200 selects init 0x0044DE20-0x0044DE36, registering fini 0x0044DE40-0x0044DE4A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00789B58; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_VCLT00_CAVIARDATA; no callback body is authored."}
// symbol    _$E534

// ORIGINAL: 0x0044DE50 _$E356 0x0044DE50-0x0044DE66 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682204 selects init 0x0044DE50-0x0044DE66, registering fini 0x0044DE70-0x0044DE7A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00779608; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_VHT_VBP_CAVIARDATA; no callback body is authored."}
// symbol    _$E541

// ORIGINAL: 0x0044DE70 _$E354 0x0044DE70-0x0044DE7A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682204 selects init 0x0044DE50-0x0044DE66, registering fini 0x0044DE70-0x0044DE7A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00779608; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_VHT_VBP_CAVIARDATA; no callback body is authored."}
// symbol    _$E539

// ORIGINAL: 0x0044DE80 _$E361 0x0044DE80-0x0044DE96 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682208 selects init 0x0044DE80-0x0044DE96, registering fini 0x0044DEA0-0x0044DEAA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078A640; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_VHTP_CAVIARDATA; no callback body is authored."}
// symbol    _$E546

// ORIGINAL: 0x0044DEA0 _$E359 0x0044DEA0-0x0044DEAA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682208 selects init 0x0044DE80-0x0044DE96, registering fini 0x0044DEA0-0x0044DEAA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078A640; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_VHTP_CAVIARDATA; no callback body is authored."}
// symbol    _$E544

// ORIGINAL: 0x0044DEB0 _$E366 0x0044DEB0-0x0044DED4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068220C selects init 0x0044DEB0-0x0044DED4, registering fini 0x0044DEE0-0x0044DEF4; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00779648; array count 2, stride 0xC, constructor/destructor 0x00616BC0/0x00456100, vector helpers 0x006457C2/0x006456E4.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_VHTA0_CAVIARDATA; no callback body is authored."}
// symbol    _$E551

// ORIGINAL: 0x0044DEE0 _$E364 0x0044DEE0-0x0044DEF4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068220C selects init 0x0044DEB0-0x0044DED4, registering fini 0x0044DEE0-0x0044DEF4; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00779648; array count 2, stride 0xC, constructor/destructor 0x00616BC0/0x00456100, vector helpers 0x006457C2/0x006456E4.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_VHTA0_CAVIARDATA; no callback body is authored."}
// symbol    _$E549

// ORIGINAL: 0x0044DF00 _$E371 0x0044DF00-0x0044DF16 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682210 selects init 0x0044DF00-0x0044DF16, registering fini 0x0044DF20-0x0044DF2A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00759310; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_VHTTP_CAVIARDATA; no callback body is authored."}
// symbol    _$E556

// ORIGINAL: 0x0044DF20 _$E369 0x0044DF20-0x0044DF2A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682210 selects init 0x0044DF00-0x0044DF16, registering fini 0x0044DF20-0x0044DF2A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00759310; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_VHTTP_CAVIARDATA; no callback body is authored."}
// symbol    _$E554

// ORIGINAL: 0x0044DF30 _$E376 0x0044DF30-0x0044DF54 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682214 selects init 0x0044DF30-0x0044DF54, registering fini 0x0044DF60-0x0044DF74; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078B750; array count 3, stride 0xC, constructor/destructor 0x00616BC0/0x00456100, vector helpers 0x006457C2/0x006456E4.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_VHTTPA0_CAVIARDATA; no callback body is authored."}
// symbol    _$E561

// ORIGINAL: 0x0044DF60 _$E374 0x0044DF60-0x0044DF74 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682214 selects init 0x0044DF30-0x0044DF54, registering fini 0x0044DF60-0x0044DF74; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078B750; array count 3, stride 0xC, constructor/destructor 0x00616BC0/0x00456100, vector helpers 0x006457C2/0x006456E4.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_VHTTPA0_CAVIARDATA; no callback body is authored."}
// symbol    _$E559

// ORIGINAL: 0x0044DF80 _$E381 0x0044DF80-0x0044DF96 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682218 selects init 0x0044DF80-0x0044DF96, registering fini 0x0044DFA0-0x0044DFAA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007A6820; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_VSP_CAVIARDATA; no callback body is authored."}
// symbol    _$E566

// ORIGINAL: 0x0044DFA0 _$E379 0x0044DFA0-0x0044DFAA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682218 selects init 0x0044DF80-0x0044DF96, registering fini 0x0044DFA0-0x0044DFAA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007A6820; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_VSP_CAVIARDATA; no callback body is authored."}
// symbol    _$E564

// ORIGINAL: 0x0044DFB0 _$E386 0x0044DFB0-0x0044DFD4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068221C selects init 0x0044DFB0-0x0044DFD4, registering fini 0x0044DFE0-0x0044DFF4; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00779270; array count 2, stride 0xC, constructor/destructor 0x00616BC0/0x00456100, vector helpers 0x006457C2/0x006456E4.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_VSPA0_CAVIARDATA; no callback body is authored."}
// symbol    _$E571

// ORIGINAL: 0x0044DFE0 _$E384 0x0044DFE0-0x0044DFF4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068221C selects init 0x0044DFB0-0x0044DFD4, registering fini 0x0044DFE0-0x0044DFF4; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00779270; array count 2, stride 0xC, constructor/destructor 0x00616BC0/0x00456100, vector helpers 0x006457C2/0x006456E4.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_VSPA0_CAVIARDATA; no callback body is authored."}
// symbol    _$E569

// ORIGINAL: 0x0044E000 _$E391 0x0044E000-0x0044E016 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682220 selects init 0x0044E000-0x0044E016, registering fini 0x0044E020-0x0044E02A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007A7290; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_VSPTF_CAVIARDATA; no callback body is authored."}
// symbol    _$E576

// ORIGINAL: 0x0044E020 _$E389 0x0044E020-0x0044E02A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682220 selects init 0x0044E000-0x0044E016, registering fini 0x0044E020-0x0044E02A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007A7290; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_VSPTF_CAVIARDATA; no callback body is authored."}
// symbol    _$E574

// ORIGINAL: 0x0044E030 _$E396 0x0044E030-0x0044E046 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682224 selects init 0x0044E030-0x0044E046, registering fini 0x0044E050-0x0044E05A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007A7280; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_VSPTB_CAVIARDATA; no callback body is authored."}
// symbol    _$E581

// ORIGINAL: 0x0044E050 _$E394 0x0044E050-0x0044E05A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682224 selects init 0x0044E030-0x0044E046, registering fini 0x0044E050-0x0044E05A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007A7280; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_VSPTB_CAVIARDATA; no callback body is authored."}
// symbol    _$E579

// ORIGINAL: 0x0044E060 _$E401 0x0044E060-0x0044E076 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682228 selects init 0x0044E060-0x0044E076, registering fini 0x0044E080-0x0044E08A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007ACC50; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_VFL_CAVIARDATA; no callback body is authored."}
// symbol    _$E586

// ORIGINAL: 0x0044E080 _$E399 0x0044E080-0x0044E08A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682228 selects init 0x0044E060-0x0044E076, registering fini 0x0044E080-0x0044E08A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007ACC50; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_VFL_CAVIARDATA; no callback body is authored."}
// symbol    _$E584

// ORIGINAL: 0x0044E090 _$E406 0x0044E090-0x0044E0A6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068222C selects init 0x0044E090-0x0044E0A6, registering fini 0x0044E0B0-0x0044E0BA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007A7240; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_VGS_CAVIARDATA; no callback body is authored."}
// symbol    _$E591

// ORIGINAL: 0x0044E0B0 _$E404 0x0044E0B0-0x0044E0BA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068222C selects init 0x0044E090-0x0044E0A6, registering fini 0x0044E0B0-0x0044E0BA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007A7240; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_VGS_CAVIARDATA; no callback body is authored."}
// symbol    _$E589

// ORIGINAL: 0x0044E0C0 _$E411 0x0044E0C0-0x0044E0D6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682230 selects init 0x0044E0C0-0x0044E0D6, registering fini 0x0044E0E0-0x0044E0EA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00798BF0; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_VGSP_CAVIARDATA; no callback body is authored."}
// symbol    _$E596

// ORIGINAL: 0x0044E0E0 _$E409 0x0044E0E0-0x0044E0EA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682230 selects init 0x0044E0C0-0x0044E0D6, registering fini 0x0044E0E0-0x0044E0EA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00798BF0; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_VGSP_CAVIARDATA; no callback body is authored."}
// symbol    _$E594

// ORIGINAL: 0x0044E0F0 _$E416 0x0044E0F0-0x0044E106 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682234 selects init 0x0044E0F0-0x0044E106, registering fini 0x0044E110-0x0044E11A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007795B0; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_VJTP_CAVIARDATA; no callback body is authored."}
// symbol    _$E601

// ORIGINAL: 0x0044E110 _$E414 0x0044E110-0x0044E11A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682234 selects init 0x0044E0F0-0x0044E106, registering fini 0x0044E110-0x0044E11A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007795B0; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_VJTP_CAVIARDATA; no callback body is authored."}
// symbol    _$E599

// ORIGINAL: 0x0044E120 _$E421 0x0044E120-0x0044E144 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682238 selects init 0x0044E120-0x0044E144, registering fini 0x0044E150-0x0044E164; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078A2B8; array count 2, stride 0xC, constructor/destructor 0x00616BC0/0x00456100, vector helpers 0x006457C2/0x006456E4.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_VJT0_CAVIARDATA; no callback body is authored."}
// symbol    _$E606

// ORIGINAL: 0x0044E150 _$E419 0x0044E150-0x0044E164 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682238 selects init 0x0044E120-0x0044E144, registering fini 0x0044E150-0x0044E164; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078A2B8; array count 2, stride 0xC, constructor/destructor 0x00616BC0/0x00456100, vector helpers 0x006457C2/0x006456E4.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_VJT0_CAVIARDATA; no callback body is authored."}
// symbol    _$E604

// ORIGINAL: 0x0044E170 _$E426 0x0044E170-0x0044E186 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068223C selects init 0x0044E170-0x0044E186, registering fini 0x0044E190-0x0044E19A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0075AEE0; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_VCU_CAVIARDATA; no callback body is authored."}
// symbol    _$E611

// ORIGINAL: 0x0044E190 _$E424 0x0044E190-0x0044E19A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068223C selects init 0x0044E170-0x0044E186, registering fini 0x0044E190-0x0044E19A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0075AEE0; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_VCU_CAVIARDATA; no callback body is authored."}
// symbol    _$E609

// ORIGINAL: 0x0044E1A0 _$E431 0x0044E1A0-0x0044E1B6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682240 selects init 0x0044E1A0-0x0044E1B6, registering fini 0x0044E1C0-0x0044E1CA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0075B440; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_VCUP_CAVIARDATA; no callback body is authored."}
// symbol    _$E616

// ORIGINAL: 0x0044E1C0 _$E429 0x0044E1C0-0x0044E1CA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682240 selects init 0x0044E1A0-0x0044E1B6, registering fini 0x0044E1C0-0x0044E1CA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0075B440; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_VCUP_CAVIARDATA; no callback body is authored."}
// symbol    _$E614

// ORIGINAL: 0x0044E1D0 _$E436 0x0044E1D0-0x0044E1F4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682244 selects init 0x0044E1D0-0x0044E1F4, registering fini 0x0044E200-0x0044E214; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078CAB8; array count 2, stride 0xC, constructor/destructor 0x00616BC0/0x00456100, vector helpers 0x006457C2/0x006456E4.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_VCUA0_CAVIARDATA; no callback body is authored."}
// symbol    _$E621

// ORIGINAL: 0x0044E200 _$E434 0x0044E200-0x0044E214 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682244 selects init 0x0044E1D0-0x0044E1F4, registering fini 0x0044E200-0x0044E214; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078CAB8; array count 2, stride 0xC, constructor/destructor 0x00616BC0/0x00456100, vector helpers 0x006457C2/0x006456E4.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_VCUA0_CAVIARDATA; no callback body is authored."}
// symbol    _$E619

// ORIGINAL: 0x0044E220 _$E441 0x0044E220-0x0044E236 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682248 selects init 0x0044E220-0x0044E236, registering fini 0x0044E240-0x0044E24A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0075B088; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_VCUW_CAVIARDATA; no callback body is authored."}
// symbol    _$E626

// ORIGINAL: 0x0044E240 _$E439 0x0044E240-0x0044E24A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682248 selects init 0x0044E220-0x0044E236, registering fini 0x0044E240-0x0044E24A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0075B088; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_VCUW_CAVIARDATA; no callback body is authored."}
// symbol    _$E624

// ORIGINAL: 0x0044E250 _$E446 0x0044E250-0x0044E266 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068224C selects init 0x0044E250-0x0044E266, registering fini 0x0044E270-0x0044E27A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0079A680; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_VCT_CAVIARDATA; no callback body is authored."}
// symbol    _$E631

// ORIGINAL: 0x0044E270 _$E444 0x0044E270-0x0044E27A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068224C selects init 0x0044E250-0x0044E266, registering fini 0x0044E270-0x0044E27A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0079A680; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_VCT_CAVIARDATA; no callback body is authored."}
// symbol    _$E629

// ORIGINAL: 0x0044E280 _$E451 0x0044E280-0x0044E296 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682250 selects init 0x0044E280-0x0044E296, registering fini 0x0044E2A0-0x0044E2AA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007ACFA0; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_VCTP_CAVIARDATA; no callback body is authored."}
// symbol    _$E636

// ORIGINAL: 0x0044E2A0 _$E449 0x0044E2A0-0x0044E2AA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682250 selects init 0x0044E280-0x0044E296, registering fini 0x0044E2A0-0x0044E2AA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007ACFA0; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_VCTP_CAVIARDATA; no callback body is authored."}
// symbol    _$E634

// ORIGINAL: 0x0044E2B0 _$E456 0x0044E2B0-0x0044E2C6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682254 selects init 0x0044E2B0-0x0044E2C6, registering fini 0x0044E2D0-0x0044E2DA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0076E890; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_VCTB_CAVIARDATA; no callback body is authored."}
// symbol    _$E641

// ORIGINAL: 0x0044E2D0 _$E454 0x0044E2D0-0x0044E2DA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682254 selects init 0x0044E2B0-0x0044E2C6, registering fini 0x0044E2D0-0x0044E2DA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0076E890; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_VCTB_CAVIARDATA; no callback body is authored."}
// symbol    _$E639

// ORIGINAL: 0x0044E2E0 _$E461 0x0044E2E0-0x0044E304 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682258 selects init 0x0044E2E0-0x0044E304, registering fini 0x0044E310-0x0044E324; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0079A628; array count 2, stride 0xC, constructor/destructor 0x00616BC0/0x00456100, vector helpers 0x006457C2/0x006456E4.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_VCT0_CAVIARDATA; no callback body is authored."}
// symbol    _$E646

// ORIGINAL: 0x0044E310 _$E459 0x0044E310-0x0044E324 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682258 selects init 0x0044E2E0-0x0044E304, registering fini 0x0044E310-0x0044E324; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0079A628; array count 2, stride 0xC, constructor/destructor 0x00616BC0/0x00456100, vector helpers 0x006457C2/0x006456E4.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_VCT0_CAVIARDATA; no callback body is authored."}
// symbol    _$E644

// ORIGINAL: 0x0044E330 _$E466 0x0044E330-0x0044E346 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068225C selects init 0x0044E330-0x0044E346, registering fini 0x0044E350-0x0044E35A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078B730; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_VWNTT_CAVIARDATA; no callback body is authored."}
// symbol    _$E651

// ORIGINAL: 0x0044E350 _$E464 0x0044E350-0x0044E35A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068225C selects init 0x0044E330-0x0044E346, registering fini 0x0044E350-0x0044E35A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078B730; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_VWNTT_CAVIARDATA; no callback body is authored."}
// symbol    _$E649

// ORIGINAL: 0x0044E360 _$E471 0x0044E360-0x0044E376 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682260 selects init 0x0044E360-0x0044E376, registering fini 0x0044E380-0x0044E38A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078DE20; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_VWNST_CAVIARDATA; no callback body is authored."}
// symbol    _$E656

// ORIGINAL: 0x0044E380 _$E469 0x0044E380-0x0044E38A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682260 selects init 0x0044E360-0x0044E376, registering fini 0x0044E380-0x0044E38A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078DE20; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_VWNST_CAVIARDATA; no callback body is authored."}
// symbol    _$E654

// ORIGINAL: 0x0044E390 _$E476 0x0044E390-0x0044E3A6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682264 selects init 0x0044E390-0x0044E3A6, registering fini 0x0044E3B0-0x0044E3BA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007AC1A0; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_VWNAA_CAVIARDATA; no callback body is authored."}
// symbol    _$E661

// ORIGINAL: 0x0044E3B0 _$E474 0x0044E3B0-0x0044E3BA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682264 selects init 0x0044E390-0x0044E3A6, registering fini 0x0044E3B0-0x0044E3BA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007AC1A0; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_VWNAA_CAVIARDATA; no callback body is authored."}
// symbol    _$E659

// ORIGINAL: 0x0044E3C0 _$E481 0x0044E3C0-0x0044E3E4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682268 selects init 0x0044E3C0-0x0044E3E4, registering fini 0x0044E3F0-0x0044E404; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00787100; array count 16, stride 0xC, constructor/destructor 0x00616BC0/0x00456100, vector helpers 0x006457C2/0x006456E4.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_VW_CAVIARDATA; no callback body is authored."}
// symbol    _$E666

// ORIGINAL: 0x0044E3F0 _$E479 0x0044E3F0-0x0044E404 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682268 selects init 0x0044E3C0-0x0044E3E4, registering fini 0x0044E3F0-0x0044E404; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00787100; array count 16, stride 0xC, constructor/destructor 0x00616BC0/0x00456100, vector helpers 0x006457C2/0x006456E4.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_VW_CAVIARDATA; no callback body is authored."}
// symbol    _$E664

// ORIGINAL: 0x0044E410 _$E486 0x0044E410-0x0044E426 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068226C selects init 0x0044E410-0x0044E426, registering fini 0x0044E430-0x0044E43A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00791D78; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_VM_CAVIARDATA; no callback body is authored."}
// symbol    _$E671

// ORIGINAL: 0x0044E430 _$E484 0x0044E430-0x0044E43A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068226C selects init 0x0044E410-0x0044E426, registering fini 0x0044E430-0x0044E43A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00791D78; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_VM_CAVIARDATA; no callback body is authored."}
// symbol    _$E669

// ORIGINAL: 0x0044E440 _$E491 0x0044E440-0x0044E456 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682270 selects init 0x0044E440-0x0044E456, registering fini 0x0044E460-0x0044E46A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078A5F0; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_VM13_CAVIARDATA; no callback body is authored."}
// symbol    _$E676

// ORIGINAL: 0x0044E460 _$E489 0x0044E460-0x0044E46A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682270 selects init 0x0044E440-0x0044E456, registering fini 0x0044E460-0x0044E46A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078A5F0; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_VM13_CAVIARDATA; no callback body is authored."}
// symbol    _$E674

// ORIGINAL: 0x0044E470 _$E496 0x0044E470-0x0044E494 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682274 selects init 0x0044E470-0x0044E494, registering fini 0x0044E4A0-0x0044E4B4; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0076E9B0; array count 4, stride 0xC, constructor/destructor 0x00616BC0/0x00456100, vector helpers 0x006457C2/0x006456E4.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_VPBR0_CAVIARDATA; no callback body is authored."}
// symbol    _$E681

// ORIGINAL: 0x0044E4A0 _$E494 0x0044E4A0-0x0044E4B4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682274 selects init 0x0044E470-0x0044E494, registering fini 0x0044E4A0-0x0044E4B4; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0076E9B0; array count 4, stride 0xC, constructor/destructor 0x00616BC0/0x00456100, vector helpers 0x006457C2/0x006456E4.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_VPBR0_CAVIARDATA; no callback body is authored."}
// symbol    _$E679

// ORIGINAL: 0x0044E4C0 _$E501 0x0044E4C0-0x0044E4E4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682278 selects init 0x0044E4C0-0x0044E4E4, registering fini 0x0044E4F0-0x0044E504; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007791E8; array count 2, stride 0xC, constructor/destructor 0x00616BC0/0x00456100, vector helpers 0x006457C2/0x006456E4.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_CAVIARDATA_VAR4; no callback body is authored."}
// symbol    _$E686

// ORIGINAL: 0x0044E4F0 _$E499 0x0044E4F0-0x0044E504 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682278 selects init 0x0044E4C0-0x0044E4E4, registering fini 0x0044E4F0-0x0044E504; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007791E8; array count 2, stride 0xC, constructor/destructor 0x00616BC0/0x00456100, vector helpers 0x006457C2/0x006456E4.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_CAVIARDATA_VAR4; no callback body is authored."}
// symbol    _$E684

// ORIGINAL: 0x0044E510 _$E506 0x0044E510-0x0044E526 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068227C selects init 0x0044E510-0x0044E526, registering fini 0x0044E530-0x0044E53A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0079A690; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_NW_CAVIARDATA; no callback body is authored."}
// symbol    _$E691

// ORIGINAL: 0x0044E530 _$E504 0x0044E530-0x0044E53A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068227C selects init 0x0044E510-0x0044E526, registering fini 0x0044E530-0x0044E53A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0079A690; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_NW_CAVIARDATA; no callback body is authored."}
// symbol    _$E689

// ORIGINAL: 0x0044E540 _$E511 0x0044E540-0x0044E556 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682280 selects init 0x0044E540-0x0044E556, registering fini 0x0044E560-0x0044E56A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007791C0; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_NI_CAVIARDATA; no callback body is authored."}
// symbol    _$E696

// ORIGINAL: 0x0044E560 _$E509 0x0044E560-0x0044E56A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682280 selects init 0x0044E540-0x0044E556, registering fini 0x0044E560-0x0044E56A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007791C0; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_NI_CAVIARDATA; no callback body is authored."}
// symbol    _$E694

// ORIGINAL: 0x0044E570 _$E516 0x0044E570-0x0044E586 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682284 selects init 0x0044E570-0x0044E586, registering fini 0x0044E590-0x0044E59A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00779660; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_NLC_CAVIARDATA; no callback body is authored."}
// symbol    _$E701

// ORIGINAL: 0x0044E590 _$E514 0x0044E590-0x0044E59A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682284 selects init 0x0044E570-0x0044E586, registering fini 0x0044E590-0x0044E59A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00779660; scalar CaviarData constructor/close 0x00616BC0/0x00616C60.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_NLC_CAVIARDATA; no callback body is authored."}
// symbol    _$E699

// ORIGINAL: 0x0044E5A0 _$E521 0x0044E5A0-0x0044E5C4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682288 selects init 0x0044E5A0-0x0044E5C4, registering fini 0x0044E5D0-0x0044E5E4; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00787E08; array count 5, stride 0xC, constructor/destructor 0x00616BC0/0x00456100, vector helpers 0x006457C2/0x006456E4.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_CAVIARDATA_VAR5; no callback body is authored."}
// symbol    _$E706

// ORIGINAL: 0x0044E5D0 _$E519 0x0044E5D0-0x0044E5E4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682288 selects init 0x0044E5A0-0x0044E5C4, registering fini 0x0044E5D0-0x0044E5E4; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00787E08; array count 5, stride 0xC, constructor/destructor 0x00616BC0/0x00456100, vector helpers 0x006457C2/0x006456E4.", "Earlier observation in the retired donor/seed: Physical COFF startup and registered-cleanup relocations identify this source-owned object. The adjacent symbol fact identifies this operation in src/caviar_objects.cpp; the genuine global definition and its declared class lifetime generate the code, not an authored callback.", "Current helper names are compiler-output interpretations, not original debug symbols. These individual bindings do not establish full initialization order, allocation extents, linked retained selection or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_CAVIARDATA_VAR5; no callback body is authored."}
// symbol    _$E704

// ===== MANAGED GLOBALS - real objects, homed to their domain =====
// In the shipped image these live at fixed data addresses and are
// constructed before WinMain by the CRT's dynamic-initializer walk
// (dispatcher 0x00644DEC..0x00644DFB: table 0x00682000..0x006826CC).
// Here the same recovered constructors run through this build's own
// startup, and the matching destructors close them at exit.

// ORIGINAL: 0x0044E5F0 _$E19 0x0044E5F0-0x0044E606 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x68228c selects initializer 0x44e5f0-0x44e606, which registers exit 0x44e610-0x44e61a; full independent instruction decode establishes both exclusive ends.", "Both original operations use the source-bound global storage 0x787fb8; scalar Texture constructor/destructor at 0x00619650/0x00619660.", "Earlier observation in the retired donor/seed: Physical startup-root, registered-cleanup and global relocations identify this source-owned object in src/texture_objects.cpp. The adjacent symbol fact names the compiler-emitted operation. Out-of-line class methods supply construction and teardown; no handwritten lifecycle callback or fixed-address object is substituted.", "These compiler-local names interpret current emission, not original debug names. This mapping does not establish full global order, linked retained selection, strict reference agreement or runtime acceptance."], "reason": "Bind the original startup operation to the compiler-generated lifetime of genuine source-owned g_RADIUS1_TEXTURE; no synthetic body is authored."}
// symbol    _$E711

// ORIGINAL: 0x0044E610 _$E17 0x0044E610-0x0044E61A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x68228c selects initializer 0x44e5f0-0x44e606, which registers exit 0x44e610-0x44e61a; full independent instruction decode establishes both exclusive ends.", "Both original operations use the source-bound global storage 0x787fb8; scalar Texture constructor/destructor at 0x00619650/0x00619660.", "Earlier observation in the retired donor/seed: Physical startup-root, registered-cleanup and global relocations identify this source-owned object in src/texture_objects.cpp. The adjacent symbol fact names the compiler-emitted operation. Out-of-line class methods supply construction and teardown; no handwritten lifecycle callback or fixed-address object is substituted.", "These compiler-local names interpret current emission, not original debug names. This mapping does not establish full global order, linked retained selection, strict reference agreement or runtime acceptance."], "reason": "Bind the original teardown operation to the compiler-generated lifetime of genuine source-owned g_RADIUS1_TEXTURE; no synthetic body is authored."}
// symbol    _$E709

// ORIGINAL: 0x0044E620 _$E24 0x0044E620-0x0044E636 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x682290 selects initializer 0x44e620-0x44e636, which registers exit 0x44e640-0x44e64a; full independent instruction decode establishes both exclusive ends.", "Both original operations use the source-bound global storage 0x75b858; scalar Texture constructor/destructor at 0x00619650/0x00619660.", "Earlier observation in the retired donor/seed: Physical startup-root, registered-cleanup and global relocations identify this source-owned object in src/texture_objects.cpp. The adjacent symbol fact names the compiler-emitted operation. Out-of-line class methods supply construction and teardown; no handwritten lifecycle callback or fixed-address object is substituted.", "These compiler-local names interpret current emission, not original debug names. This mapping does not establish full global order, linked retained selection, strict reference agreement or runtime acceptance."], "reason": "Bind the original startup operation to the compiler-generated lifetime of genuine source-owned g_RADIUS2_TEXTURE; no synthetic body is authored."}
// symbol    _$E716

// ORIGINAL: 0x0044E640 _$E22 0x0044E640-0x0044E64A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x682290 selects initializer 0x44e620-0x44e636, which registers exit 0x44e640-0x44e64a; full independent instruction decode establishes both exclusive ends.", "Both original operations use the source-bound global storage 0x75b858; scalar Texture constructor/destructor at 0x00619650/0x00619660.", "Earlier observation in the retired donor/seed: Physical startup-root, registered-cleanup and global relocations identify this source-owned object in src/texture_objects.cpp. The adjacent symbol fact names the compiler-emitted operation. Out-of-line class methods supply construction and teardown; no handwritten lifecycle callback or fixed-address object is substituted.", "These compiler-local names interpret current emission, not original debug names. This mapping does not establish full global order, linked retained selection, strict reference agreement or runtime acceptance."], "reason": "Bind the original teardown operation to the compiler-generated lifetime of genuine source-owned g_RADIUS2_TEXTURE; no synthetic body is authored."}
// symbol    _$E714

// ORIGINAL: 0x0044E650 _$E29 0x0044E650-0x0044E674 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x682294 selects initializer 0x44e650-0x44e674, which registers exit 0x44e680-0x44e694; full independent instruction decode establishes both exclusive ends.", "Both original operations use the source-bound global storage 0x76e9e0; Texture array count 4, stride 0x70, constructor/destructor 0x00619650/0x00619660 through vector helpers 0x006457C2/0x006456E4.", "Earlier observation in the retired donor/seed: Physical startup-root, registered-cleanup and global relocations identify this source-owned object in src/texture_objects.cpp. The adjacent symbol fact names the compiler-emitted operation. Out-of-line class methods supply construction and teardown; no handwritten lifecycle callback or fixed-address object is substituted.", "These compiler-local names interpret current emission, not original debug names. This mapping does not establish full global order, linked retained selection, strict reference agreement or runtime acceptance."], "reason": "Bind the original startup operation to the compiler-generated lifetime of genuine source-owned g_ROCKY_TEXTURES; no synthetic body is authored."}
// symbol    _$E721

// ORIGINAL: 0x0044E680 _$E27 0x0044E680-0x0044E694 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x682294 selects initializer 0x44e650-0x44e674, which registers exit 0x44e680-0x44e694; full independent instruction decode establishes both exclusive ends.", "Both original operations use the source-bound global storage 0x76e9e0; Texture array count 4, stride 0x70, constructor/destructor 0x00619650/0x00619660 through vector helpers 0x006457C2/0x006456E4.", "Earlier observation in the retired donor/seed: Physical startup-root, registered-cleanup and global relocations identify this source-owned object in src/texture_objects.cpp. The adjacent symbol fact names the compiler-emitted operation. Out-of-line class methods supply construction and teardown; no handwritten lifecycle callback or fixed-address object is substituted.", "These compiler-local names interpret current emission, not original debug names. This mapping does not establish full global order, linked retained selection, strict reference agreement or runtime acceptance."], "reason": "Bind the original teardown operation to the compiler-generated lifetime of genuine source-owned g_ROCKY_TEXTURES; no synthetic body is authored."}
// symbol    _$E719

// ORIGINAL: 0x0044E6A0 _$E34 0x0044E6A0-0x0044E6C4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x682298 selects initializer 0x44e6a0-0x44e6c4, which registers exit 0x44e6d0-0x44e6e4; full independent instruction decode establishes both exclusive ends.", "Both original operations use the source-bound global storage 0x7a7820; Texture array count 2, stride 0x70, constructor/destructor 0x00619650/0x00619660 through vector helpers 0x006457C2/0x006456E4.", "Earlier observation in the retired donor/seed: Physical startup-root, registered-cleanup and global relocations identify this source-owned object in src/texture_objects.cpp. The adjacent symbol fact names the compiler-emitted operation. Out-of-line class methods supply construction and teardown; no handwritten lifecycle callback or fixed-address object is substituted.", "These compiler-local names interpret current emission, not original debug names. This mapping does not establish full global order, linked retained selection, strict reference agreement or runtime acceptance."], "reason": "Bind the original startup operation to the compiler-generated lifetime of genuine source-owned g_OCEAN_TEXTURES; no synthetic body is authored."}
// symbol    _$E726

// ORIGINAL: 0x0044E6D0 _$E32 0x0044E6D0-0x0044E6E4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x682298 selects initializer 0x44e6a0-0x44e6c4, which registers exit 0x44e6d0-0x44e6e4; full independent instruction decode establishes both exclusive ends.", "Both original operations use the source-bound global storage 0x7a7820; Texture array count 2, stride 0x70, constructor/destructor 0x00619650/0x00619660 through vector helpers 0x006457C2/0x006456E4.", "Earlier observation in the retired donor/seed: Physical startup-root, registered-cleanup and global relocations identify this source-owned object in src/texture_objects.cpp. The adjacent symbol fact names the compiler-emitted operation. Out-of-line class methods supply construction and teardown; no handwritten lifecycle callback or fixed-address object is substituted.", "These compiler-local names interpret current emission, not original debug names. This mapping does not establish full global order, linked retained selection, strict reference agreement or runtime acceptance."], "reason": "Bind the original teardown operation to the compiler-generated lifetime of genuine source-owned g_OCEAN_TEXTURES; no synthetic body is authored."}
// symbol    _$E724

// ORIGINAL: 0x0044E6F0 _$E39 0x0044E6F0-0x0044E706 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x68229c selects initializer 0x44e6f0-0x44e706, which registers exit 0x44e710-0x44e71a; full independent instruction decode establishes both exclusive ends.", "Both original operations use the source-bound global storage 0x799e48; scalar Texture constructor/destructor at 0x00619650/0x00619660.", "Earlier observation in the retired donor/seed: Physical startup-root, registered-cleanup and global relocations identify this source-owned object in src/texture_objects.cpp. The adjacent symbol fact names the compiler-emitted operation. Out-of-line class methods supply construction and teardown; no handwritten lifecycle callback or fixed-address object is substituted.", "These compiler-local names interpret current emission, not original debug names. This mapping does not establish full global order, linked retained selection, strict reference agreement or runtime acceptance."], "reason": "Bind the original startup operation to the compiler-generated lifetime of genuine source-owned g_FLAT_ARID_LAND_TEXTURE; no synthetic body is authored."}
// symbol    _$E731

// ORIGINAL: 0x0044E710 _$E37 0x0044E710-0x0044E71A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x68229c selects initializer 0x44e6f0-0x44e706, which registers exit 0x44e710-0x44e71a; full independent instruction decode establishes both exclusive ends.", "Both original operations use the source-bound global storage 0x799e48; scalar Texture constructor/destructor at 0x00619650/0x00619660.", "Earlier observation in the retired donor/seed: Physical startup-root, registered-cleanup and global relocations identify this source-owned object in src/texture_objects.cpp. The adjacent symbol fact names the compiler-emitted operation. Out-of-line class methods supply construction and teardown; no handwritten lifecycle callback or fixed-address object is substituted.", "These compiler-local names interpret current emission, not original debug names. This mapping does not establish full global order, linked retained selection, strict reference agreement or runtime acceptance."], "reason": "Bind the original teardown operation to the compiler-generated lifetime of genuine source-owned g_FLAT_ARID_LAND_TEXTURE; no synthetic body is authored."}
// symbol    _$E729

// ORIGINAL: 0x0044E720 _$E44 0x0044E720-0x0044E744 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x6822a0 selects initializer 0x44e720-0x44e744, which registers exit 0x44e750-0x44e764; full independent instruction decode establishes both exclusive ends.", "Both original operations use the source-bound global storage 0x799eb8; Texture array count 16, stride 0x70, constructor/destructor 0x00619650/0x00619660 through vector helpers 0x006457C2/0x006456E4.", "Earlier observation in the retired donor/seed: Physical startup-root, registered-cleanup and global relocations identify this source-owned object in src/texture_objects.cpp. The adjacent symbol fact names the compiler-emitted operation. Out-of-line class methods supply construction and teardown; no handwritten lifecycle callback or fixed-address object is substituted.", "These compiler-local names interpret current emission, not original debug names. This mapping does not establish full global order, linked retained selection, strict reference agreement or runtime acceptance."], "reason": "Bind the original startup operation to the compiler-generated lifetime of genuine source-owned g_MOIST_LAND_TEXTURES; no synthetic body is authored."}
// symbol    _$E736

// ORIGINAL: 0x0044E750 _$E42 0x0044E750-0x0044E764 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x6822a0 selects initializer 0x44e720-0x44e744, which registers exit 0x44e750-0x44e764; full independent instruction decode establishes both exclusive ends.", "Both original operations use the source-bound global storage 0x799eb8; Texture array count 16, stride 0x70, constructor/destructor 0x00619650/0x00619660 through vector helpers 0x006457C2/0x006456E4.", "Earlier observation in the retired donor/seed: Physical startup-root, registered-cleanup and global relocations identify this source-owned object in src/texture_objects.cpp. The adjacent symbol fact names the compiler-emitted operation. Out-of-line class methods supply construction and teardown; no handwritten lifecycle callback or fixed-address object is substituted.", "These compiler-local names interpret current emission, not original debug names. This mapping does not establish full global order, linked retained selection, strict reference agreement or runtime acceptance."], "reason": "Bind the original teardown operation to the compiler-generated lifetime of genuine source-owned g_MOIST_LAND_TEXTURES; no synthetic body is authored."}
// symbol    _$E734

// ORIGINAL: 0x0044E770 _$E49 0x0044E770-0x0044E794 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x6822a4 selects initializer 0x44e770-0x44e794, which registers exit 0x44e7a0-0x44e7b4; full independent instruction decode establishes both exclusive ends.", "Both original operations use the source-bound global storage 0x799738; Texture array count 16, stride 0x70, constructor/destructor 0x00619650/0x00619660 through vector helpers 0x006457C2/0x006456E4.", "Earlier observation in the retired donor/seed: Physical startup-root, registered-cleanup and global relocations identify this source-owned object in src/texture_objects.cpp. The adjacent symbol fact names the compiler-emitted operation. Out-of-line class methods supply construction and teardown; no handwritten lifecycle callback or fixed-address object is substituted.", "These compiler-local names interpret current emission, not original debug names. This mapping does not establish full global order, linked retained selection, strict reference agreement or runtime acceptance."], "reason": "Bind the original startup operation to the compiler-generated lifetime of genuine source-owned g_RAINY_LAND_TEXTURES; no synthetic body is authored."}
// symbol    _$E741

// ORIGINAL: 0x0044E7A0 _$E47 0x0044E7A0-0x0044E7B4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x6822a4 selects initializer 0x44e770-0x44e794, which registers exit 0x44e7a0-0x44e7b4; full independent instruction decode establishes both exclusive ends.", "Both original operations use the source-bound global storage 0x799738; Texture array count 16, stride 0x70, constructor/destructor 0x00619650/0x00619660 through vector helpers 0x006457C2/0x006456E4.", "Earlier observation in the retired donor/seed: Physical startup-root, registered-cleanup and global relocations identify this source-owned object in src/texture_objects.cpp. The adjacent symbol fact names the compiler-emitted operation. Out-of-line class methods supply construction and teardown; no handwritten lifecycle callback or fixed-address object is substituted.", "These compiler-local names interpret current emission, not original debug names. This mapping does not establish full global order, linked retained selection, strict reference agreement or runtime acceptance."], "reason": "Bind the original teardown operation to the compiler-generated lifetime of genuine source-owned g_RAINY_LAND_TEXTURES; no synthetic body is authored."}
// symbol    _$E739

// ORIGINAL: 0x0044E7C0 _$E54 0x0044E7C0-0x0044E7E4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x6822a8 selects initializer 0x44e7c0-0x44e7e4, which registers exit 0x44e7f0-0x44e804; full independent instruction decode establishes both exclusive ends.", "Both original operations use the source-bound global storage 0x789c28; Texture array count 15, stride 0x70, constructor/destructor 0x00619650/0x00619660 through vector helpers 0x006457C2/0x006456E4.", "Earlier observation in the retired donor/seed: Physical startup-root, registered-cleanup and global relocations identify this source-owned object in src/texture_objects.cpp. The adjacent symbol fact names the compiler-emitted operation. Out-of-line class methods supply construction and teardown; no handwritten lifecycle callback or fixed-address object is substituted.", "These compiler-local names interpret current emission, not original debug names. This mapping does not establish full global order, linked retained selection, strict reference agreement or runtime acceptance."], "reason": "Bind the original startup operation to the compiler-generated lifetime of genuine source-owned g_JUNGLE_LAND_TEXTURES; no synthetic body is authored."}
// symbol    _$E746

// ORIGINAL: 0x0044E7F0 _$E52 0x0044E7F0-0x0044E804 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x6822a8 selects initializer 0x44e7c0-0x44e7e4, which registers exit 0x44e7f0-0x44e804; full independent instruction decode establishes both exclusive ends.", "Both original operations use the source-bound global storage 0x789c28; Texture array count 15, stride 0x70, constructor/destructor 0x00619650/0x00619660 through vector helpers 0x006457C2/0x006456E4.", "Earlier observation in the retired donor/seed: Physical startup-root, registered-cleanup and global relocations identify this source-owned object in src/texture_objects.cpp. The adjacent symbol fact names the compiler-emitted operation. Out-of-line class methods supply construction and teardown; no handwritten lifecycle callback or fixed-address object is substituted.", "These compiler-local names interpret current emission, not original debug names. This mapping does not establish full global order, linked retained selection, strict reference agreement or runtime acceptance."], "reason": "Bind the original teardown operation to the compiler-generated lifetime of genuine source-owned g_JUNGLE_LAND_TEXTURES; no synthetic body is authored."}
// symbol    _$E744

// ORIGINAL: 0x0044E810 _$E59 0x0044E810-0x0044E826 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x6822ac selects initializer 0x44e810-0x44e826, which registers exit 0x44e830-0x44e83a; full independent instruction decode establishes both exclusive ends.", "Both original operations use the source-bound global storage 0x7ac220; scalar Texture constructor/destructor at 0x00619650/0x00619660.", "Earlier observation in the retired donor/seed: Physical startup-root, registered-cleanup and global relocations identify this source-owned object in src/texture_objects.cpp. The adjacent symbol fact names the compiler-emitted operation. Out-of-line class methods supply construction and teardown; no handwritten lifecycle callback or fixed-address object is substituted.", "These compiler-local names interpret current emission, not original debug names. This mapping does not establish full global order, linked retained selection, strict reference agreement or runtime acceptance."], "reason": "Bind the original startup operation to the compiler-generated lifetime of genuine source-owned g_DUNE_LAND_TEXTURE; no synthetic body is authored."}
// symbol    _$E751

// ORIGINAL: 0x0044E830 _$E57 0x0044E830-0x0044E83A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x6822ac selects initializer 0x44e810-0x44e826, which registers exit 0x44e830-0x44e83a; full independent instruction decode establishes both exclusive ends.", "Both original operations use the source-bound global storage 0x7ac220; scalar Texture constructor/destructor at 0x00619650/0x00619660.", "Earlier observation in the retired donor/seed: Physical startup-root, registered-cleanup and global relocations identify this source-owned object in src/texture_objects.cpp. The adjacent symbol fact names the compiler-emitted operation. Out-of-line class methods supply construction and teardown; no handwritten lifecycle callback or fixed-address object is substituted.", "These compiler-local names interpret current emission, not original debug names. This mapping does not establish full global order, linked retained selection, strict reference agreement or runtime acceptance."], "reason": "Bind the original teardown operation to the compiler-generated lifetime of genuine source-owned g_DUNE_LAND_TEXTURE; no synthetic body is authored."}
// symbol    _$E749

// ORIGINAL: 0x0044E840 _$E64 0x0044E840-0x0044E864 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x6822b0 selects initializer 0x44e840-0x44e864, which registers exit 0x44e870-0x44e884; full independent instruction decode establishes both exclusive ends.", "Both original operations use the source-bound global storage 0x7797f8; Texture array count 8, stride 0x70, constructor/destructor 0x00619650/0x00619660 through vector helpers 0x006457C2/0x006456E4.", "Earlier observation in the retired donor/seed: Physical startup-root, registered-cleanup and global relocations identify this source-owned object in src/texture_objects.cpp. The adjacent symbol fact names the compiler-emitted operation. Out-of-line class methods supply construction and teardown; no handwritten lifecycle callback or fixed-address object is substituted.", "These compiler-local names interpret current emission, not original debug names. This mapping does not establish full global order, linked retained selection, strict reference agreement or runtime acceptance."], "reason": "Bind the original startup operation to the compiler-generated lifetime of genuine source-owned g_SUNNY_MESA_TEXTURES; no synthetic body is authored."}
// symbol    _$E756

// ORIGINAL: 0x0044E870 _$E62 0x0044E870-0x0044E884 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x6822b0 selects initializer 0x44e840-0x44e864, which registers exit 0x44e870-0x44e884; full independent instruction decode establishes both exclusive ends.", "Both original operations use the source-bound global storage 0x7797f8; Texture array count 8, stride 0x70, constructor/destructor 0x00619650/0x00619660 through vector helpers 0x006457C2/0x006456E4.", "Earlier observation in the retired donor/seed: Physical startup-root, registered-cleanup and global relocations identify this source-owned object in src/texture_objects.cpp. The adjacent symbol fact names the compiler-emitted operation. Out-of-line class methods supply construction and teardown; no handwritten lifecycle callback or fixed-address object is substituted.", "These compiler-local names interpret current emission, not original debug names. This mapping does not establish full global order, linked retained selection, strict reference agreement or runtime acceptance."], "reason": "Bind the original teardown operation to the compiler-generated lifetime of genuine source-owned g_SUNNY_MESA_TEXTURES; no synthetic body is authored."}
// symbol    _$E754

// ORIGINAL: 0x0044E890 _$E69 0x0044E890-0x0044E8B4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x6822b4 selects initializer 0x44e890-0x44e8b4, which registers exit 0x44e8c0-0x44e8d4; full independent instruction decode establishes both exclusive ends.", "Both original operations use the source-bound global storage 0x76e8a0; Texture array count 2, stride 0x70, constructor/destructor 0x00619650/0x00619660 through vector helpers 0x006457C2/0x006456E4.", "Earlier observation in the retired donor/seed: Physical startup-root, registered-cleanup and global relocations identify this source-owned object in src/texture_objects.cpp. The adjacent symbol fact names the compiler-emitted operation. Out-of-line class methods supply construction and teardown; no handwritten lifecycle callback or fixed-address object is substituted.", "These compiler-local names interpret current emission, not original debug names. This mapping does not establish full global order, linked retained selection, strict reference agreement or runtime acceptance."], "reason": "Bind the original startup operation to the compiler-generated lifetime of genuine source-owned g_RAINFALL_SINGLE_TILE_TEXTURES; no synthetic body is authored."}
// symbol    _$E761

// ORIGINAL: 0x0044E8C0 _$E67 0x0044E8C0-0x0044E8D4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x6822b4 selects initializer 0x44e890-0x44e8b4, which registers exit 0x44e8c0-0x44e8d4; full independent instruction decode establishes both exclusive ends.", "Both original operations use the source-bound global storage 0x76e8a0; Texture array count 2, stride 0x70, constructor/destructor 0x00619650/0x00619660 through vector helpers 0x006457C2/0x006456E4.", "Earlier observation in the retired donor/seed: Physical startup-root, registered-cleanup and global relocations identify this source-owned object in src/texture_objects.cpp. The adjacent symbol fact names the compiler-emitted operation. Out-of-line class methods supply construction and teardown; no handwritten lifecycle callback or fixed-address object is substituted.", "These compiler-local names interpret current emission, not original debug names. This mapping does not establish full global order, linked retained selection, strict reference agreement or runtime acceptance."], "reason": "Bind the original teardown operation to the compiler-generated lifetime of genuine source-owned g_RAINFALL_SINGLE_TILE_TEXTURES; no synthetic body is authored."}
// symbol    _$E759

// ORIGINAL: 0x0044E8E0 _$E74 0x0044E8E0-0x0044E904 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x6822b8 selects initializer 0x44e8e0-0x44e904, which registers exit 0x44e910-0x44e924; full independent instruction decode establishes both exclusive ends.", "Both original operations use the source-bound global storage 0x792218; Texture array count 9, stride 0x70, constructor/destructor 0x00619650/0x00619660 through vector helpers 0x006457C2/0x006456E4.", "Earlier observation in the retired donor/seed: Physical startup-root, registered-cleanup and global relocations identify this source-owned object in src/texture_objects.cpp. The adjacent symbol fact names the compiler-emitted operation. Out-of-line class methods supply construction and teardown; no handwritten lifecycle callback or fixed-address object is substituted.", "These compiler-local names interpret current emission, not original debug names. This mapping does not establish full global order, linked retained selection, strict reference agreement or runtime acceptance."], "reason": "Bind the original startup operation to the compiler-generated lifetime of genuine source-owned g_ROAD_TEXTURES; no synthetic body is authored."}
// symbol    _$E766

// ORIGINAL: 0x0044E910 _$E72 0x0044E910-0x0044E924 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x6822b8 selects initializer 0x44e8e0-0x44e904, which registers exit 0x44e910-0x44e924; full independent instruction decode establishes both exclusive ends.", "Both original operations use the source-bound global storage 0x792218; Texture array count 9, stride 0x70, constructor/destructor 0x00619650/0x00619660 through vector helpers 0x006457C2/0x006456E4.", "Earlier observation in the retired donor/seed: Physical startup-root, registered-cleanup and global relocations identify this source-owned object in src/texture_objects.cpp. The adjacent symbol fact names the compiler-emitted operation. Out-of-line class methods supply construction and teardown; no handwritten lifecycle callback or fixed-address object is substituted.", "These compiler-local names interpret current emission, not original debug names. This mapping does not establish full global order, linked retained selection, strict reference agreement or runtime acceptance."], "reason": "Bind the original teardown operation to the compiler-generated lifetime of genuine source-owned g_ROAD_TEXTURES; no synthetic body is authored."}
// symbol    _$E764

// ORIGINAL: 0x0044E930 _$E79 0x0044E930-0x0044E954 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x6822bc selects initializer 0x44e930-0x44e954, which registers exit 0x44e960-0x44e974; full independent instruction decode establishes both exclusive ends.", "Both original operations use the source-bound global storage 0x798e08; Texture array count 9, stride 0x70, constructor/destructor 0x00619650/0x00619660 through vector helpers 0x006457C2/0x006456E4.", "Earlier observation in the retired donor/seed: Physical startup-root, registered-cleanup and global relocations identify this source-owned object in src/texture_objects.cpp. The adjacent symbol fact names the compiler-emitted operation. Out-of-line class methods supply construction and teardown; no handwritten lifecycle callback or fixed-address object is substituted.", "These compiler-local names interpret current emission, not original debug names. This mapping does not establish full global order, linked retained selection, strict reference agreement or runtime acceptance."], "reason": "Bind the original startup operation to the compiler-generated lifetime of genuine source-owned g_MAGTUBE_TEXTURES; no synthetic body is authored."}
// symbol    _$E771

// ORIGINAL: 0x0044E960 _$E77 0x0044E960-0x0044E974 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x6822bc selects initializer 0x44e930-0x44e954, which registers exit 0x44e960-0x44e974; full independent instruction decode establishes both exclusive ends.", "Both original operations use the source-bound global storage 0x798e08; Texture array count 9, stride 0x70, constructor/destructor 0x00619650/0x00619660 through vector helpers 0x006457C2/0x006456E4.", "Earlier observation in the retired donor/seed: Physical startup-root, registered-cleanup and global relocations identify this source-owned object in src/texture_objects.cpp. The adjacent symbol fact names the compiler-emitted operation. Out-of-line class methods supply construction and teardown; no handwritten lifecycle callback or fixed-address object is substituted.", "These compiler-local names interpret current emission, not original debug names. This mapping does not establish full global order, linked retained selection, strict reference agreement or runtime acceptance."], "reason": "Bind the original teardown operation to the compiler-generated lifetime of genuine source-owned g_MAGTUBE_TEXTURES; no synthetic body is authored."}
// symbol    _$E769

// ORIGINAL: 0x0044E980 _$E84 0x0044E980-0x0044E9A4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x6822c0 selects initializer 0x44e980-0x44e9a4, which registers exit 0x44e9b0-0x44e9c4; full independent instruction decode establishes both exclusive ends.", "Both original operations use the source-bound global storage 0x7a7aa0; Texture array count 16, stride 0x70, constructor/destructor 0x00619650/0x00619660 through vector helpers 0x006457C2/0x006456E4.", "Earlier observation in the retired donor/seed: Physical startup-root, registered-cleanup and global relocations identify this source-owned object in src/texture_objects.cpp. The adjacent symbol fact names the compiler-emitted operation. Out-of-line class methods supply construction and teardown; no handwritten lifecycle callback or fixed-address object is substituted.", "These compiler-local names interpret current emission, not original debug names. This mapping does not establish full global order, linked retained selection, strict reference agreement or runtime acceptance."], "reason": "Bind the original startup operation to the compiler-generated lifetime of genuine source-owned g_RIVER_TEXTURES; no synthetic body is authored."}
// symbol    _$E776

// ORIGINAL: 0x0044E9B0 _$E82 0x0044E9B0-0x0044E9C4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x6822c0 selects initializer 0x44e980-0x44e9a4, which registers exit 0x44e9b0-0x44e9c4; full independent instruction decode establishes both exclusive ends.", "Both original operations use the source-bound global storage 0x7a7aa0; Texture array count 16, stride 0x70, constructor/destructor 0x00619650/0x00619660 through vector helpers 0x006457C2/0x006456E4.", "Earlier observation in the retired donor/seed: Physical startup-root, registered-cleanup and global relocations identify this source-owned object in src/texture_objects.cpp. The adjacent symbol fact names the compiler-emitted operation. Out-of-line class methods supply construction and teardown; no handwritten lifecycle callback or fixed-address object is substituted.", "These compiler-local names interpret current emission, not original debug names. This mapping does not establish full global order, linked retained selection, strict reference agreement or runtime acceptance."], "reason": "Bind the original teardown operation to the compiler-generated lifetime of genuine source-owned g_RIVER_TEXTURES; no synthetic body is authored."}
// symbol    _$E774

// ORIGINAL: 0x0044E9D0 _$E89 0x0044E9D0-0x0044E9F4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x6822c4 selects initializer 0x44e9d0-0x44e9f4, which registers exit 0x44ea00-0x44ea14; full independent instruction decode establishes both exclusive ends.", "Both original operations use the source-bound global storage 0x78a340; Texture array count 3, stride 0x70, constructor/destructor 0x00619650/0x00619660 through vector helpers 0x006457C2/0x006456E4.", "Earlier observation in the retired donor/seed: Physical startup-root, registered-cleanup and global relocations identify this source-owned object in src/texture_objects.cpp. The adjacent symbol fact names the compiler-emitted operation. Out-of-line class methods supply construction and teardown; no handwritten lifecycle callback or fixed-address object is substituted.", "These compiler-local names interpret current emission, not original debug names. This mapping does not establish full global order, linked retained selection, strict reference agreement or runtime acceptance."], "reason": "Bind the original startup operation to the compiler-generated lifetime of genuine source-owned g_MOUNT_PLANET_TEXTURES; no synthetic body is authored."}
// symbol    _$E781

// ORIGINAL: 0x0044EA00 _$E87 0x0044EA00-0x0044EA14 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x6822c4 selects initializer 0x44e9d0-0x44e9f4, which registers exit 0x44ea00-0x44ea14; full independent instruction decode establishes both exclusive ends.", "Both original operations use the source-bound global storage 0x78a340; Texture array count 3, stride 0x70, constructor/destructor 0x00619650/0x00619660 through vector helpers 0x006457C2/0x006456E4.", "Earlier observation in the retired donor/seed: Physical startup-root, registered-cleanup and global relocations identify this source-owned object in src/texture_objects.cpp. The adjacent symbol fact names the compiler-emitted operation. Out-of-line class methods supply construction and teardown; no handwritten lifecycle callback or fixed-address object is substituted.", "These compiler-local names interpret current emission, not original debug names. This mapping does not establish full global order, linked retained selection, strict reference agreement or runtime acceptance."], "reason": "Bind the original teardown operation to the compiler-generated lifetime of genuine source-owned g_MOUNT_PLANET_TEXTURES; no synthetic body is authored."}
// symbol    _$E779

// ORIGINAL: 0x0044EA20 _$E94 0x0044EA20-0x0044EA44 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x6822c8 selects initializer 0x44ea20-0x44ea44, which registers exit 0x44ea50-0x44ea64; full independent instruction decode establishes both exclusive ends.", "Both original operations use the source-bound global storage 0x788100; Texture array count 3, stride 0x70, constructor/destructor 0x00619650/0x00619660 through vector helpers 0x006457C2/0x006456E4.", "Earlier observation in the retired donor/seed: Physical startup-root, registered-cleanup and global relocations identify this source-owned object in src/texture_objects.cpp. The adjacent symbol fact names the compiler-emitted operation. Out-of-line class methods supply construction and teardown; no handwritten lifecycle callback or fixed-address object is substituted.", "These compiler-local names interpret current emission, not original debug names. This mapping does not establish full global order, linked retained selection, strict reference agreement or runtime acceptance."], "reason": "Bind the original startup operation to the compiler-generated lifetime of genuine source-owned g_GARLAND_CRATER_TEXTURES; no synthetic body is authored."}
// symbol    _$E786

// ORIGINAL: 0x0044EA50 _$E92 0x0044EA50-0x0044EA64 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x6822c8 selects initializer 0x44ea20-0x44ea44, which registers exit 0x44ea50-0x44ea64; full independent instruction decode establishes both exclusive ends.", "Both original operations use the source-bound global storage 0x788100; Texture array count 3, stride 0x70, constructor/destructor 0x00619650/0x00619660 through vector helpers 0x006457C2/0x006456E4.", "Earlier observation in the retired donor/seed: Physical startup-root, registered-cleanup and global relocations identify this source-owned object in src/texture_objects.cpp. The adjacent symbol fact names the compiler-emitted operation. Out-of-line class methods supply construction and teardown; no handwritten lifecycle callback or fixed-address object is substituted.", "These compiler-local names interpret current emission, not original debug names. This mapping does not establish full global order, linked retained selection, strict reference agreement or runtime acceptance."], "reason": "Bind the original teardown operation to the compiler-generated lifetime of genuine source-owned g_GARLAND_CRATER_TEXTURES; no synthetic body is authored."}
// symbol    _$E784

// ORIGINAL: 0x0044EA70 _$E99 0x0044EA70-0x0044EA94 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x6822cc selects initializer 0x44ea70-0x44ea94, which registers exit 0x44eaa0-0x44eab4; full independent instruction decode establishes both exclusive ends.", "Both original operations use the source-bound global storage 0x776a80; Texture array count 30, stride 0x70, constructor/destructor 0x00619650/0x00619660 through vector helpers 0x006457C2/0x006456E4.", "Earlier observation in the retired donor/seed: Physical startup-root, registered-cleanup and global relocations identify this source-owned object in src/texture_objects.cpp. The adjacent symbol fact names the compiler-emitted operation. Out-of-line class methods supply construction and teardown; no handwritten lifecycle callback or fixed-address object is substituted.", "These compiler-local names interpret current emission, not original debug names. This mapping does not establish full global order, linked retained selection, strict reference agreement or runtime acceptance."], "reason": "Bind the original startup operation to the compiler-generated lifetime of genuine source-owned g_FUNGUS_TEXTURES; no synthetic body is authored."}
// symbol    _$E791

// ORIGINAL: 0x0044EAA0 _$E97 0x0044EAA0-0x0044EAB4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x6822cc selects initializer 0x44ea70-0x44ea94, which registers exit 0x44eaa0-0x44eab4; full independent instruction decode establishes both exclusive ends.", "Both original operations use the source-bound global storage 0x776a80; Texture array count 30, stride 0x70, constructor/destructor 0x00619650/0x00619660 through vector helpers 0x006457C2/0x006456E4.", "Earlier observation in the retired donor/seed: Physical startup-root, registered-cleanup and global relocations identify this source-owned object in src/texture_objects.cpp. The adjacent symbol fact names the compiler-emitted operation. Out-of-line class methods supply construction and teardown; no handwritten lifecycle callback or fixed-address object is substituted.", "These compiler-local names interpret current emission, not original debug names. This mapping does not establish full global order, linked retained selection, strict reference agreement or runtime acceptance."], "reason": "Bind the original teardown operation to the compiler-generated lifetime of genuine source-owned g_FUNGUS_TEXTURES; no synthetic body is authored."}
// symbol    _$E789

// ORIGINAL: 0x0044EAC0 _$E104 0x0044EAC0-0x0044EAE4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x6822d0 selects initializer 0x44eac0-0x44eae4, which registers exit 0x44eaf0-0x44eb04; full independent instruction decode establishes both exclusive ends.", "Both original operations use the source-bound global storage 0x799238; Texture array count 9, stride 0x70, constructor/destructor 0x00619650/0x00619660 through vector helpers 0x006457C2/0x006456E4.", "Earlier observation in the retired donor/seed: Physical startup-root, registered-cleanup and global relocations identify this source-owned object in src/texture_objects.cpp. The adjacent symbol fact names the compiler-emitted operation. Out-of-line class methods supply construction and teardown; no handwritten lifecycle callback or fixed-address object is substituted.", "These compiler-local names interpret current emission, not original debug names. This mapping does not establish full global order, linked retained selection, strict reference agreement or runtime acceptance."], "reason": "Bind the original startup operation to the compiler-generated lifetime of genuine source-owned g_FARM_TEXTURES; no synthetic body is authored."}
// symbol    _$E796

// ORIGINAL: 0x0044EAF0 _$E102 0x0044EAF0-0x0044EB04 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x6822d0 selects initializer 0x44eac0-0x44eae4, which registers exit 0x44eaf0-0x44eb04; full independent instruction decode establishes both exclusive ends.", "Both original operations use the source-bound global storage 0x799238; Texture array count 9, stride 0x70, constructor/destructor 0x00619650/0x00619660 through vector helpers 0x006457C2/0x006456E4.", "Earlier observation in the retired donor/seed: Physical startup-root, registered-cleanup and global relocations identify this source-owned object in src/texture_objects.cpp. The adjacent symbol fact names the compiler-emitted operation. Out-of-line class methods supply construction and teardown; no handwritten lifecycle callback or fixed-address object is substituted.", "These compiler-local names interpret current emission, not original debug names. This mapping does not establish full global order, linked retained selection, strict reference agreement or runtime acceptance."], "reason": "Bind the original teardown operation to the compiler-generated lifetime of genuine source-owned g_FARM_TEXTURES; no synthetic body is authored."}
// symbol    _$E794

// ORIGINAL: 0x0044EB10 _$E109 0x0044EB10-0x0044EB34 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x6822d4 selects initializer 0x44eb10-0x44eb34, which registers exit 0x44eb40-0x44eb54; full independent instruction decode establishes both exclusive ends.", "Both original operations use the source-bound global storage 0x78a758; Texture array count 16, stride 0x70, constructor/destructor 0x00619650/0x00619660 through vector helpers 0x006457C2/0x006456E4.", "Earlier observation in the retired donor/seed: Physical startup-root, registered-cleanup and global relocations identify this source-owned object in src/texture_objects.cpp. The adjacent symbol fact names the compiler-emitted operation. Out-of-line class methods supply construction and teardown; no handwritten lifecycle callback or fixed-address object is substituted.", "These compiler-local names interpret current emission, not original debug names. This mapping does not establish full global order, linked retained selection, strict reference agreement or runtime acceptance."], "reason": "Bind the original startup operation to the compiler-generated lifetime of genuine source-owned g_FOREST_TEXTURES; no synthetic body is authored."}
// symbol    _$E801

// ORIGINAL: 0x0044EB40 _$E107 0x0044EB40-0x0044EB54 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x6822d4 selects initializer 0x44eb10-0x44eb34, which registers exit 0x44eb40-0x44eb54; full independent instruction decode establishes both exclusive ends.", "Both original operations use the source-bound global storage 0x78a758; Texture array count 16, stride 0x70, constructor/destructor 0x00619650/0x00619660 through vector helpers 0x006457C2/0x006456E4.", "Earlier observation in the retired donor/seed: Physical startup-root, registered-cleanup and global relocations identify this source-owned object in src/texture_objects.cpp. The adjacent symbol fact names the compiler-emitted operation. Out-of-line class methods supply construction and teardown; no handwritten lifecycle callback or fixed-address object is substituted.", "These compiler-local names interpret current emission, not original debug names. This mapping does not establish full global order, linked retained selection, strict reference agreement or runtime acceptance."], "reason": "Bind the original teardown operation to the compiler-generated lifetime of genuine source-owned g_FOREST_TEXTURES; no synthetic body is authored."}
// symbol    _$E799

// ORIGINAL: 0x0044EB60 _$E114 0x0044EB60-0x0044EB76 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x6822d8 selects initializer 0x44eb60-0x44eb76, which registers exit 0x44eb80-0x44eb8a; full independent instruction decode establishes both exclusive ends.", "Both original operations use the source-bound global storage 0x78dd80; scalar Texture constructor/destructor at 0x00619650/0x00619660.", "Earlier observation in the retired donor/seed: Physical startup-root, registered-cleanup and global relocations identify this source-owned object in src/texture_objects.cpp. The adjacent symbol fact names the compiler-emitted operation. Out-of-line class methods supply construction and teardown; no handwritten lifecycle callback or fixed-address object is substituted.", "These compiler-local names interpret current emission, not original debug names. This mapping does not establish full global order, linked retained selection, strict reference agreement or runtime acceptance."], "reason": "Bind the original startup operation to the compiler-generated lifetime of genuine source-owned g_RAINFALL_SINGLE_TILE_TEXTURE; no synthetic body is authored."}
// symbol    _$E806

// ORIGINAL: 0x0044EB80 _$E112 0x0044EB80-0x0044EB8A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x6822d8 selects initializer 0x44eb60-0x44eb76, which registers exit 0x44eb80-0x44eb8a; full independent instruction decode establishes both exclusive ends.", "Both original operations use the source-bound global storage 0x78dd80; scalar Texture constructor/destructor at 0x00619650/0x00619660.", "Earlier observation in the retired donor/seed: Physical startup-root, registered-cleanup and global relocations identify this source-owned object in src/texture_objects.cpp. The adjacent symbol fact names the compiler-emitted operation. Out-of-line class methods supply construction and teardown; no handwritten lifecycle callback or fixed-address object is substituted.", "These compiler-local names interpret current emission, not original debug names. This mapping does not establish full global order, linked retained selection, strict reference agreement or runtime acceptance."], "reason": "Bind the original teardown operation to the compiler-generated lifetime of genuine source-owned g_RAINFALL_SINGLE_TILE_TEXTURE; no synthetic body is authored."}
// symbol    _$E804

// Mutable preference state begins at 1.0; the 100.0 factor converts the
// stored gamma scalar to the integer value written to the preferences file.
// RECOVERY_OBJECT: v2 0x006846A8 0x006846AC ?PrefWinGammaCorrection@@3MA 0x00491400
float PrefWinGammaCorrection = 1.0f;

// Shared UI aggregate used by apopup.cpp, asave.cpp and newtechwin.cpp; its
// pointer targets are the interface sprites and middle Buffer homed above. The
// source owner is an inferred asset closure, not a historical TU assertion.
// RECOVERY_OBJECT: v1 0x006846B0 ?InterfaceStandardPopupBoxStyle@@3UBoxSpriteParams@@A
BoxSpriteParams InterfaceStandardPopupBoxStyle = {
    &StdPopupsTopLeftIcon,
    &PopupTopRightPicture,
    &IfaceStandardDialogBottomLeftTile,
    &PopupBottomRightSprite,
    &IfaceStandardPopupTopMiddleImage,
    &PopupBottomMiddleSprite,
    &WindowStandardDialogMiddleLeftImage,
    &PopupCentreRightSprite,
    &StandardPopupMiddleImage,
    7
};

// new_base4CFD66/4CFE77 reads a writable eight-entry portrait pointer table.
// Its initial targets are the diplomacy Sprites at FactionArt+4D0 with
// the independently established65C object stride. Keep the pointer slots:
// initial targets alone do not justify erasing this mutable indirection.
// RECOVERY_OBJECT: v2 0x006846D8 0x006846F8 ?FactionDiplomacyPortraits@@3PAPAVSprite@@A 0x004CF7C0
Sprite *FactionDiplomacyPortraits[MaxPlayerNum] = {
    &FactionsImagesTable[0].diplomacy, &FactionsImagesTable[1].diplomacy,
    &FactionsImagesTable[2].diplomacy, &FactionsImagesTable[3].diplomacy,
    &FactionsImagesTable[4].diplomacy, &FactionsImagesTable[5].diplomacy,
    &FactionsImagesTable[6].diplomacy, &FactionsImagesTable[7].diplomacy
};

// RECOVERY_OBJECT: v2 0x006846F8 0x0068472D _TerrainCoastRemapSource 0x00451C50
static unsigned char TerrainCoastRemapSource[] = {
#include "terrain_coast_remap.inc"
};
static_assert(sizeof(TerrainCoastRemapSource) == 53, "terrain remap extent");

// 0x00684730 - the 53-entry coast-mask table draw_coast's remap comes from
// (stride 8, one row per corner code). Values above 1 select bytes at
// CoastPaletteValues[value + 2]; code 7 repeats palette[7..4] three times.
// load_terrain publishes this shared twelve-byte owner. The deep-radar walk
// uses the existing Chassis[].triad member, not a separate character table.
// 465379 selects a column using the three-bit coast mask, then advances
// eight bytes for each of 53 remap entries. Values above 1 select the
// separately mutable coast palette; this table does not own that palette.
// The table lies in this unit's .data run (after TerrainCoastRemapSource
// 0x006846F8, both neighbours are this unit's) and in .data, not .rdata, while
// its only reader is mapwin.cpp's draw_coast: an external, non-const object.
// RECOVERY_OBJECT: v4 0x00684730 0x006848D8 _CoastMaskTable 0x004632D0 target ?CoastMaskTable@@3PAY07EA
unsigned char CoastMaskTable[53][8] = {
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 1, 0, 1, 0, 1, 0, 1},
    {0, 1, 0, 1, 0, 1, 1, 1},
    {0, 0, 0, 0, 1, 1, 1, 1},
    {0, 0, 0, 1, 1, 1, 1, 1},
    {0, 0, 0, 0, 0, 0, 0, 1},
    {0, 5, 0, 5, 0, 5, 0, 5},
    {0, 4, 0, 4, 0, 4, 0, 4},
    {0, 3, 0, 3, 0, 3, 0, 3},
    {0, 2, 0, 1, 0, 2, 0, 2},
    {0, 0, 0, 0, 5, 5, 5, 5},
    {0, 0, 0, 0, 4, 4, 4, 4},
    {0, 0, 0, 0, 3, 3, 3, 3},
    {0, 0, 0, 0, 2, 2, 2, 2},
    {0, 0, 0, 0, 0, 0, 0, 5},
    {0, 0, 0, 0, 0, 0, 0, 4},
    {0, 0, 0, 0, 0, 0, 0, 3},
    {0, 0, 0, 0, 0, 0, 0, 2},
    {0, 5, 0, 5, 0, 5, 0, 1},
    {0, 4, 0, 4, 0, 4, 0, 1},
    {0, 3, 0, 3, 0, 3, 0, 1},
    {0, 2, 0, 2, 0, 2, 0, 1},
    {0, 0, 0, 0, 5, 5, 5, 1},
    {0, 0, 0, 0, 4, 4, 4, 1},
    {0, 0, 0, 0, 3, 3, 3, 1},
    {0, 0, 0, 0, 2, 2, 2, 1},
    {0, 0, 0, 5, 0, 0, 5, 1},
    {0, 0, 0, 4, 0, 0, 4, 1},
    {0, 0, 0, 3, 0, 0, 3, 1},
    {0, 0, 0, 2, 0, 0, 2, 1},
    {0, 1, 0, 1, 0, 1, 5, 1},
    {0, 1, 0, 1, 0, 1, 4, 1},
    {0, 1, 0, 1, 0, 1, 3, 1},
    {0, 1, 0, 1, 0, 1, 2, 1},
    {0, 0, 0, 5, 1, 1, 1, 1},
    {0, 0, 0, 4, 1, 1, 1, 1},
    {0, 0, 0, 3, 1, 1, 1, 1},
    {0, 0, 0, 2, 1, 1, 1, 1},
    {0, 5, 0, 1, 0, 5, 1, 1},
    {0, 4, 0, 1, 0, 4, 1, 1},
    {0, 3, 0, 1, 0, 3, 1, 1},
    {0, 2, 0, 1, 0, 2, 1, 1},
    {0, 0, 0, 1, 5, 5, 1, 1},
    {0, 0, 0, 1, 4, 4, 1, 1},
    {0, 0, 0, 1, 3, 3, 1, 1},
    {0, 0, 0, 1, 2, 2, 1, 1},
    {0, 5, 0, 1, 2, 0, 1, 1},
    {0, 4, 0, 1, 3, 0, 1, 1},
    {0, 3, 0, 1, 4, 0, 1, 1},
    {0, 5, 5, 1, 5, 0, 1, 1},
    {0, 4, 4, 1, 4, 0, 1, 1},
    {0, 2, 0, 1, 0, 3, 1, 1},
    {0, 0, 0, 1, 5, 3, 1, 1},
};

// Both Windows editions retain these sequences after the coast masks.
// The first and third runs descend through five palette entries exactly
// 64 indices apart. Grouping by ramp is inferred. No live reader is known.
// RECOVERY_OBJECT: v1 0x006848D8 ?IconPaletteRamps@@3PAY04HA
int IconPaletteRamps[3][5] = {
    {60, 59, 58, 57, 56},
    {15, 18, 21, 25, 29},
    {124, 123, 122, 121, 120},
};

// Both editions retain three more increasing runs, each covering four
// indices in a range of five or six. The leading trio and final single
// index fall outside those runs. Palette interpretation and grouping are
// provisional. These are distinct from the twelve live CoastPaletteValues
// samples taken from Rainfall.pcx by load_terrain.
// RECOVERY_OBJECT: v1 0x00684914 ?IconPaletteIndices@@3PAHA
int IconPaletteIndices[3] = {2, 160, 4};
// RECOVERY_OBJECT: v1 0x00684920 ?IconPaletteSteps@@3PAY03HA
int IconPaletteSteps[3][4] = {
    {89, 90, 91, 93},
    {204, 205, 206, 208},
    {105, 106, 108, 110}
};
// RECOVERY_OBJECT: v1 0x00684950 ?IconPaletteLastIndex@@3HA
int IconPaletteLastIndex = 55;

// The final curve uses 16-bit steps in both editions, ending immediately
// before the names.
// RECOVERY_OBJECT: v1 0x00684954 ?IconFalloff@@3PAFA
short IconFalloff[16] = {
    100, 100, 100, 100, 98, 97, 96, 95, 94, 93, 90, 80, 70, 60, 50, 40
};

// Construction455F10 and destruction456010 enumerate the same37 Sprite
// members, including cleanup on partial construction. Real member lifetime
// supplies those operations and unwind actions exactly once.
// Superseded seed deleted; seed paths below are historical Git provenance.
// Superseded seed deleted; seed paths below are historical Git provenance.

// CRT slot6820B4 selects44CC50: construct eight elements at78E978 with
// stride65C, then register44CC80 to destroy that same vector at exit.
// This independently bounds78E978..791C58; the last two members of each
// element occupy604..65C. Content loading and linked startup ordering
// remain unfinished; the compiler owns the new vector's lifetime.


// RECOVERY_OBJECT: v4 0x00788250 0x00789A50 ?ConstantColorTables@@3PAY0BAA@EA 0x00423570 target ?UniformColorTablesSet@@3PAY0BAA@EA
unsigned char UniformColorTablesSet[24][256];
// RECOVERY_OBJECT: v4 0x00789B48 0x00789B54 ?VehHoverLightsOffset@@3UVOX_Vect@@A 0x00451030 target ?VehicleLightsHoverOffset@@3UVOX_Vect@@A
VOX_Vect VehicleLightsHoverOffset; // 0x00789B48
// RECOVERY_OBJECT: v4 0x00792664 0x00798664 ?ArmorTintColorTables@@3PAY1BI@BAA@EA 0x00423570 target ?UnitArmorPaletteRamps@@3PAY1BI@BAA@EA
unsigned char UnitArmorPaletteRamps[4][24][256];
// RECOVERY_OBJECT: v4 0x00798C30 0x00798C3C ?VehHoverGunOffset@@3UVOX_Vect@@A 0x00451030 target ?VehicleHovercraftGunOffset@@3UVOX_Vect@@A
VOX_Vect VehicleHovercraftGunOffset;    // 0x00798C30
// RECOVERY_OBJECT: v4 0x0079A618 0x0079A624 ?VehDropOffset@@3UVOX_Vect@@A 0x00451030 target ?VehPodShift@@3UVOX_Vect@@A
VOX_Vect VehPodShift;        // 0x0079A618
// RECOVERY_OBJECT: v4 0x0079A7EC 0x007A67EC ?BodyTintColorTables@@3PAY1BI@BAA@EA 0x00423570 target ?BodySideColourTables@@3PAY1BI@BAA@EA
unsigned char BodySideColourTables[8][24][256];
// load_voxels derives these offsets from the first part's two step vectors:
// AVGMTGUN, adroper, AVHT-GunReposition, and AVHT-LightsReposition.
// RECOVERY_OBJECT: v4 0x007AC1B0 0x007AC1BC ?VehGunMountOffset@@3UVOX_Vect@@A 0x00451030 target ?VehGunDeltaMount@@3UVOX_Vect@@A
VOX_Vect VehGunDeltaMount;    // 0x007AC1B0

// ===== MANAGED GLOBALS - real objects, homed to their domain =====
// In the shipped image these live at fixed data addresses and are
// constructed before WinMain by the CRT's dynamic-initializer walk.
// Here the same recovered constructors run through this build's own
// startup, and the matching destructors close them at exit.
// Both radius objects initially contain zeroes. Texture's constructor writes
// through offset 0x6C; independently constructed CaviarData at 0x788028 and
// Sprite[3] at 0x75B8C8 bound their storage, independently of this build's sizeof.
// Original CRT entries 0x68228C/0x682290 invoke 0x44E5F0/0x44E620 in order;
// their registered exits 0x44E610/0x44E640 call Texture::~Texture in reverse.
// Asset extraction belongs to load_terrain (0x451C50), homed in game.cpp.
// Original CRT 0044E650 (table 00682294) constructs 4 Texture object(s);
// exit 0044E680 uses the same extent. Initial zero storage is not lifetime proof.
// Original CRT 0044E6A0 (table 00682298) constructs 2 Texture object(s);
// exit 0044E6D0 uses the same extent. Initial zero storage is not lifetime proof.
// Original CRT 0044E6F0 (table 0068229C) constructs 1 Texture object(s);
// exit 0044E710 uses the same extent. Initial zero storage is not lifetime proof.
// Original CRT 0044E720 (table 006822A0) constructs 16 Texture object(s);
// exit 0044E750 uses the same extent. Initial zero storage is not lifetime proof.
// Original CRT 0044E770 (table 006822A4) constructs 16 Texture object(s);
// exit 0044E7A0 uses the same extent. Initial zero storage is not lifetime proof.
// Original CRT 0044E7C0 (table 006822A8) constructs 15 Texture object(s);
// exit 0044E7F0 uses the same extent. Initial zero storage is not lifetime proof.
// Original CRT 0044E810 (table 006822AC) constructs 1 Texture object(s);
// exit 0044E830 uses the same extent. Initial zero storage is not lifetime proof.
// Original CRT 0044E840 (table 006822B0) constructs 8 Texture object(s);
// exit 0044E870 uses the same extent. Initial zero storage is not lifetime proof.
// Original CRT 0044E890 (table 006822B4) constructs 2 Texture object(s);
// exit 0044E8C0 uses the same extent. Initial zero storage is not lifetime proof.
// Original CRT 0044E8E0 (table 006822B8) constructs 9 Texture object(s);
// exit 0044E910 uses the same extent. Initial zero storage is not lifetime proof.
// Original CRT 0044E930 (table 006822BC) constructs 9 Texture object(s);
// exit 0044E960 uses the same extent. Initial zero storage is not lifetime proof.
// Original CRT 0044E980 (table 006822C0) constructs 16 Texture object(s);
// exit 0044E9B0 uses the same extent. Initial zero storage is not lifetime proof.
// Original CRT 0044E9D0 (table 006822C4) constructs 3 Texture object(s);
// exit 0044EA00 uses the same extent. Initial zero storage is not lifetime proof.
// Original CRT 0044EA20 (table 006822C8) constructs 3 Texture object(s);
// exit 0044EA50 uses the same extent. Initial zero storage is not lifetime proof.
// Original CRT 0044EA70 (table 006822CC) constructs 30 Texture object(s);
// exit 0044EAA0 uses the same extent. Initial zero storage is not lifetime proof.
// Original CRT 0044EAC0 (table 006822D0) constructs 9 Texture object(s);
// exit 0044EAF0 uses the same extent. Initial zero storage is not lifetime proof.
// Original CRT 0044EB10 (table 006822D4) constructs 16 Texture object(s);
// exit 0044EB40 uses the same extent. Initial zero storage is not lifetime proof.
// Original CRT 0044EB60 (table 006822D8) constructs 1 Texture object(s);
// exit 0044EB80 uses the same extent. Initial zero storage is not lifetime proof.

// ORIGINAL: 0x0044EB90 _$E221 0x0044EB90-0x0044EBB4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006822DC selects init 0x0044EB90-0x0044EBB4, registering fini 0x0044EBC0-0x0044EBD4; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00791C58; array count 6, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E221 via .CRT$XCU and registers _$E219, with relocations naming ?g_TER1_WHITE_ORG_YEL_TILE_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_TER1_WHITE_ORG_YEL_TILE_SPRITES; no callback body is authored."}
// symbol    _$E811

// ORIGINAL: 0x0044EBC0 _$E219 0x0044EBC0-0x0044EBD4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006822DC selects init 0x0044EB90-0x0044EBB4, registering fini 0x0044EBC0-0x0044EBD4; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00791C58; array count 6, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E221 via .CRT$XCU and registers _$E219, with relocations naming ?g_TER1_WHITE_ORG_YEL_TILE_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_TER1_WHITE_ORG_YEL_TILE_SPRITES; no callback body is authored."}
// symbol    _$E809

// ORIGINAL: 0x0044EBE0 _$E226 0x0044EBE0-0x0044EC04 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006822E0 selects init 0x0044EBE0-0x0044EC04, registering fini 0x0044EC10-0x0044EC24; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007A99A0; array count 9, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E226 via .CRT$XCU and registers _$E224, with relocations naming ?g_TER1_BOTTOM_LEFT_TILE_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_TER1_BOTTOM_LEFT_TILE_SPRITES; no callback body is authored."}
// symbol    _$E816

// ORIGINAL: 0x0044EC10 _$E224 0x0044EC10-0x0044EC24 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006822E0 selects init 0x0044EBE0-0x0044EC04, registering fini 0x0044EC10-0x0044EC24; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007A99A0; array count 9, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E226 via .CRT$XCU and registers _$E224, with relocations naming ?g_TER1_BOTTOM_LEFT_TILE_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_TER1_BOTTOM_LEFT_TILE_SPRITES; no callback body is authored."}
// symbol    _$E814

// ORIGINAL: 0x0044EC30 _$E231 0x0044EC30-0x0044EC54 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006822E4 selects init 0x0044EC30-0x0044EC54, registering fini 0x0044EC60-0x0044EC74; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00779420; array count 2, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E231 via .CRT$XCU and registers _$E229, with relocations naming ?g_TER1_UNUSED_SPRITES2@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_TER1_UNUSED_SPRITES2; no callback body is authored."}
// symbol    _$E821

// ORIGINAL: 0x0044EC60 _$E229 0x0044EC60-0x0044EC74 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006822E4 selects init 0x0044EC30-0x0044EC54, registering fini 0x0044EC60-0x0044EC74; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00779420; array count 2, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E231 via .CRT$XCU and registers _$E229, with relocations naming ?g_TER1_UNUSED_SPRITES2@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_TER1_UNUSED_SPRITES2; no callback body is authored."}
// symbol    _$E819

// ORIGINAL: 0x0044EC80 _$E236 0x0044EC80-0x0044EC96 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006822E8 selects init 0x0044EC80-0x0044EC96, registering fini 0x0044ECA0-0x0044ECAA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00776A50; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E236 via .CRT$XCU and registers _$E234, with relocations naming ?g_TER1_MINE_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_TER1_MINE_SPRITE; no callback body is authored."}
// symbol    _$E826

// ORIGINAL: 0x0044ECA0 _$E234 0x0044ECA0-0x0044ECAA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006822E8 selects init 0x0044EC80-0x0044EC96, registering fini 0x0044ECA0-0x0044ECAA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00776A50; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E236 via .CRT$XCU and registers _$E234, with relocations naming ?g_TER1_MINE_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_TER1_MINE_SPRITE; no callback body is authored."}
// symbol    _$E824

// ORIGINAL: 0x0044ECB0 _$E241 0x0044ECB0-0x0044ECC6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006822EC selects init 0x0044ECB0-0x0044ECC6, registering fini 0x0044ECD0-0x0044ECDA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007991F8; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E241 via .CRT$XCU and registers _$E239, with relocations naming ?g_TER1_SOLAR_COLLECTOR_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_TER1_SOLAR_COLLECTOR_SPRITE; no callback body is authored."}
// symbol    _$E831

// ORIGINAL: 0x0044ECD0 _$E239 0x0044ECD0-0x0044ECDA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006822EC selects init 0x0044ECB0-0x0044ECC6, registering fini 0x0044ECD0-0x0044ECDA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007991F8; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E241 via .CRT$XCU and registers _$E239, with relocations naming ?g_TER1_SOLAR_COLLECTOR_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_TER1_SOLAR_COLLECTOR_SPRITE; no callback body is authored."}
// symbol    _$E829

// ORIGINAL: 0x0044ECE0 _$E246 0x0044ECE0-0x0044ECF6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006822F0 selects init 0x0044ECE0-0x0044ECF6, registering fini 0x0044ED00-0x0044ED0A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078A5B0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E246 via .CRT$XCU and registers _$E244, with relocations naming ?g_TER1_TIDAL_HARNESS_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_TER1_TIDAL_HARNESS_SPRITE; no callback body is authored."}
// symbol    _$E836

// ORIGINAL: 0x0044ED00 _$E244 0x0044ED00-0x0044ED0A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006822F0 selects init 0x0044ECE0-0x0044ECF6, registering fini 0x0044ED00-0x0044ED0A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078A5B0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E246 via .CRT$XCU and registers _$E244, with relocations naming ?g_TER1_TIDAL_HARNESS_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_TER1_TIDAL_HARNESS_SPRITE; no callback body is authored."}
// symbol    _$E834

// ORIGINAL: 0x0044ED10 _$E251 0x0044ED10-0x0044ED26 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006822F4 selects init 0x0044ED10-0x0044ED26, registering fini 0x0044ED30-0x0044ED3A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00789B68; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E251 via .CRT$XCU and registers _$E249, with relocations naming ?g_TER1_MINING_PLATFORM_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_TER1_MINING_PLATFORM_SPRITE; no callback body is authored."}
// symbol    _$E841

// ORIGINAL: 0x0044ED30 _$E249 0x0044ED30-0x0044ED3A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006822F4 selects init 0x0044ED10-0x0044ED26, registering fini 0x0044ED30-0x0044ED3A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00789B68; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E251 via .CRT$XCU and registers _$E249, with relocations naming ?g_TER1_MINING_PLATFORM_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_TER1_MINING_PLATFORM_SPRITE; no callback body is authored."}
// symbol    _$E839

// ORIGINAL: 0x0044ED40 _$E256 0x0044ED40-0x0044ED56 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006822F8 selects init 0x0044ED40-0x0044ED56, registering fini 0x0044ED60-0x0044ED6A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00798C40; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E256 via .CRT$XCU and registers _$E254, with relocations naming ?g_TER1_TUT_BLANK_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_TER1_TUT_BLANK_SPRITE; no callback body is authored."}
// symbol    _$E846

// ORIGINAL: 0x0044ED60 _$E254 0x0044ED60-0x0044ED6A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006822F8 selects init 0x0044ED40-0x0044ED56, registering fini 0x0044ED60-0x0044ED6A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00798C40; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E256 via .CRT$XCU and registers _$E254, with relocations naming ?g_TER1_TUT_BLANK_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_TER1_TUT_BLANK_SPRITE; no callback body is authored."}
// symbol    _$E844

// ORIGINAL: 0x0044ED70 _$E261 0x0044ED70-0x0044ED86 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006822FC selects init 0x0044ED70-0x0044ED86, registering fini 0x0044ED90-0x0044ED9A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007A6860; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E261 via .CRT$XCU and registers _$E259, with relocations naming ?g_TER1_KELP_FARM_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_TER1_KELP_FARM_SPRITE; no callback body is authored."}
// symbol    _$E851

// ORIGINAL: 0x0044ED90 _$E259 0x0044ED90-0x0044ED9A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006822FC selects init 0x0044ED70-0x0044ED86, registering fini 0x0044ED90-0x0044ED9A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007A6860; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E261 via .CRT$XCU and registers _$E259, with relocations naming ?g_TER1_KELP_FARM_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_TER1_KELP_FARM_SPRITE; no callback body is authored."}
// symbol    _$E849

// ORIGINAL: 0x0044EDA0 _$E266 0x0044EDA0-0x0044EDB6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682300 selects init 0x0044EDA0-0x0044EDB6, registering fini 0x0044EDC0-0x0044EDCA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00779390; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E266 via .CRT$XCU and registers _$E264, with relocations naming ?g_TER1_CONDENSER_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_TER1_CONDENSER_SPRITE; no callback body is authored."}
// symbol    _$E856

// ORIGINAL: 0x0044EDC0 _$E264 0x0044EDC0-0x0044EDCA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682300 selects init 0x0044EDA0-0x0044EDB6, registering fini 0x0044EDC0-0x0044EDCA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00779390; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E266 via .CRT$XCU and registers _$E264, with relocations naming ?g_TER1_CONDENSER_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_TER1_CONDENSER_SPRITE; no callback body is authored."}
// symbol    _$E854

// ORIGINAL: 0x0044EDD0 _$E271 0x0044EDD0-0x0044EDE6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682304 selects init 0x0044EDD0-0x0044EDE6, registering fini 0x0044EDF0-0x0044EDFA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007ABF60; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E271 via .CRT$XCU and registers _$E269, with relocations naming ?g_TER1_ECHELON_MIRROR_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_TER1_ECHELON_MIRROR_SPRITE; no callback body is authored."}
// symbol    _$E861

// ORIGINAL: 0x0044EDF0 _$E269 0x0044EDF0-0x0044EDFA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682304 selects init 0x0044EDD0-0x0044EDE6, registering fini 0x0044EDF0-0x0044EDFA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007ABF60; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E271 via .CRT$XCU and registers _$E269, with relocations naming ?g_TER1_ECHELON_MIRROR_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_TER1_ECHELON_MIRROR_SPRITE; no callback body is authored."}
// symbol    _$E859

// ORIGINAL: 0x0044EE00 _$E276 0x0044EE00-0x0044EE16 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682308 selects init 0x0044EE00-0x0044EE16, registering fini 0x0044EE20-0x0044EE2A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078DD20; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E276 via .CRT$XCU and registers _$E274, with relocations naming ?g_TER1_BOREHOLE_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_TER1_BOREHOLE_SPRITE; no callback body is authored."}
// symbol    _$E866

// ORIGINAL: 0x0044EE20 _$E274 0x0044EE20-0x0044EE2A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682308 selects init 0x0044EE00-0x0044EE16, registering fini 0x0044EE20-0x0044EE2A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078DD20; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E276 via .CRT$XCU and registers _$E274, with relocations naming ?g_TER1_BOREHOLE_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_TER1_BOREHOLE_SPRITE; no callback body is authored."}
// symbol    _$E864

// ORIGINAL: 0x0044EE30 _$E281 0x0044EE30-0x0044EE46 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068230C selects init 0x0044EE30-0x0044EE46, registering fini 0x0044EE50-0x0044EE5A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007ACB88; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E281 via .CRT$XCU and registers _$E279, with relocations naming ?g_TER1_BOREHOLE_CLUSTER_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_TER1_BOREHOLE_CLUSTER_SPRITE; no callback body is authored."}
// symbol    _$E871

// ORIGINAL: 0x0044EE50 _$E279 0x0044EE50-0x0044EE5A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068230C selects init 0x0044EE30-0x0044EE46, registering fini 0x0044EE50-0x0044EE5A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007ACB88; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E281 via .CRT$XCU and registers _$E279, with relocations naming ?g_TER1_BOREHOLE_CLUSTER_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_TER1_BOREHOLE_CLUSTER_SPRITE; no callback body is authored."}
// symbol    _$E869

// ORIGINAL: 0x0044EE60 _$E286 0x0044EE60-0x0044EE84 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682310 selects init 0x0044EE60-0x0044EE84, registering fini 0x0044EE90-0x0044EEA4; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007AC098; array count 6, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E286 via .CRT$XCU and registers _$E284, with relocations naming ?g_TER1_MANIFOLD_NEXUS_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_TER1_MANIFOLD_NEXUS_SPRITES; no callback body is authored."}
// symbol    _$E876

// ORIGINAL: 0x0044EE90 _$E284 0x0044EE90-0x0044EEA4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682310 selects init 0x0044EE60-0x0044EE84, registering fini 0x0044EE90-0x0044EEA4; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007AC098; array count 6, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E286 via .CRT$XCU and registers _$E284, with relocations naming ?g_TER1_MANIFOLD_NEXUS_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_TER1_MANIFOLD_NEXUS_SPRITES; no callback body is authored."}
// symbol    _$E874

// ORIGINAL: 0x0044EEB0 _$E291 0x0044EEB0-0x0044EED4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682314 selects init 0x0044EEB0-0x0044EED4, registering fini 0x0044EEE0-0x0044EEF4; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00776758; array count 15, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E291 via .CRT$XCU and registers _$E289, with relocations naming ?g_TER1WRECK_UNITY_WRECKAGE_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_TER1WRECK_UNITY_WRECKAGE_SPRITES; no callback body is authored."}
// symbol    _$E881

// ORIGINAL: 0x0044EEE0 _$E289 0x0044EEE0-0x0044EEF4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682314 selects init 0x0044EEB0-0x0044EED4, registering fini 0x0044EEE0-0x0044EEF4; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00776758; array count 15, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E291 via .CRT$XCU and registers _$E289, with relocations naming ?g_TER1WRECK_UNITY_WRECKAGE_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_TER1WRECK_UNITY_WRECKAGE_SPRITES; no callback body is authored."}
// symbol    _$E879

// ORIGINAL: 0x0044EF00 _$E296 0x0044EF00-0x0044EF24 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682318 selects init 0x0044EF00-0x0044EF24, registering fini 0x0044EF30-0x0044EF44; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00799658; array count 4, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E296 via .CRT$XCU and registers _$E294, with relocations naming ?g_TER1WRECK_UNITY_WRECKAGE_ALT_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_TER1WRECK_UNITY_WRECKAGE_ALT_SPRITES; no callback body is authored."}
// symbol    _$E886

// ORIGINAL: 0x0044EF30 _$E294 0x0044EF30-0x0044EF44 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682318 selects init 0x0044EF00-0x0044EF24, registering fini 0x0044EF30-0x0044EF44; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00799658; array count 4, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E296 via .CRT$XCU and registers _$E294, with relocations naming ?g_TER1WRECK_UNITY_WRECKAGE_ALT_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_TER1WRECK_UNITY_WRECKAGE_ALT_SPRITES; no callback body is authored."}
// symbol    _$E884

// ORIGINAL: 0x0044EF50 _$E301 0x0044EF50-0x0044EF74 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068231C selects init 0x0044EF50-0x0044EF74, registering fini 0x0044EF80-0x0044EF94; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007ACD70; array count 6, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E301 via .CRT$XCU and registers _$E299, with relocations naming ?g_FOSSIL_FIELD_RIDGE_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_FOSSIL_FIELD_RIDGE_SPRITES; no callback body is authored."}
// symbol    _$E891

// ORIGINAL: 0x0044EF80 _$E299 0x0044EF80-0x0044EF94 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068231C selects init 0x0044EF50-0x0044EF74, registering fini 0x0044EF80-0x0044EF94; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007ACD70; array count 6, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E301 via .CRT$XCU and registers _$E299, with relocations naming ?g_FOSSIL_FIELD_RIDGE_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_FOSSIL_FIELD_RIDGE_SPRITES; no callback body is authored."}
// symbol    _$E889

// ORIGINAL: 0x0044EFA0 _$E306 0x0044EFA0-0x0044EFC4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682320 selects init 0x0044EFA0-0x0044EFC4, registering fini 0x0044EFD0-0x0044EFE4; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007792B0; array count 5, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E306 via .CRT$XCU and registers _$E304, with relocations naming ?g_TER1_UNUSED_SPRITES1@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_TER1_UNUSED_SPRITES1; no callback body is authored."}
// symbol    _$E896

// ORIGINAL: 0x0044EFD0 _$E304 0x0044EFD0-0x0044EFE4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682320 selects init 0x0044EFA0-0x0044EFC4, registering fini 0x0044EFD0-0x0044EFE4; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007792B0; array count 5, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E306 via .CRT$XCU and registers _$E304, with relocations naming ?g_TER1_UNUSED_SPRITES1@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_TER1_UNUSED_SPRITES1; no callback body is authored."}
// symbol    _$E894

// ORIGINAL: 0x0044EFF0 _$E311 0x0044EFF0-0x0044F014 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682324 selects init 0x0044EFF0-0x0044F014, registering fini 0x0044F020-0x0044F034; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00791FC8; array count 5, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E311 via .CRT$XCU and registers _$E309, with relocations naming ?g_TER1_FARM_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_TER1_FARM_SPRITES; no callback body is authored."}
// symbol    _$E901

// ORIGINAL: 0x0044F020 _$E309 0x0044F020-0x0044F034 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682324 selects init 0x0044EFF0-0x0044F014, registering fini 0x0044F020-0x0044F034; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00791FC8; array count 5, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E311 via .CRT$XCU and registers _$E309, with relocations naming ?g_TER1_FARM_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_TER1_FARM_SPRITES; no callback body is authored."}
// symbol    _$E899

// ORIGINAL: 0x0044F040 _$E316 0x0044F040-0x0044F064 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682328 selects init 0x0044F040-0x0044F064, registering fini 0x0044F070-0x0044F084; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0079A710; array count 5, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E316 via .CRT$XCU and registers _$E314, with relocations naming ?g_TER1_SOIL_ENRICHER_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_TER1_SOIL_ENRICHER_SPRITES; no callback body is authored."}
// symbol    _$E906

// ORIGINAL: 0x0044F070 _$E314 0x0044F070-0x0044F084 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682328 selects init 0x0044F040-0x0044F064, registering fini 0x0044F070-0x0044F084; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0079A710; array count 5, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E316 via .CRT$XCU and registers _$E314, with relocations naming ?g_TER1_SOIL_ENRICHER_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_TER1_SOIL_ENRICHER_SPRITES; no callback body is authored."}
// symbol    _$E904

// ORIGINAL: 0x0044F090 _$E321 0x0044F090-0x0044F0B4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068232C selects init 0x0044F090-0x0044F0B4, registering fini 0x0044F0C0-0x0044F0D4; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0075B230; array count 12, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E321 via .CRT$XCU and registers _$E319, with relocations naming ?g_TER1_SEA_LAND_RESOURCE_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_TER1_SEA_LAND_RESOURCE_SPRITES; no callback body is authored."}
// symbol    _$E911

// ORIGINAL: 0x0044F0C0 _$E319 0x0044F0C0-0x0044F0D4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068232C selects init 0x0044F090-0x0044F0B4, registering fini 0x0044F0C0-0x0044F0D4; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0075B230; array count 12, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E321 via .CRT$XCU and registers _$E319, with relocations naming ?g_TER1_SEA_LAND_RESOURCE_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_TER1_SEA_LAND_RESOURCE_SPRITES; no callback body is authored."}
// symbol    _$E909

// ORIGINAL: 0x0044F0E0 _$E326 0x0044F0E0-0x0044F104 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682330 selects init 0x0044F0E0-0x0044F104, registering fini 0x0044F110-0x0044F124; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078A650; array count 6, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E326 via .CRT$XCU and registers _$E324, with relocations naming ?g_TER1_LANDMARK_RESOURCE_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_TER1_LANDMARK_RESOURCE_SPRITES; no callback body is authored."}
// symbol    _$E916

// ORIGINAL: 0x0044F110 _$E324 0x0044F110-0x0044F124 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682330 selects init 0x0044F0E0-0x0044F104, registering fini 0x0044F110-0x0044F124; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078A650; array count 6, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E326 via .CRT$XCU and registers _$E324, with relocations naming ?g_TER1_LANDMARK_RESOURCE_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_TER1_LANDMARK_RESOURCE_SPRITES; no callback body is authored."}
// symbol    _$E914

// ORIGINAL: 0x0044F130 _$E331 0x0044F130-0x0044F154 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682334 selects init 0x0044F130-0x0044F154, registering fini 0x0044F160-0x0044F174; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00779770; array count 2, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E331 via .CRT$XCU and registers _$E329, with relocations naming ?g_GLOW_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_GLOW_SPRITES; no callback body is authored."}
// symbol    _$E921

// ORIGINAL: 0x0044F160 _$E329 0x0044F160-0x0044F174 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682334 selects init 0x0044F130-0x0044F154, registering fini 0x0044F160-0x0044F174; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00779770; array count 2, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E331 via .CRT$XCU and registers _$E329, with relocations naming ?g_GLOW_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_GLOW_SPRITES; no callback body is authored."}
// symbol    _$E919

// ORIGINAL: 0x0044F180 _$E336 0x0044F180-0x0044F1A4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682338 selects init 0x0044F180-0x0044F1A4, registering fini 0x0044F1B0-0x0044F1C4; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0077AFF8; array count 6, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E336 via .CRT$XCU and registers _$E334, with relocations naming ?g_TER1_UNITY_POD_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_TER1_UNITY_POD_SPRITES; no callback body is authored."}
// symbol    _$E926

// ORIGINAL: 0x0044F1B0 _$E334 0x0044F1B0-0x0044F1C4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682338 selects init 0x0044F180-0x0044F1A4, registering fini 0x0044F1B0-0x0044F1C4; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0077AFF8; array count 6, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E336 via .CRT$XCU and registers _$E334, with relocations naming ?g_TER1_UNITY_POD_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_TER1_UNITY_POD_SPRITES; no callback body is authored."}
// symbol    _$E924

// ORIGINAL: 0x0044F1D0 _$E341 0x0044F1D0-0x0044F1E6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068233C selects init 0x0044F1D0-0x0044F1E6, registering fini 0x0044F1F0-0x0044F1FA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0075B098; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E341 via .CRT$XCU and registers _$E339, with relocations naming ?g_TER1_MONOLITH_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_TER1_MONOLITH_SPRITE; no callback body is authored."}
// symbol    _$E931

// ORIGINAL: 0x0044F1F0 _$E339 0x0044F1F0-0x0044F1FA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068233C selects init 0x0044F1D0-0x0044F1E6, registering fini 0x0044F1F0-0x0044F1FA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0075B098; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E341 via .CRT$XCU and registers _$E339, with relocations naming ?g_TER1_MONOLITH_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_TER1_MONOLITH_SPRITE; no callback body is authored."}
// symbol    _$E929

// ORIGINAL: 0x0044F200 _$E346 0x0044F200-0x0044F216 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682340 selects init 0x0044F200-0x0044F216, registering fini 0x0044F220-0x0044F22A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007AD010; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E346 via .CRT$XCU and registers _$E344, with relocations naming ?g_TER1_BUNKER_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_TER1_BUNKER_SPRITE; no callback body is authored."}
// symbol    _$E936

// ORIGINAL: 0x0044F220 _$E344 0x0044F220-0x0044F22A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682340 selects init 0x0044F200-0x0044F216, registering fini 0x0044F220-0x0044F22A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007AD010; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E346 via .CRT$XCU and registers _$E344, with relocations naming ?g_TER1_BUNKER_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_TER1_BUNKER_SPRITE; no callback body is authored."}
// symbol    _$E934

// ORIGINAL: 0x0044F230 _$E351 0x0044F230-0x0044F246 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682344 selects init 0x0044F230-0x0044F246, registering fini 0x0044F250-0x0044F25A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007ACC60; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E351 via .CRT$XCU and registers _$E349, with relocations naming ?g_TER1_AIRBASE_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_TER1_AIRBASE_SPRITE; no callback body is authored."}
// symbol    _$E941

// ORIGINAL: 0x0044F250 _$E349 0x0044F250-0x0044F25A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682344 selects init 0x0044F230-0x0044F246, registering fini 0x0044F250-0x0044F25A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007ACC60; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E351 via .CRT$XCU and registers _$E349, with relocations naming ?g_TER1_AIRBASE_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_TER1_AIRBASE_SPRITE; no callback body is authored."}
// symbol    _$E939

// ORIGINAL: 0x0044F260 _$E356 0x0044F260-0x0044F276 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682348 selects init 0x0044F260-0x0044F276, registering fini 0x0044F280-0x0044F28A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007A6830; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E356 via .CRT$XCU and registers _$E354, with relocations naming ?g_TER1_SENSOR_ARRAY_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_TER1_SENSOR_ARRAY_SPRITE; no callback body is authored."}
// symbol    _$E946

// ORIGINAL: 0x0044F280 _$E354 0x0044F280-0x0044F28A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682348 selects init 0x0044F260-0x0044F276, registering fini 0x0044F280-0x0044F28A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007A6830; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E356 via .CRT$XCU and registers _$E354, with relocations naming ?g_TER1_SENSOR_ARRAY_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_TER1_SENSOR_ARRAY_SPRITE; no callback body is authored."}
// symbol    _$E944

// ORIGINAL: 0x0044F290 _$E361 0x0044F290-0x0044F2B4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068234C selects init 0x0044F290-0x0044F2B4, registering fini 0x0044F2C0-0x0044F2D4; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007ACBB8; array count 2, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E361 via .CRT$XCU and registers _$E359, with relocations naming ?g_RAINFALL_DOUBLE_TILE_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_RAINFALL_DOUBLE_TILE_SPRITES; no callback body is authored."}
// symbol    _$E951

// ORIGINAL: 0x0044F2C0 _$E359 0x0044F2C0-0x0044F2D4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068234C selects init 0x0044F290-0x0044F2B4, registering fini 0x0044F2C0-0x0044F2D4; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007ACBB8; array count 2, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E361 via .CRT$XCU and registers _$E359, with relocations naming ?g_RAINFALL_DOUBLE_TILE_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_RAINFALL_DOUBLE_TILE_SPRITES; no callback body is authored."}
// symbol    _$E949

// ORIGINAL: 0x0044F2E0 _$E366 0x0044F2E0-0x0044F307 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682350 selects init 0x0044F2E0-0x0044F307, registering fini 0x0044F310-0x0044F327; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007777A0; array count 152, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E366 via .CRT$XCU and registers _$E364, with relocations naming ?g_VEH_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_VEH_SPRITES; no callback body is authored."}
// symbol    _$E956

// ORIGINAL: 0x0044F310 _$E364 0x0044F310-0x0044F327 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682350 selects init 0x0044F2E0-0x0044F307, registering fini 0x0044F310-0x0044F327; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007777A0; array count 152, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E366 via .CRT$XCU and registers _$E364, with relocations naming ?g_VEH_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_VEH_SPRITES; no callback body is authored."}
// symbol    _$E954

// ORIGINAL: 0x0044F330 _$E371 0x0044F330-0x0044F354 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682354 selects init 0x0044F330-0x0044F354, registering fini 0x0044F360-0x0044F374; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078B778; array count 112, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E371 via .CRT$XCU and registers _$E369, with relocations naming ?g_FLAGS_VEH_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_FLAGS_VEH_SPRITES; no callback body is authored."}
// symbol    _$E961

// ORIGINAL: 0x0044F360 _$E369 0x0044F360-0x0044F374 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682354 selects init 0x0044F330-0x0044F354, registering fini 0x0044F360-0x0044F374; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078B778; array count 112, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E371 via .CRT$XCU and registers _$E369, with relocations naming ?g_FLAGS_VEH_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_FLAGS_VEH_SPRITES; no callback body is authored."}
// symbol    _$E959

// ORIGINAL: 0x0044F380 _$E376 0x0044F380-0x0044F3A4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682358 selects init 0x0044F380-0x0044F3A4, registering fini 0x0044F3B0-0x0044F3C4; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0075B450; array count 16, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E376 via .CRT$XCU and registers _$E374, with relocations naming ?g_ICONS_GENERAL_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_ICONS_GENERAL_SPRITES; no callback body is authored."}
// symbol    _$E966

// ORIGINAL: 0x0044F3B0 _$E374 0x0044F3B0-0x0044F3C4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682358 selects init 0x0044F380-0x0044F3A4, registering fini 0x0044F3B0-0x0044F3C4; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0075B450; array count 16, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E376 via .CRT$XCU and registers _$E374, with relocations naming ?g_ICONS_GENERAL_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_ICONS_GENERAL_SPRITES; no callback body is authored."}
// symbol    _$E964

// ORIGINAL: 0x0044F3D0 _$E381 0x0044F3D0-0x0044F3F4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068235C selects init 0x0044F3D0-0x0044F3F4, registering fini 0x0044F400-0x0044F414; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007A72A0; array count 32, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E381 via .CRT$XCU and registers _$E379, with relocations naming ?g_RESOURCE_ICON_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_RESOURCE_ICON_SPRITES; no callback body is authored."}
// symbol    _$E971

// ORIGINAL: 0x0044F400 _$E379 0x0044F400-0x0044F414 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068235C selects init 0x0044F3D0-0x0044F3F4, registering fini 0x0044F400-0x0044F414; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007A72A0; array count 32, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E381 via .CRT$XCU and registers _$E379, with relocations naming ?g_RESOURCE_ICON_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_RESOURCE_ICON_SPRITES; no callback body is authored."}
// symbol    _$E969

// ORIGINAL: 0x0044F420 _$E386 0x0044F420-0x0044F444 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682360 selects init 0x0044F420-0x0044F444, registering fini 0x0044F450-0x0044F464; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078CAD0; array count 8, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E386 via .CRT$XCU and registers _$E384, with relocations naming ?g_CITIZEN_LG_CURSOR_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_CITIZEN_LG_CURSOR_SPRITES; no callback body is authored."}
// symbol    _$E976

// ORIGINAL: 0x0044F450 _$E384 0x0044F450-0x0044F464 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682360 selects init 0x0044F420-0x0044F444, registering fini 0x0044F450-0x0044F464; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078CAD0; array count 8, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E386 via .CRT$XCU and registers _$E384, with relocations naming ?g_CITIZEN_LG_CURSOR_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_CITIZEN_LG_CURSOR_SPRITES; no callback body is authored."}
// symbol    _$E974

// ORIGINAL: 0x0044F470 _$E391 0x0044F470-0x0044F494 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682364 selects init 0x0044F470-0x0044F494, registering fini 0x0044F4A0-0x0044F4B4; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007765C0; array count 7, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E391 via .CRT$XCU and registers _$E389, with relocations naming ?g_SPECIALIST_LG_CURSOR_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_SPECIALIST_LG_CURSOR_SPRITES; no callback body is authored."}
// symbol    _$E981

// ORIGINAL: 0x0044F4A0 _$E389 0x0044F4A0-0x0044F4B4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682364 selects init 0x0044F470-0x0044F494, registering fini 0x0044F4A0-0x0044F4B4; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007765C0; array count 7, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E391 via .CRT$XCU and registers _$E389, with relocations naming ?g_SPECIALIST_LG_CURSOR_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_SPECIALIST_LG_CURSOR_SPRITES; no callback body is authored."}
// symbol    _$E979

// ORIGINAL: 0x0044F4C0 _$E396 0x0044F4C0-0x0044F4E4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682368 selects init 0x0044F4C0-0x0044F4E4, registering fini 0x0044F4F0-0x0044F504; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00776420; array count 8, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E396 via .CRT$XCU and registers _$E394, with relocations naming ?g_CITIZEN_SM_CURSOR_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_CITIZEN_SM_CURSOR_SPRITES; no callback body is authored."}
// symbol    _$E986

// ORIGINAL: 0x0044F4F0 _$E394 0x0044F4F0-0x0044F504 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682368 selects init 0x0044F4C0-0x0044F4E4, registering fini 0x0044F4F0-0x0044F504; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00776420; array count 8, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E396 via .CRT$XCU and registers _$E394, with relocations naming ?g_CITIZEN_SM_CURSOR_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_CITIZEN_SM_CURSOR_SPRITES; no callback body is authored."}
// symbol    _$E984

// ORIGINAL: 0x0044F510 _$E401 0x0044F510-0x0044F534 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068236C selects init 0x0044F510-0x0044F534, registering fini 0x0044F540-0x0044F554; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00779B78; array count 7, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E401 via .CRT$XCU and registers _$E399, with relocations naming ?g_SPECIALIST_SM_CURSOR_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_SPECIALIST_SM_CURSOR_SPRITES; no callback body is authored."}
// symbol    _$E991

// ORIGINAL: 0x0044F540 _$E399 0x0044F540-0x0044F554 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068236C selects init 0x0044F510-0x0044F534, registering fini 0x0044F540-0x0044F554; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00779B78; array count 7, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E401 via .CRT$XCU and registers _$E399, with relocations naming ?g_SPECIALIST_SM_CURSOR_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_SPECIALIST_SM_CURSOR_SPRITES; no callback body is authored."}
// symbol    _$E989

// ORIGINAL: 0x0044F560 _$E406 0x0044F560-0x0044F584 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682370 selects init 0x0044F560-0x0044F584, registering fini 0x0044F590-0x0044F5A4; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007AD1B0; array count 4, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E406 via .CRT$XCU and registers _$E404, with relocations naming ?g_AL_CITIZEN_LG_CURSOR_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_AL_CITIZEN_LG_CURSOR_SPRITES; no callback body is authored."}
// symbol    _$E996

// ORIGINAL: 0x0044F590 _$E404 0x0044F590-0x0044F5A4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682370 selects init 0x0044F560-0x0044F584, registering fini 0x0044F590-0x0044F5A4; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007AD1B0; array count 4, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E406 via .CRT$XCU and registers _$E404, with relocations naming ?g_AL_CITIZEN_LG_CURSOR_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_AL_CITIZEN_LG_CURSOR_SPRITES; no callback body is authored."}
// symbol    _$E994

// ORIGINAL: 0x0044F5B0 _$E411 0x0044F5B0-0x0044F5D4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682374 selects init 0x0044F5B0-0x0044F5D4, registering fini 0x0044F5E0-0x0044F5F4; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00798CD0; array count 7, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E411 via .CRT$XCU and registers _$E409, with relocations naming ?g_AL_SPECIALIST_LG_CURSOR_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_AL_SPECIALIST_LG_CURSOR_SPRITES; no callback body is authored."}
// symbol    _$E1001

// ORIGINAL: 0x0044F5E0 _$E409 0x0044F5E0-0x0044F5F4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682374 selects init 0x0044F5B0-0x0044F5D4, registering fini 0x0044F5E0-0x0044F5F4; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00798CD0; array count 7, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E411 via .CRT$XCU and registers _$E409, with relocations naming ?g_AL_SPECIALIST_LG_CURSOR_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_AL_SPECIALIST_LG_CURSOR_SPRITES; no callback body is authored."}
// symbol    _$E999

// ORIGINAL: 0x0044F600 _$E416 0x0044F600-0x0044F624 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682378 selects init 0x0044F600-0x0044F624, registering fini 0x0044F630-0x0044F644; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0075B180; array count 4, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E416 via .CRT$XCU and registers _$E414, with relocations naming ?g_AL_CITIZEN_SM_CURSOR_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_AL_CITIZEN_SM_CURSOR_SPRITES; no callback body is authored."}
// symbol    _$E1006

// ORIGINAL: 0x0044F630 _$E414 0x0044F630-0x0044F644 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682378 selects init 0x0044F600-0x0044F624, registering fini 0x0044F630-0x0044F644; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0075B180; array count 4, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E416 via .CRT$XCU and registers _$E414, with relocations naming ?g_AL_CITIZEN_SM_CURSOR_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_AL_CITIZEN_SM_CURSOR_SPRITES; no callback body is authored."}
// symbol    _$E1004

// ORIGINAL: 0x0044F650 _$E421 0x0044F650-0x0044F674 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068237C selects init 0x0044F650-0x0044F674, registering fini 0x0044F680-0x0044F694; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0075B710; array count 7, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E421 via .CRT$XCU and registers _$E419, with relocations naming ?g_AL_SPECIALIST_SM_CURSOR_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_AL_SPECIALIST_SM_CURSOR_SPRITES; no callback body is authored."}
// symbol    _$E1011

// ORIGINAL: 0x0044F680 _$E419 0x0044F680-0x0044F694 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068237C selects init 0x0044F650-0x0044F674, registering fini 0x0044F680-0x0044F694; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0075B710; array count 7, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E421 via .CRT$XCU and registers _$E419, with relocations naming ?g_AL_SPECIALIST_SM_CURSOR_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_AL_SPECIALIST_SM_CURSOR_SPRITES; no callback body is authored."}
// symbol    _$E1009

// ORIGINAL: 0x0044F6A0 _$E426 0x0044F6A0-0x0044F6B6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682380 selects init 0x0044F6A0-0x0044F6B6, registering fini 0x0044F6C0-0x0044F6CA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00791F98; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E426 via .CRT$XCU and registers _$E424, with relocations naming ?g_RED_ALIEN_HEAD_ICON_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_RED_ALIEN_HEAD_ICON_SPRITE; no callback body is authored."}
// symbol    _$E1016

// ORIGINAL: 0x0044F6C0 _$E424 0x0044F6C0-0x0044F6CA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682380 selects init 0x0044F6A0-0x0044F6B6, registering fini 0x0044F6C0-0x0044F6CA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00791F98; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E426 via .CRT$XCU and registers _$E424, with relocations naming ?g_RED_ALIEN_HEAD_ICON_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_RED_ALIEN_HEAD_ICON_SPRITE; no callback body is authored."}
// symbol    _$E1014

// ORIGINAL: 0x0044F6D0 _$E431 0x0044F6D0-0x0044F6F4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682384 selects init 0x0044F6D0-0x0044F6F4, registering fini 0x0044F700-0x0044F714; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0075AE20; array count 4, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E431 via .CRT$XCU and registers _$E429, with relocations naming ?g_SILVER_MENU_ICON_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_SILVER_MENU_ICON_SPRITES; no callback body is authored."}
// symbol    _$E1021

// ORIGINAL: 0x0044F700 _$E429 0x0044F700-0x0044F714 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682384 selects init 0x0044F6D0-0x0044F6F4, registering fini 0x0044F700-0x0044F714; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0075AE20; array count 4, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E431 via .CRT$XCU and registers _$E429, with relocations naming ?g_SILVER_MENU_ICON_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_SILVER_MENU_ICON_SPRITES; no callback body is authored."}
// symbol    _$E1019

// ORIGINAL: 0x0044F720 _$E436 0x0044F720-0x0044F744 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682388 selects init 0x0044F720-0x0044F744, registering fini 0x0044F750-0x0044F764; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0075AF68; array count 2, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E436 via .CRT$XCU and registers _$E434, with relocations naming ?g_SILVER_CHECKBOX_ICON_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_SILVER_CHECKBOX_ICON_SPRITES; no callback body is authored."}
// symbol    _$E1026

// ORIGINAL: 0x0044F750 _$E434 0x0044F750-0x0044F764 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682388 selects init 0x0044F720-0x0044F744, registering fini 0x0044F750-0x0044F764; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0075AF68; array count 2, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E436 via .CRT$XCU and registers _$E434, with relocations naming ?g_SILVER_CHECKBOX_ICON_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_SILVER_CHECKBOX_ICON_SPRITES; no callback body is authored."}
// symbol    _$E1024

// ORIGINAL: 0x0044F770 _$E441 0x0044F770-0x0044F786 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068238C selects init 0x0044F770-0x0044F786, registering fini 0x0044F790-0x0044F79A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0075AD88; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E441 via .CRT$XCU and registers _$E439, with relocations naming ?g_RED_MALE_HEAD_ICON_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_RED_MALE_HEAD_ICON_SPRITE; no callback body is authored."}
// symbol    _$E1031

// ORIGINAL: 0x0044F790 _$E439 0x0044F790-0x0044F79A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068238C selects init 0x0044F770-0x0044F786, registering fini 0x0044F790-0x0044F79A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0075AD88; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E441 via .CRT$XCU and registers _$E439, with relocations naming ?g_RED_MALE_HEAD_ICON_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_RED_MALE_HEAD_ICON_SPRITE; no callback body is authored."}
// symbol    _$E1029

// ORIGINAL: 0x0044F7A0 _$E446 0x0044F7A0-0x0044F7B6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682390 selects init 0x0044F7A0-0x0044F7B6, registering fini 0x0044F7C0-0x0044F7CA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078A520; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E446 via .CRT$XCU and registers _$E444, with relocations naming ?g_NULL_RESOURCE_ICON_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_NULL_RESOURCE_ICON_SPRITE; no callback body is authored."}
// symbol    _$E1036

// ORIGINAL: 0x0044F7C0 _$E444 0x0044F7C0-0x0044F7CA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682390 selects init 0x0044F7A0-0x0044F7B6, registering fini 0x0044F7C0-0x0044F7CA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078A520; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E446 via .CRT$XCU and registers _$E444, with relocations naming ?g_NULL_RESOURCE_ICON_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_NULL_RESOURCE_ICON_SPRITE; no callback body is authored."}
// symbol    _$E1034

// ORIGINAL: 0x0044F7D0 _$E451 0x0044F7D0-0x0044F7F4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682394 selects init 0x0044F7D0-0x0044F7F4, registering fini 0x0044F800-0x0044F814; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0075AF10; array count 2, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E451 via .CRT$XCU and registers _$E449, with relocations naming ?g_PEACE_SIGN_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_PEACE_SIGN_SPRITES; no callback body is authored."}
// symbol    _$E1041

// ORIGINAL: 0x0044F800 _$E449 0x0044F800-0x0044F814 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682394 selects init 0x0044F7D0-0x0044F7F4, registering fini 0x0044F800-0x0044F814; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0075AF10; array count 2, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E451 via .CRT$XCU and registers _$E449, with relocations naming ?g_PEACE_SIGN_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_PEACE_SIGN_SPRITES; no callback body is authored."}
// symbol    _$E1039

// ORIGINAL: 0x0044F820 _$E456 0x0044F820-0x0044F836 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682398 selects init 0x0044F820-0x0044F836, registering fini 0x0044F840-0x0044F84A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00776728; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E456 via .CRT$XCU and registers _$E454, with relocations naming ?g_ICON_TILE_SQUARE_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_ICON_TILE_SQUARE_SPRITE; no callback body is authored."}
// symbol    _$E1046

// ORIGINAL: 0x0044F840 _$E454 0x0044F840-0x0044F84A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682398 selects init 0x0044F820-0x0044F836, registering fini 0x0044F840-0x0044F84A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00776728; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E456 via .CRT$XCU and registers _$E454, with relocations naming ?g_ICON_TILE_SQUARE_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_ICON_TILE_SQUARE_SPRITE; no callback body is authored."}
// symbol    _$E1044

// ORIGINAL: 0x0044F850 _$E461 0x0044F850-0x0044F877 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068239C selects init 0x0044F850-0x0044F877, registering fini 0x0044F880-0x0044F897; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007A9B30; array count 144, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E461 via .CRT$XCU and registers _$E459, with relocations naming ?g_XI_BOOM_VEH_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_XI_BOOM_VEH_SPRITES; no callback body is authored."}
// symbol    _$E1051

// ORIGINAL: 0x0044F880 _$E459 0x0044F880-0x0044F897 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068239C selects init 0x0044F850-0x0044F877, registering fini 0x0044F880-0x0044F897; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007A9B30; array count 144, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E461 via .CRT$XCU and registers _$E459, with relocations naming ?g_XI_BOOM_VEH_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_XI_BOOM_VEH_SPRITES; no callback body is authored."}
// symbol    _$E1049

// ORIGINAL: 0x0044F8A0 _$E466 0x0044F8A0-0x0044F8C4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006823A0 selects init 0x0044F8A0-0x0044F8C4, registering fini 0x0044F8D0-0x0044F8E4; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007AB460; array count 64, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E466 via .CRT$XCU and registers _$E464, with relocations naming ?g_XF_BOOM_VEH_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_XF_BOOM_VEH_SPRITES; no callback body is authored."}
// symbol    _$E1056

// ORIGINAL: 0x0044F8D0 _$E464 0x0044F8D0-0x0044F8E4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006823A0 selects init 0x0044F8A0-0x0044F8C4, registering fini 0x0044F8D0-0x0044F8E4; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007AB460; array count 64, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E466 via .CRT$XCU and registers _$E464, with relocations naming ?g_XF_BOOM_VEH_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_XF_BOOM_VEH_SPRITES; no callback body is authored."}
// symbol    _$E1054

// ORIGINAL: 0x0044F8F0 _$E471 0x0044F8F0-0x0044F906 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006823A4 selects init 0x0044F8F0-0x0044F906, registering fini 0x0044F910-0x0044F91A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00779200; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E471 via .CRT$XCU and registers _$E469, with relocations naming ?g_BATTLE_MIND_WORM_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_BATTLE_MIND_WORM_SPRITE; no callback body is authored."}
// symbol    _$E1061

// ORIGINAL: 0x0044F910 _$E469 0x0044F910-0x0044F91A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006823A4 selects init 0x0044F8F0-0x0044F906, registering fini 0x0044F910-0x0044F91A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00779200; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E471 via .CRT$XCU and registers _$E469, with relocations naming ?g_BATTLE_MIND_WORM_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_BATTLE_MIND_WORM_SPRITE; no callback body is authored."}
// symbol    _$E1059

// ORIGINAL: 0x0044F920 _$E476 0x0044F920-0x0044F936 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006823A8 selects init 0x0044F920-0x0044F936, registering fini 0x0044F940-0x0044F94A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0076DC30; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E476 via .CRT$XCU and registers _$E474, with relocations naming ?g_BATTLE_ISLE_DEEP_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_BATTLE_ISLE_DEEP_SPRITE; no callback body is authored."}
// symbol    _$E1066

// ORIGINAL: 0x0044F940 _$E474 0x0044F940-0x0044F94A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006823A8 selects init 0x0044F920-0x0044F936, registering fini 0x0044F940-0x0044F94A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0076DC30; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E476 via .CRT$XCU and registers _$E474, with relocations naming ?g_BATTLE_ISLE_DEEP_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_BATTLE_ISLE_DEEP_SPRITE; no callback body is authored."}
// symbol    _$E1064

// ORIGINAL: 0x0044F950 _$E481 0x0044F950-0x0044F966 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006823AC selects init 0x0044F950-0x0044F966, registering fini 0x0044F970-0x0044F97A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078A4A0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E481 via .CRT$XCU and registers _$E479, with relocations naming ?g_BATTLE_LOCUSTS_CHIRON_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_BATTLE_LOCUSTS_CHIRON_SPRITE; no callback body is authored."}
// symbol    _$E1071

// ORIGINAL: 0x0044F970 _$E479 0x0044F970-0x0044F97A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006823AC selects init 0x0044F950-0x0044F966, registering fini 0x0044F970-0x0044F97A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078A4A0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E481 via .CRT$XCU and registers _$E479, with relocations naming ?g_BATTLE_LOCUSTS_CHIRON_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_BATTLE_LOCUSTS_CHIRON_SPRITE; no callback body is authored."}
// symbol    _$E1069

// ORIGINAL: 0x0044F980 _$E486 0x0044F980-0x0044F996 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006823B0 selects init 0x0044F980-0x0044F996, registering fini 0x0044F9A0-0x0044F9AA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00787E70; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E486 via .CRT$XCU and registers _$E484, with relocations naming ?g_BATTLE_FUNGAL_TOWER_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_BATTLE_FUNGAL_TOWER_SPRITE; no callback body is authored."}
// symbol    _$E1076

// ORIGINAL: 0x0044F9A0 _$E484 0x0044F9A0-0x0044F9AA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006823B0 selects init 0x0044F980-0x0044F996, registering fini 0x0044F9A0-0x0044F9AA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00787E70; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E486 via .CRT$XCU and registers _$E484, with relocations naming ?g_BATTLE_FUNGAL_TOWER_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_BATTLE_FUNGAL_TOWER_SPRITE; no callback body is authored."}
// symbol    _$E1074

// ORIGINAL: 0x0044F9B0 _$E491 0x0044F9B0-0x0044F9C6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006823B4 selects init 0x0044F9B0-0x0044F9C6, registering fini 0x0044F9D0-0x0044F9DA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007AC000; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E491 via .CRT$XCU and registers _$E489, with relocations naming ?g_BATTLE_SPORE_LAUNCHER_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_BATTLE_SPORE_LAUNCHER_SPRITE; no callback body is authored."}
// symbol    _$E1081

// ORIGINAL: 0x0044F9D0 _$E489 0x0044F9D0-0x0044F9DA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006823B4 selects init 0x0044F9B0-0x0044F9C6, registering fini 0x0044F9D0-0x0044F9DA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007AC000; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E491 via .CRT$XCU and registers _$E489, with relocations naming ?g_BATTLE_SPORE_LAUNCHER_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_BATTLE_SPORE_LAUNCHER_SPRITE; no callback body is authored."}
// symbol    _$E1079

// ORIGINAL: 0x0044F9E0 _$E496 0x0044F9E0-0x0044F9F6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006823B8 selects init 0x0044F9E0-0x0044F9F6, registering fini 0x0044FA00-0x0044FA0A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00779570; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E496 via .CRT$XCU and registers _$E494, with relocations naming ?g_BATTLE_SEALURK_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_BATTLE_SEALURK_SPRITE; no callback body is authored."}
// symbol    _$E1086

// ORIGINAL: 0x0044FA00 _$E494 0x0044FA00-0x0044FA0A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006823B8 selects init 0x0044F9E0-0x0044F9F6, registering fini 0x0044FA00-0x0044FA0A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00779570; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E496 via .CRT$XCU and registers _$E494, with relocations naming ?g_BATTLE_SEALURK_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_BATTLE_SEALURK_SPRITE; no callback body is authored."}
// symbol    _$E1084

// ORIGINAL: 0x0044FA10 _$E501 0x0044FA10-0x0044FA34 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006823BC selects init 0x0044FA10-0x0044FA34, registering fini 0x0044FA40-0x0044FA54; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00759E28; array count 89, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E501 via .CRT$XCU and registers _$E499, with relocations naming ?g_TECH_ICON_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_TECH_ICON_SPRITES; no callback body is authored."}
// symbol    _$E1091

// ORIGINAL: 0x0044FA40 _$E499 0x0044FA40-0x0044FA54 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006823BC selects init 0x0044FA10-0x0044FA34, registering fini 0x0044FA40-0x0044FA54; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00759E28; array count 89, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E501 via .CRT$XCU and registers _$E499, with relocations naming ?g_TECH_ICON_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_TECH_ICON_SPRITES; no callback body is authored."}
// symbol    _$E1089

// ORIGINAL: 0x0044FA60 _$E506 0x0044FA60-0x0044FA84 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006823C0 selects init 0x0044FA60-0x0044FA84, registering fini 0x0044FA90-0x0044FAA4; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00787200; array count 70, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E506 via .CRT$XCU and registers _$E504, with relocations naming ?g_FACILITY_ICON_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_FACILITY_ICON_SPRITES; no callback body is authored."}
// symbol    _$E1096

// ORIGINAL: 0x0044FA90 _$E504 0x0044FA90-0x0044FAA4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006823C0 selects init 0x0044FA60-0x0044FA84, registering fini 0x0044FA90-0x0044FAA4; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00787200; array count 70, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E506 via .CRT$XCU and registers _$E504, with relocations naming ?g_FACILITY_ICON_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_FACILITY_ICON_SPRITES; no callback body is authored."}
// symbol    _$E1094

// ORIGINAL: 0x0044FAB0 _$E511 0x0044FAB0-0x0044FAD4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006823C4 selects init 0x0044FAB0-0x0044FAD4, registering fini 0x0044FAE0-0x0044FAF4; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00759320; array count 64, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E511 via .CRT$XCU and registers _$E509, with relocations naming ?g_SECRET_PROJECT_ICON_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_SECRET_PROJECT_ICON_SPRITES; no callback body is authored."}
// symbol    _$E1101

// ORIGINAL: 0x0044FAE0 _$E509 0x0044FAE0-0x0044FAF4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006823C4 selects init 0x0044FAB0-0x0044FAD4, registering fini 0x0044FAE0-0x0044FAF4; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00759320; array count 64, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E511 via .CRT$XCU and registers _$E509, with relocations naming ?g_SECRET_PROJECT_ICON_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_SECRET_PROJECT_ICON_SPRITES; no callback body is authored."}
// symbol    _$E1099

// ORIGINAL: 0x0044FB00 _$E516 0x0044FB00-0x0044FB24 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006823C8 selects init 0x0044FB00-0x0044FB24, registering fini 0x0044FB30-0x0044FB44; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00788038; array count 3, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E516 via .CRT$XCU and registers _$E514, with relocations naming ?g_IFACE_MP_COMBO_ARROW_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_IFACE_MP_COMBO_ARROW_SPRITES; no callback body is authored."}
// symbol    _$E1106

// ORIGINAL: 0x0044FB30 _$E514 0x0044FB30-0x0044FB44 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006823C8 selects init 0x0044FB00-0x0044FB24, registering fini 0x0044FB30-0x0044FB44; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00788038; array count 3, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E516 via .CRT$XCU and registers _$E514, with relocations naming ?g_IFACE_MP_COMBO_ARROW_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_IFACE_MP_COMBO_ARROW_SPRITES; no callback body is authored."}
// symbol    _$E1104

// ORIGINAL: 0x0044FB50 _$E521 0x0044FB50-0x0044FB74 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006823CC selects init 0x0044FB50-0x0044FB74, registering fini 0x0044FB80-0x0044FB94; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00791D88; array count 12, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E521 via .CRT$XCU and registers _$E519, with relocations naming ?g_SCROLL_BAR_ARROW_ICON_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_SCROLL_BAR_ARROW_ICON_SPRITES; no callback body is authored."}
// symbol    _$E1111

// ORIGINAL: 0x0044FB80 _$E519 0x0044FB80-0x0044FB94 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006823CC selects init 0x0044FB50-0x0044FB74, registering fini 0x0044FB80-0x0044FB94; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00791D88; array count 12, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E521 via .CRT$XCU and registers _$E519, with relocations naming ?g_SCROLL_BAR_ARROW_ICON_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_SCROLL_BAR_ARROW_ICON_SPRITES; no callback body is authored."}
// symbol    _$E1109

// ORIGINAL: 0x0044FBA0 _$E526 0x0044FBA0-0x0044FBC4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006823D0 selects init 0x0044FBA0-0x0044FBC4, registering fini 0x0044FBD0-0x0044FBE4; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078DE30; array count 12, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E526 via .CRT$XCU and registers _$E524, with relocations naming ?g_SCROLL_BAR_SMALL_ARROW_ICON_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_SCROLL_BAR_SMALL_ARROW_ICON_SPRITES; no callback body is authored."}
// symbol    _$E1116

// ORIGINAL: 0x0044FBD0 _$E524 0x0044FBD0-0x0044FBE4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006823D0 selects init 0x0044FBA0-0x0044FBC4, registering fini 0x0044FBD0-0x0044FBE4; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078DE30; array count 12, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E526 via .CRT$XCU and registers _$E524, with relocations naming ?g_SCROLL_BAR_SMALL_ARROW_ICON_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_SCROLL_BAR_SMALL_ARROW_ICON_SPRITES; no callback body is authored."}
// symbol    _$E1114

// ORIGINAL: 0x0044FBF0 _$E531 0x0044FBF0-0x0044FC06 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006823D4 selects init 0x0044FBF0-0x0044FC06, registering fini 0x0044FC10-0x0044FC1A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0079A5E8; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E531 via .CRT$XCU and registers _$E529, with relocations naming ?g_SCROLL_BAR_FILLER_ICON_SPRITES@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_SCROLL_BAR_FILLER_ICON_SPRITES; no callback body is authored."}
// symbol    _$E1121

// ORIGINAL: 0x0044FC10 _$E529 0x0044FC10-0x0044FC1A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006823D4 selects init 0x0044FBF0-0x0044FC06, registering fini 0x0044FC10-0x0044FC1A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0079A5E8; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E531 via .CRT$XCU and registers _$E529, with relocations naming ?g_SCROLL_BAR_FILLER_ICON_SPRITES@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_SCROLL_BAR_FILLER_ICON_SPRITES; no callback body is authored."}
// symbol    _$E1119

// ORIGINAL: 0x0044FC20 _$E536 0x0044FC20-0x0044FC36 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006823D8 selects init 0x0044FC20-0x0044FC36, registering fini 0x0044FC40-0x0044FC4A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007796B0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E536 via .CRT$XCU and registers _$E534, with relocations naming ?g_SCROLL_BAR_SMALL_FILLER_ICON_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_SCROLL_BAR_SMALL_FILLER_ICON_SPRITE; no callback body is authored."}
// symbol    _$E1126

// ORIGINAL: 0x0044FC40 _$E534 0x0044FC40-0x0044FC4A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006823D8 selects init 0x0044FC20-0x0044FC36, registering fini 0x0044FC40-0x0044FC4A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007796B0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E536 via .CRT$XCU and registers _$E534, with relocations naming ?g_SCROLL_BAR_SMALL_FILLER_ICON_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_SCROLL_BAR_SMALL_FILLER_ICON_SPRITE; no callback body is authored."}
// symbol    _$E1124

// ORIGINAL: 0x0044FC50 _$E541 0x0044FC50-0x0044FC74 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006823DC selects init 0x0044FC50-0x0044FC74, registering fini 0x0044FC80-0x0044FC94; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007AC040; array count 2, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E541 via .CRT$XCU and registers _$E539, with relocations naming ?g_IFACE_LOCK_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_IFACE_LOCK_SPRITES; no callback body is authored."}
// symbol    _$E1131

// ORIGINAL: 0x0044FC80 _$E539 0x0044FC80-0x0044FC94 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006823DC selects init 0x0044FC50-0x0044FC74, registering fini 0x0044FC80-0x0044FC94; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007AC040; array count 2, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E541 via .CRT$XCU and registers _$E539, with relocations naming ?g_IFACE_LOCK_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_IFACE_LOCK_SPRITES; no callback body is authored."}
// symbol    _$E1129

// ORIGINAL: 0x0044FCA0 _$E546 0x0044FCA0-0x0044FCC4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006823E0 selects init 0x0044FCA0-0x0044FCC4, registering fini 0x0044FCD0-0x0044FCE4; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007A7940; array count 8, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E546 via .CRT$XCU and registers _$E544, with relocations naming ?g_UNUSED_SPRITES_VAR01@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITES_VAR01; no callback body is authored."}
// symbol    _$E1136

// ORIGINAL: 0x0044FCD0 _$E544 0x0044FCD0-0x0044FCE4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006823E0 selects init 0x0044FCA0-0x0044FCC4, registering fini 0x0044FCD0-0x0044FCE4; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007A7940; array count 8, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E546 via .CRT$XCU and registers _$E544, with relocations naming ?g_UNUSED_SPRITES_VAR01@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITES_VAR01; no callback body is authored."}
// symbol    _$E1134

// ORIGINAL: 0x0044FCF0 _$E551 0x0044FCF0-0x0044FD06 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006823E4 selects init 0x0044FCF0-0x0044FD06, registering fini 0x0044FD10-0x0044FD1A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078DD50; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E551 via .CRT$XCU and registers _$E549, with relocations naming ?g_IFACE_GENERAL_WINDOWS_TOP_LEFT_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_IFACE_GENERAL_WINDOWS_TOP_LEFT_SPRITE; no callback body is authored."}
// symbol    _$E1141

// ORIGINAL: 0x0044FD10 _$E549 0x0044FD10-0x0044FD1A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006823E4 selects init 0x0044FCF0-0x0044FD06, registering fini 0x0044FD10-0x0044FD1A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078DD50; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E551 via .CRT$XCU and registers _$E549, with relocations naming ?g_IFACE_GENERAL_WINDOWS_TOP_LEFT_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_IFACE_GENERAL_WINDOWS_TOP_LEFT_SPRITE; no callback body is authored."}
// symbol    _$E1139

// ORIGINAL: 0x0044FD20 _$E556 0x0044FD20-0x0044FD36 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006823E8 selects init 0x0044FD20-0x0044FD36, registering fini 0x0044FD40-0x0044FD4A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00789BC8; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E556 via .CRT$XCU and registers _$E554, with relocations naming ?g_IFACE_GENERAL_WINDOWS_TOP_RIGHT_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_IFACE_GENERAL_WINDOWS_TOP_RIGHT_SPRITE; no callback body is authored."}
// symbol    _$E1146

// ORIGINAL: 0x0044FD40 _$E554 0x0044FD40-0x0044FD4A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006823E8 selects init 0x0044FD20-0x0044FD36, registering fini 0x0044FD40-0x0044FD4A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00789BC8; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E556 via .CRT$XCU and registers _$E554, with relocations naming ?g_IFACE_GENERAL_WINDOWS_TOP_RIGHT_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_IFACE_GENERAL_WINDOWS_TOP_RIGHT_SPRITE; no callback body is authored."}
// symbol    _$E1144

// ORIGINAL: 0x0044FD50 _$E561 0x0044FD50-0x0044FD66 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006823EC selects init 0x0044FD50-0x0044FD66, registering fini 0x0044FD70-0x0044FD7A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00776580; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E561 via .CRT$XCU and registers _$E559, with relocations naming ?g_IFACE_GENERAL_WINDOWS_BOT_LEFT_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_IFACE_GENERAL_WINDOWS_BOT_LEFT_SPRITE; no callback body is authored."}
// symbol    _$E1151

// ORIGINAL: 0x0044FD70 _$E559 0x0044FD70-0x0044FD7A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006823EC selects init 0x0044FD50-0x0044FD66, registering fini 0x0044FD70-0x0044FD7A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00776580; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E561 via .CRT$XCU and registers _$E559, with relocations naming ?g_IFACE_GENERAL_WINDOWS_BOT_LEFT_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_IFACE_GENERAL_WINDOWS_BOT_LEFT_SPRITE; no callback body is authored."}
// symbol    _$E1149

// ORIGINAL: 0x0044FD80 _$E566 0x0044FD80-0x0044FD96 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006823F0 selects init 0x0044FD80-0x0044FD96, registering fini 0x0044FDA0-0x0044FDAA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007ABFD0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E566 via .CRT$XCU and registers _$E564, with relocations naming ?g_IFACE_GENERAL_WINDOWS_BOT_RIGHT_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_IFACE_GENERAL_WINDOWS_BOT_RIGHT_SPRITE; no callback body is authored."}
// symbol    _$E1156

// ORIGINAL: 0x0044FDA0 _$E564 0x0044FDA0-0x0044FDAA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006823F0 selects init 0x0044FD80-0x0044FD96, registering fini 0x0044FDA0-0x0044FDAA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007ABFD0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E566 via .CRT$XCU and registers _$E564, with relocations naming ?g_IFACE_GENERAL_WINDOWS_BOT_RIGHT_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_IFACE_GENERAL_WINDOWS_BOT_RIGHT_SPRITE; no callback body is authored."}
// symbol    _$E1154

// ORIGINAL: 0x0044FDB0 _$E571 0x0044FDB0-0x0044FDC6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006823F4 selects init 0x0044FDB0-0x0044FDC6, registering fini 0x0044FDD0-0x0044FDDA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00787F88; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E571 via .CRT$XCU and registers _$E569, with relocations naming ?g_IFACE_GENERAL_WINDOWS_MID_LEFT_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_IFACE_GENERAL_WINDOWS_MID_LEFT_SPRITE; no callback body is authored."}
// symbol    _$E1161

// ORIGINAL: 0x0044FDD0 _$E569 0x0044FDD0-0x0044FDDA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006823F4 selects init 0x0044FDB0-0x0044FDC6, registering fini 0x0044FDD0-0x0044FDDA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00787F88; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E571 via .CRT$XCU and registers _$E569, with relocations naming ?g_IFACE_GENERAL_WINDOWS_MID_LEFT_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_IFACE_GENERAL_WINDOWS_MID_LEFT_SPRITE; no callback body is authored."}
// symbol    _$E1159

// ORIGINAL: 0x0044FDE0 _$E576 0x0044FDE0-0x0044FDF6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006823F8 selects init 0x0044FDE0-0x0044FDF6, registering fini 0x0044FE00-0x0044FE0A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078A2D0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E576 via .CRT$XCU and registers _$E574, with relocations naming ?g_IFACE_GENERAL_WINDOWS_MID_RIGHT_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_IFACE_GENERAL_WINDOWS_MID_RIGHT_SPRITE; no callback body is authored."}
// symbol    _$E1166

// ORIGINAL: 0x0044FE00 _$E574 0x0044FE00-0x0044FE0A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006823F8 selects init 0x0044FDE0-0x0044FDF6, registering fini 0x0044FE00-0x0044FE0A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078A2D0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E576 via .CRT$XCU and registers _$E574, with relocations naming ?g_IFACE_GENERAL_WINDOWS_MID_RIGHT_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_IFACE_GENERAL_WINDOWS_MID_RIGHT_SPRITE; no callback body is authored."}
// symbol    _$E1164

// ORIGINAL: 0x0044FE10 _$E581 0x0044FE10-0x0044FE26 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006823FC selects init 0x0044FE10-0x0044FE26, registering fini 0x0044FE30-0x0044FE3A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078E070; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E581 via .CRT$XCU and registers _$E579, with relocations naming ?g_IFACE_GENERAL_WINDOWS_TOP_MID_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_IFACE_GENERAL_WINDOWS_TOP_MID_SPRITE; no callback body is authored."}
// symbol    _$E1171

// ORIGINAL: 0x0044FE30 _$E579 0x0044FE30-0x0044FE3A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006823FC selects init 0x0044FE10-0x0044FE26, registering fini 0x0044FE30-0x0044FE3A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078E070; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E581 via .CRT$XCU and registers _$E579, with relocations naming ?g_IFACE_GENERAL_WINDOWS_TOP_MID_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_IFACE_GENERAL_WINDOWS_TOP_MID_SPRITE; no callback body is authored."}
// symbol    _$E1169

// ORIGINAL: 0x0044FE40 _$E586 0x0044FE40-0x0044FE56 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682400 selects init 0x0044FE40-0x0044FE56, registering fini 0x0044FE60-0x0044FE6A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078A550; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E586 via .CRT$XCU and registers _$E584, with relocations naming ?g_IFACE_GENERAL_WINDOWS_BOT_MID_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_IFACE_GENERAL_WINDOWS_BOT_MID_SPRITE; no callback body is authored."}
// symbol    _$E1176

// ORIGINAL: 0x0044FE60 _$E584 0x0044FE60-0x0044FE6A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682400 selects init 0x0044FE40-0x0044FE56, registering fini 0x0044FE60-0x0044FE6A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078A550; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E586 via .CRT$XCU and registers _$E584, with relocations naming ?g_IFACE_GENERAL_WINDOWS_BOT_MID_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_IFACE_GENERAL_WINDOWS_BOT_MID_SPRITE; no callback body is authored."}
// symbol    _$E1174

// ORIGINAL: 0x0044FE70 _$E591 0x0044FE70-0x0044FE86 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682404 selects init 0x0044FE70-0x0044FE86, registering fini 0x0044FE90-0x0044FE9A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00789BF8; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E591 via .CRT$XCU and registers _$E589, with relocations naming ?g_IFACE_GENERAL_WINDOWS_NONCAP_MID_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_IFACE_GENERAL_WINDOWS_NONCAP_MID_SPRITE; no callback body is authored."}
// symbol    _$E1181

// ORIGINAL: 0x0044FE90 _$E589 0x0044FE90-0x0044FE9A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682404 selects init 0x0044FE70-0x0044FE86, registering fini 0x0044FE90-0x0044FE9A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00789BF8; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E591 via .CRT$XCU and registers _$E589, with relocations naming ?g_IFACE_GENERAL_WINDOWS_NONCAP_MID_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_IFACE_GENERAL_WINDOWS_NONCAP_MID_SPRITE; no callback body is authored."}
// symbol    _$E1179

// ORIGINAL: 0x0044FEA0 _$E596 0x0044FEA0-0x0044FEB6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682408 selects init 0x0044FEA0-0x0044FEB6, registering fini 0x0044FEC0-0x0044FECA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0075B150; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E596 via .CRT$XCU and registers _$E594, with relocations naming ?g_IFACE_GENERAL_WINDOWS_NONCAP_LEFT_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_IFACE_GENERAL_WINDOWS_NONCAP_LEFT_SPRITE; no callback body is authored."}
// symbol    _$E1186

// ORIGINAL: 0x0044FEC0 _$E594 0x0044FEC0-0x0044FECA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682408 selects init 0x0044FEA0-0x0044FEB6, registering fini 0x0044FEC0-0x0044FECA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0075B150; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E596 via .CRT$XCU and registers _$E594, with relocations naming ?g_IFACE_GENERAL_WINDOWS_NONCAP_LEFT_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_IFACE_GENERAL_WINDOWS_NONCAP_LEFT_SPRITE; no callback body is authored."}
// symbol    _$E1184

// ORIGINAL: 0x0044FED0 _$E601 0x0044FED0-0x0044FEE6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068240C selects init 0x0044FED0-0x0044FEE6, registering fini 0x0044FEF0-0x0044FEFA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007AD180; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E601 via .CRT$XCU and registers _$E599, with relocations naming ?g_IFACE_GENERAL_WINDOWS_NONCAP_RIGHT_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_IFACE_GENERAL_WINDOWS_NONCAP_RIGHT_SPRITE; no callback body is authored."}
// symbol    _$E1191

// ORIGINAL: 0x0044FEF0 _$E599 0x0044FEF0-0x0044FEFA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068240C selects init 0x0044FED0-0x0044FEE6, registering fini 0x0044FEF0-0x0044FEFA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007AD180; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E601 via .CRT$XCU and registers _$E599, with relocations naming ?g_IFACE_GENERAL_WINDOWS_NONCAP_RIGHT_SPRITE@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_IFACE_GENERAL_WINDOWS_NONCAP_RIGHT_SPRITE; no callback body is authored."}
// symbol    _$E1189

// ORIGINAL: 0x0044FF00 _$E606 0x0044FF00-0x0044FF16 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682410 selects init 0x0044FF00-0x0044FF16, registering fini 0x0044FF20-0x0044FF2A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007880D0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E606 via .CRT$XCU and registers _$E604, with relocations naming ?g_UNUSED_SPRITE_VAR23@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR23; no callback body is authored."}
// symbol    _$E1196

// ORIGINAL: 0x0044FF20 _$E604 0x0044FF20-0x0044FF2A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682410 selects init 0x0044FF00-0x0044FF16, registering fini 0x0044FF20-0x0044FF2A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007880D0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E606 via .CRT$XCU and registers _$E604, with relocations naming ?g_UNUSED_SPRITE_VAR23@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR23; no callback body is authored."}
// symbol    _$E1194

// ORIGINAL: 0x0044FF30 _$E611 0x0044FF30-0x0044FF46 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682414 selects init 0x0044FF30-0x0044FF46, registering fini 0x0044FF50-0x0044FF5A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0079A5B8; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E611 via .CRT$XCU and registers _$E609, with relocations naming ?g_UNUSED_SPRITE_VAR24@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR24; no callback body is authored."}
// symbol    _$E1201

// ORIGINAL: 0x0044FF50 _$E609 0x0044FF50-0x0044FF5A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682414 selects init 0x0044FF30-0x0044FF46, registering fini 0x0044FF50-0x0044FF5A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0079A5B8; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E611 via .CRT$XCU and registers _$E609, with relocations naming ?g_UNUSED_SPRITE_VAR24@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR24; no callback body is authored."}
// symbol    _$E1199

// ORIGINAL: 0x0044FF60 _$E616 0x0044FF60-0x0044FF76 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682418 selects init 0x0044FF60-0x0044FF76, registering fini 0x0044FF80-0x0044FF8A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007797C8; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E616 via .CRT$XCU and registers _$E614, with relocations naming ?g_UNUSED_SPRITE_VAR25@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR25; no callback body is authored."}
// symbol    _$E1206

// ORIGINAL: 0x0044FF80 _$E614 0x0044FF80-0x0044FF8A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682418 selects init 0x0044FF60-0x0044FF76, registering fini 0x0044FF80-0x0044FF8A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007797C8; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E616 via .CRT$XCU and registers _$E614, with relocations naming ?g_UNUSED_SPRITE_VAR25@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR25; no callback body is authored."}
// symbol    _$E1204

// ORIGINAL: 0x0044FF90 _$E621 0x0044FF90-0x0044FFA6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068241C selects init 0x0044FF90-0x0044FFA6, registering fini 0x0044FFB0-0x0044FFBA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00792638; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E621 via .CRT$XCU and registers _$E619, with relocations naming ?g_UNUSED_SPRITE_VAR26@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR26; no callback body is authored."}
// symbol    _$E1211

// ORIGINAL: 0x0044FFB0 _$E619 0x0044FFB0-0x0044FFBA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068241C selects init 0x0044FF90-0x0044FFA6, registering fini 0x0044FFB0-0x0044FFBA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00792638; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E621 via .CRT$XCU and registers _$E619, with relocations naming ?g_UNUSED_SPRITE_VAR26@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR26; no callback body is authored."}
// symbol    _$E1209

// ORIGINAL: 0x0044FFC0 _$E626 0x0044FFC0-0x0044FFD6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682420 selects init 0x0044FFC0-0x0044FFD6, registering fini 0x0044FFE0-0x0044FFEA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0079A650; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E626 via .CRT$XCU and registers _$E624, with relocations naming ?g_UNUSED_SPRITE_VAR27@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR27; no callback body is authored."}
// symbol    _$E1216

// ORIGINAL: 0x0044FFE0 _$E624 0x0044FFE0-0x0044FFEA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682420 selects init 0x0044FFC0-0x0044FFD6, registering fini 0x0044FFE0-0x0044FFEA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0079A650; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E626 via .CRT$XCU and registers _$E624, with relocations naming ?g_UNUSED_SPRITE_VAR27@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR27; no callback body is authored."}
// symbol    _$E1214

// ORIGINAL: 0x0044FFF0 _$E631 0x0044FFF0-0x00450006 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682424 selects init 0x0044FFF0-0x00450006, registering fini 0x00450010-0x0045001A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00799708; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E631 via .CRT$XCU and registers _$E629, with relocations naming ?g_UNUSED_SPRITE_VAR28@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR28; no callback body is authored."}
// symbol    _$E1221

// ORIGINAL: 0x00450010 _$E629 0x00450010-0x0045001A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682424 selects init 0x0044FFF0-0x00450006, registering fini 0x00450010-0x0045001A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00799708; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E631 via .CRT$XCU and registers _$E629, with relocations naming ?g_UNUSED_SPRITE_VAR28@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR28; no callback body is authored."}
// symbol    _$E1219

// ORIGINAL: 0x00450020 _$E636 0x00450020-0x00450036 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682428 selects init 0x00450020-0x00450036, registering fini 0x00450040-0x0045004A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007ACFE0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E636 via .CRT$XCU and registers _$E634, with relocations naming ?g_UNUSED_SPRITE_VAR29@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR29; no callback body is authored."}
// symbol    _$E1226

// ORIGINAL: 0x00450040 _$E634 0x00450040-0x0045004A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682428 selects init 0x00450020-0x00450036, registering fini 0x00450040-0x0045004A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007ACFE0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E636 via .CRT$XCU and registers _$E634, with relocations naming ?g_UNUSED_SPRITE_VAR29@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR29; no callback body is authored."}
// symbol    _$E1224

// ORIGINAL: 0x00450050 _$E641 0x00450050-0x00450066 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068242C selects init 0x00450050-0x00450066, registering fini 0x00450070-0x0045007A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007A7910; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E641 via .CRT$XCU and registers _$E639, with relocations naming ?g_UNUSED_SPRITE_VAR30@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR30; no callback body is authored."}
// symbol    _$E1231

// ORIGINAL: 0x00450070 _$E639 0x00450070-0x0045007A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068242C selects init 0x00450050-0x00450066, registering fini 0x00450070-0x0045007A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007A7910; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E641 via .CRT$XCU and registers _$E639, with relocations naming ?g_UNUSED_SPRITE_VAR30@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR30; no callback body is authored."}
// symbol    _$E1229

// ORIGINAL: 0x00450080 _$E646 0x00450080-0x00450096 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682430 selects init 0x00450080-0x00450096, registering fini 0x004500A0-0x004500AA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00779240; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E646 via .CRT$XCU and registers _$E644, with relocations naming ?g_UNUSED_SPRITE_VAR31@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR31; no callback body is authored."}
// symbol    _$E1236

// ORIGINAL: 0x004500A0 _$E644 0x004500A0-0x004500AA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682430 selects init 0x00450080-0x00450096, registering fini 0x004500A0-0x004500AA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00779240; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E646 via .CRT$XCU and registers _$E644, with relocations naming ?g_UNUSED_SPRITE_VAR31@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR31; no callback body is authored."}
// symbol    _$E1234

// ORIGINAL: 0x004500B0 _$E651 0x004500B0-0x004500C6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682434 selects init 0x004500B0-0x004500C6, registering fini 0x004500D0-0x004500DA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007ACD00; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E651 via .CRT$XCU and registers _$E649, with relocations naming ?g_UNUSED_SPRITE_VAR32@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR32; no callback body is authored."}
// symbol    _$E1241

// ORIGINAL: 0x004500D0 _$E649 0x004500D0-0x004500DA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682434 selects init 0x004500B0-0x004500C6, registering fini 0x004500D0-0x004500DA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007ACD00; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E651 via .CRT$XCU and registers _$E649, with relocations naming ?g_UNUSED_SPRITE_VAR32@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR32; no callback body is authored."}
// symbol    _$E1239

// ORIGINAL: 0x004500E0 _$E656 0x004500E0-0x004500F6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682438 selects init 0x004500E0-0x004500F6, registering fini 0x00450100-0x0045010A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00776A20; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E656 via .CRT$XCU and registers _$E654, with relocations naming ?g_UNUSED_SPRITE_VAR33@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR33; no callback body is authored."}
// symbol    _$E1246

// ORIGINAL: 0x00450100 _$E654 0x00450100-0x0045010A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682438 selects init 0x004500E0-0x004500F6, registering fini 0x00450100-0x0045010A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00776A20; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E656 via .CRT$XCU and registers _$E654, with relocations naming ?g_UNUSED_SPRITE_VAR33@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR33; no callback body is authored."}
// symbol    _$E1244

// ORIGINAL: 0x00450110 _$E661 0x00450110-0x00450126 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068243C selects init 0x00450110-0x00450126, registering fini 0x00450130-0x0045013A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007769F0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E661 via .CRT$XCU and registers _$E659, with relocations naming ?g_UNUSED_SPRITE_VAR34@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR34; no callback body is authored."}
// symbol    _$E1251

// ORIGINAL: 0x00450130 _$E659 0x00450130-0x0045013A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068243C selects init 0x00450110-0x00450126, registering fini 0x00450130-0x0045013A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007769F0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E661 via .CRT$XCU and registers _$E659, with relocations naming ?g_UNUSED_SPRITE_VAR34@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR34; no callback body is authored."}
// symbol    _$E1249

// ORIGINAL: 0x00450140 _$E666 0x00450140-0x00450156 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682440 selects init 0x00450140-0x00450156, registering fini 0x00450160-0x0045016A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007796E0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E666 via .CRT$XCU and registers _$E664, with relocations naming ?g_UNUSED_SPRITE_VAR35@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR35; no callback body is authored."}
// symbol    _$E1256

// ORIGINAL: 0x00450160 _$E664 0x00450160-0x0045016A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682440 selects init 0x00450140-0x00450156, registering fini 0x00450160-0x0045016A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007796E0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E666 via .CRT$XCU and registers _$E664, with relocations naming ?g_UNUSED_SPRITE_VAR35@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR35; no callback body is authored."}
// symbol    _$E1254

// ORIGINAL: 0x00450170 _$E671 0x00450170-0x00450186 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682444 selects init 0x00450170-0x00450186, registering fini 0x00450190-0x0045019A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007AC1F0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E671 via .CRT$XCU and registers _$E669, with relocations naming ?g_UNUSED_SPRITE_VAR36@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR36; no callback body is authored."}
// symbol    _$E1261

// ORIGINAL: 0x00450190 _$E669 0x00450190-0x0045019A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682444 selects init 0x00450170-0x00450186, registering fini 0x00450190-0x0045019A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007AC1F0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E671 via .CRT$XCU and registers _$E669, with relocations naming ?g_UNUSED_SPRITE_VAR36@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR36; no callback body is authored."}
// symbol    _$E1259

// ORIGINAL: 0x004501A0 _$E676 0x004501A0-0x004501B6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682448 selects init 0x004501A0-0x004501B6, registering fini 0x004501C0-0x004501CA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00789A60; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E676 via .CRT$XCU and registers _$E674, with relocations naming ?g_UNUSED_SPRITE_VAR37@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR37; no callback body is authored."}
// symbol    _$E1266

// ORIGINAL: 0x004501C0 _$E674 0x004501C0-0x004501CA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682448 selects init 0x004501A0-0x004501B6, registering fini 0x004501C0-0x004501CA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00789A60; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E676 via .CRT$XCU and registers _$E674, with relocations naming ?g_UNUSED_SPRITE_VAR37@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR37; no callback body is authored."}
// symbol    _$E1264

// ORIGINAL: 0x004501D0 _$E681 0x004501D0-0x004501E6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068244C selects init 0x004501D0-0x004501E6, registering fini 0x004501F0-0x004501FA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078CC30; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E681 via .CRT$XCU and registers _$E679, with relocations naming ?g_UNUSED_SPRITE_VAR38@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR38; no callback body is authored."}
// symbol    _$E1271

// ORIGINAL: 0x004501F0 _$E679 0x004501F0-0x004501FA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068244C selects init 0x004501D0-0x004501E6, registering fini 0x004501F0-0x004501FA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078CC30; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E681 via .CRT$XCU and registers _$E679, with relocations naming ?g_UNUSED_SPRITE_VAR38@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR38; no callback body is authored."}
// symbol    _$E1269

// ORIGINAL: 0x00450200 _$E686 0x00450200-0x00450216 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682450 selects init 0x00450200-0x00450216, registering fini 0x00450220-0x0045022A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00787F58; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E686 via .CRT$XCU and registers _$E684, with relocations naming ?g_UNUSED_SPRITE_VAR39@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR39; no callback body is authored."}
// symbol    _$E1276

// ORIGINAL: 0x00450220 _$E684 0x00450220-0x0045022A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682450 selects init 0x00450200-0x00450216, registering fini 0x00450220-0x0045022A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00787F58; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E686 via .CRT$XCU and registers _$E684, with relocations naming ?g_UNUSED_SPRITE_VAR39@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR39; no callback body is authored."}
// symbol    _$E1274

// ORIGINAL: 0x00450230 _$E691 0x00450230-0x00450246 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682454 selects init 0x00450230-0x00450246, registering fini 0x00450250-0x0045025A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00798C00; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E691 via .CRT$XCU and registers _$E689, with relocations naming ?g_UNUSED_SPRITE_VAR40@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR40; no callback body is authored."}
// symbol    _$E1281

// ORIGINAL: 0x00450250 _$E689 0x00450250-0x0045025A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682454 selects init 0x00450230-0x00450246, registering fini 0x00450250-0x0045025A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00798C00; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E691 via .CRT$XCU and registers _$E689, with relocations naming ?g_UNUSED_SPRITE_VAR40@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR40; no callback body is authored."}
// symbol    _$E1279

// ORIGINAL: 0x00450260 _$E696 0x00450260-0x00450276 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682458 selects init 0x00450260-0x00450276, registering fini 0x00450280-0x0045028A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078A580; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E696 via .CRT$XCU and registers _$E694, with relocations naming ?g_UNUSED_SPRITE_VAR41@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR41; no callback body is authored."}
// symbol    _$E1286

// ORIGINAL: 0x00450280 _$E694 0x00450280-0x0045028A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682458 selects init 0x00450260-0x00450276, registering fini 0x00450280-0x0045028A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078A580; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E696 via .CRT$XCU and registers _$E694, with relocations naming ?g_UNUSED_SPRITE_VAR41@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR41; no callback body is authored."}
// symbol    _$E1284

// ORIGINAL: 0x00450290 _$E701 0x00450290-0x004502A6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068245C selects init 0x00450290-0x004502A6, registering fini 0x004502B0-0x004502BA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007AD0F0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E701 via .CRT$XCU and registers _$E699, with relocations naming ?g_UNUSED_SPRITE_VAR42@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR42; no callback body is authored."}
// symbol    _$E1291

// ORIGINAL: 0x004502B0 _$E699 0x004502B0-0x004502BA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068245C selects init 0x00450290-0x004502A6, registering fini 0x004502B0-0x004502BA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007AD0F0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E701 via .CRT$XCU and registers _$E699, with relocations naming ?g_UNUSED_SPRITE_VAR42@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR42; no callback body is authored."}
// symbol    _$E1289

// ORIGINAL: 0x004502C0 _$E706 0x004502C0-0x004502D6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682460 selects init 0x004502C0-0x004502D6, registering fini 0x004502E0-0x004502EA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007AD080; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E706 via .CRT$XCU and registers _$E704, with relocations naming ?g_UNUSED_SPRITE_VAR43@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR43; no callback body is authored."}
// symbol    _$E1296

// ORIGINAL: 0x004502E0 _$E704 0x004502E0-0x004502EA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682460 selects init 0x004502C0-0x004502D6, registering fini 0x004502E0-0x004502EA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007AD080; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E706 via .CRT$XCU and registers _$E704, with relocations naming ?g_UNUSED_SPRITE_VAR43@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR43; no callback body is authored."}
// symbol    _$E1294

// ORIGINAL: 0x004502F0 _$E711 0x004502F0-0x00450306 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682464 selects init 0x004502F0-0x00450306, registering fini 0x00450310-0x0045031A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00792608; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E711 via .CRT$XCU and registers _$E709, with relocations naming ?g_UNUSED_SPRITE_VAR44@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR44; no callback body is authored."}
// symbol    _$E1301

// ORIGINAL: 0x00450310 _$E709 0x00450310-0x0045031A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682464 selects init 0x004502F0-0x00450306, registering fini 0x00450310-0x0045031A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00792608; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E711 via .CRT$XCU and registers _$E709, with relocations naming ?g_UNUSED_SPRITE_VAR44@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR44; no callback body is authored."}
// symbol    _$E1299

// ORIGINAL: 0x00450320 _$E716 0x00450320-0x00450336 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682468 selects init 0x00450320-0x00450336, registering fini 0x00450340-0x0045034A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00787EA0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E716 via .CRT$XCU and registers _$E714, with relocations naming ?g_UNUSED_SPRITE_VAR45@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR45; no callback body is authored."}
// symbol    _$E1306

// ORIGINAL: 0x00450340 _$E714 0x00450340-0x0045034A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682468 selects init 0x00450320-0x00450336, registering fini 0x00450340-0x0045034A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00787EA0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E716 via .CRT$XCU and registers _$E714, with relocations naming ?g_UNUSED_SPRITE_VAR45@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR45; no callback body is authored."}
// symbol    _$E1304

// ORIGINAL: 0x00450350 _$E721 0x00450350-0x00450366 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068246C selects init 0x00450350-0x00450366, registering fini 0x00450370-0x0045037A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007ACCD0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E721 via .CRT$XCU and registers _$E719, with relocations naming ?g_UNUSED_SPRITE_VAR46@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR46; no callback body is authored."}
// symbol    _$E1311

// ORIGINAL: 0x00450370 _$E719 0x00450370-0x0045037A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068246C selects init 0x00450350-0x00450366, registering fini 0x00450370-0x0045037A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007ACCD0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E721 via .CRT$XCU and registers _$E719, with relocations naming ?g_UNUSED_SPRITE_VAR46@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR46; no callback body is authored."}
// symbol    _$E1309

// ORIGINAL: 0x00450380 _$E726 0x00450380-0x004503A4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682470 selects init 0x00450380-0x004503A4, registering fini 0x004503B0-0x004503C4; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0075AFD0; array count 3, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E726 via .CRT$XCU and registers _$E724, with relocations naming ?g_IFACE_TECH_TREE_ARROW_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_IFACE_TECH_TREE_ARROW_SPRITES; no callback body is authored."}
// symbol    _$E1316

// ORIGINAL: 0x004503B0 _$E724 0x004503B0-0x004503C4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682470 selects init 0x00450380-0x004503A4, registering fini 0x004503B0-0x004503C4; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0075AFD0; array count 3, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E726 via .CRT$XCU and registers _$E724, with relocations naming ?g_IFACE_TECH_TREE_ARROW_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_IFACE_TECH_TREE_ARROW_SPRITES; no callback body is authored."}
// symbol    _$E1314

// ORIGINAL: 0x004503D0 _$E731 0x004503D0-0x004503E6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682474 selects init 0x004503D0-0x004503E6, registering fini 0x004503F0-0x004503FA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00779740; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E731 via .CRT$XCU and registers _$E729, with relocations naming ?g_UNUSED_SPRITE_VAR47@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR47; no callback body is authored."}
// symbol    _$E1321

// ORIGINAL: 0x004503F0 _$E729 0x004503F0-0x004503FA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682474 selects init 0x004503D0-0x004503E6, registering fini 0x004503F0-0x004503FA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00779740; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E731 via .CRT$XCU and registers _$E729, with relocations naming ?g_UNUSED_SPRITE_VAR47@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR47; no callback body is authored."}
// symbol    _$E1319

// ORIGINAL: 0x00450400 _$E736 0x00450400-0x00450416 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682478 selects init 0x00450400-0x00450416, registering fini 0x00450420-0x0045042A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078A4D0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E736 via .CRT$XCU and registers _$E734, with relocations naming ?g_UNUSED_SPRITE_VAR48@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR48; no callback body is authored."}
// symbol    _$E1326

// ORIGINAL: 0x00450420 _$E734 0x00450420-0x0045042A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682478 selects init 0x00450400-0x00450416, registering fini 0x00450420-0x0045042A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078A4D0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E736 via .CRT$XCU and registers _$E734, with relocations naming ?g_UNUSED_SPRITE_VAR48@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR48; no callback body is authored."}
// symbol    _$E1324

// ORIGINAL: 0x00450430 _$E741 0x00450430-0x00450446 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068247C selects init 0x00450430-0x00450446, registering fini 0x00450450-0x0045045A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007AD140; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E741 via .CRT$XCU and registers _$E739, with relocations naming ?g_UNUSED_SPRITE_VAR49@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR49; no callback body is authored."}
// symbol    _$E1331

// ORIGINAL: 0x00450450 _$E739 0x00450450-0x0045045A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068247C selects init 0x00450430-0x00450446, registering fini 0x00450450-0x0045045A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007AD140; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E741 via .CRT$XCU and registers _$E739, with relocations naming ?g_UNUSED_SPRITE_VAR49@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR49; no callback body is authored."}
// symbol    _$E1329

// ORIGINAL: 0x00450460 _$E746 0x00450460-0x00450476 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682480 selects init 0x00450460-0x00450476, registering fini 0x00450480-0x0045048A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007793C0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E746 via .CRT$XCU and registers _$E744, with relocations naming ?g_UNUSED_SPRITE_VAR50@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR50; no callback body is authored."}
// symbol    _$E1336

// ORIGINAL: 0x00450480 _$E744 0x00450480-0x0045048A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682480 selects init 0x00450460-0x00450476, registering fini 0x00450480-0x0045048A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007793C0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E746 via .CRT$XCU and registers _$E744, with relocations naming ?g_UNUSED_SPRITE_VAR50@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR50; no callback body is authored."}
// symbol    _$E1334

// ORIGINAL: 0x00450490 _$E751 0x00450490-0x004504A6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682484 selects init 0x00450490-0x004504A6, registering fini 0x004504B0-0x004504BA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00789B98; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E751 via .CRT$XCU and registers _$E749, with relocations naming ?g_UNUSED_SPRITE_VAR51@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR51; no callback body is authored."}
// symbol    _$E1341

// ORIGINAL: 0x004504B0 _$E749 0x004504B0-0x004504BA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682484 selects init 0x00450490-0x004504A6, registering fini 0x004504B0-0x004504BA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00789B98; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E751 via .CRT$XCU and registers _$E749, with relocations naming ?g_UNUSED_SPRITE_VAR51@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR51; no callback body is authored."}
// symbol    _$E1339

// ORIGINAL: 0x004504C0 _$E756 0x004504C0-0x004504D6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682488 selects init 0x004504C0-0x004504D6, registering fini 0x004504E0-0x004504EA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007766F8; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E756 via .CRT$XCU and registers _$E754, with relocations naming ?g_UNUSED_SPRITE_VAR52@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR52; no callback body is authored."}
// symbol    _$E1346

// ORIGINAL: 0x004504E0 _$E754 0x004504E0-0x004504EA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682488 selects init 0x004504C0-0x004504D6, registering fini 0x004504E0-0x004504EA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007766F8; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E756 via .CRT$XCU and registers _$E754, with relocations naming ?g_UNUSED_SPRITE_VAR52@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR52; no callback body is authored."}
// symbol    _$E1344

// ORIGINAL: 0x004504F0 _$E761 0x004504F0-0x00450506 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068248C selects init 0x004504F0-0x00450506, registering fini 0x00450510-0x0045051A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00798C70; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E761 via .CRT$XCU and registers _$E759, with relocations naming ?g_UNUSED_SPRITE_VAR53@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR53; no callback body is authored."}
// symbol    _$E1351

// ORIGINAL: 0x00450510 _$E759 0x00450510-0x0045051A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068248C selects init 0x004504F0-0x00450506, registering fini 0x00450510-0x0045051A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00798C70; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E761 via .CRT$XCU and registers _$E759, with relocations naming ?g_UNUSED_SPRITE_VAR53@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR53; no callback body is authored."}
// symbol    _$E1349

// ORIGINAL: 0x00450520 _$E766 0x00450520-0x00450536 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682490 selects init 0x00450520-0x00450536, registering fini 0x00450540-0x0045054A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0076EBA0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E766 via .CRT$XCU and registers _$E764, with relocations naming ?g_UNUSED_SPRITE_VAR54@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR54; no callback body is authored."}
// symbol    _$E1356

// ORIGINAL: 0x00450540 _$E764 0x00450540-0x0045054A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682490 selects init 0x00450520-0x00450536, registering fini 0x00450540-0x0045054A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0076EBA0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E766 via .CRT$XCU and registers _$E764, with relocations naming ?g_UNUSED_SPRITE_VAR54@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR54; no callback body is authored."}
// symbol    _$E1354

// ORIGINAL: 0x00450550 _$E771 0x00450550-0x00450566 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682494 selects init 0x00450550-0x00450566, registering fini 0x00450570-0x0045057A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007592E0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E771 via .CRT$XCU and registers _$E769, with relocations naming ?g_UNUSED_SPRITE_VAR55@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR55; no callback body is authored."}
// symbol    _$E1361

// ORIGINAL: 0x00450570 _$E769 0x00450570-0x0045057A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682494 selects init 0x00450550-0x00450566, registering fini 0x00450570-0x0045057A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007592E0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E771 via .CRT$XCU and registers _$E769, with relocations naming ?g_UNUSED_SPRITE_VAR55@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR55; no callback body is authored."}
// symbol    _$E1359

// ORIGINAL: 0x00450580 _$E776 0x00450580-0x00450596 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682498 selects init 0x00450580-0x00450596, registering fini 0x004505A0-0x004505AA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007795C0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E776 via .CRT$XCU and registers _$E774, with relocations naming ?g_UNUSED_SPRITE_VAR56@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR56; no callback body is authored."}
// symbol    _$E1366

// ORIGINAL: 0x004505A0 _$E774 0x004505A0-0x004505AA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682498 selects init 0x00450580-0x00450596, registering fini 0x004505A0-0x004505AA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007795C0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E776 via .CRT$XCU and registers _$E774, with relocations naming ?g_UNUSED_SPRITE_VAR56@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR56; no callback body is authored."}
// symbol    _$E1364

// ORIGINAL: 0x004505B0 _$E781 0x004505B0-0x004505C6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068249C selects init 0x004505B0-0x004505C6, registering fini 0x004505D0-0x004505DA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00792130; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E781 via .CRT$XCU and registers _$E779, with relocations naming ?g_UNUSED_SPRITE_VAR57@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR57; no callback body is authored."}
// symbol    _$E1371

// ORIGINAL: 0x004505D0 _$E779 0x004505D0-0x004505DA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068249C selects init 0x004505B0-0x004505C6, registering fini 0x004505D0-0x004505DA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00792130; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E781 via .CRT$XCU and registers _$E779, with relocations naming ?g_UNUSED_SPRITE_VAR57@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR57; no callback body is authored."}
// symbol    _$E1369

// ORIGINAL: 0x004505E0 _$E786 0x004505E0-0x004505F6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006824A0 selects init 0x004505E0-0x004505F6, registering fini 0x00450600-0x0045060A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0075ADF0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E786 via .CRT$XCU and registers _$E784, with relocations naming ?g_UNUSED_SPRITE_VAR58@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR58; no callback body is authored."}
// symbol    _$E1376

// ORIGINAL: 0x00450600 _$E784 0x00450600-0x0045060A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006824A0 selects init 0x004505E0-0x004505F6, registering fini 0x00450600-0x0045060A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0075ADF0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E786 via .CRT$XCU and registers _$E784, with relocations naming ?g_UNUSED_SPRITE_VAR58@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR58; no callback body is authored."}
// symbol    _$E1374

// ORIGINAL: 0x00450610 _$E791 0x00450610-0x00450626 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006824A4 selects init 0x00450610-0x00450626, registering fini 0x00450630-0x0045063A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0076E980; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E791 via .CRT$XCU and registers _$E789, with relocations naming ?g_UNUSED_SPRITE_VAR59@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR59; no callback body is authored."}
// symbol    _$E1381

// ORIGINAL: 0x00450630 _$E789 0x00450630-0x0045063A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006824A4 selects init 0x00450610-0x00450626, registering fini 0x00450630-0x0045063A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0076E980; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E791 via .CRT$XCU and registers _$E789, with relocations naming ?g_UNUSED_SPRITE_VAR59@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR59; no callback body is authored."}
// symbol    _$E1379

// ORIGINAL: 0x00450640 _$E796 0x00450640-0x00450656 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006824A8 selects init 0x00450640-0x00450656, registering fini 0x00450660-0x0045066A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078A310; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E796 via .CRT$XCU and registers _$E794, with relocations naming ?g_UNUSED_SPRITE_VAR60@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR60; no callback body is authored."}
// symbol    _$E1386

// ORIGINAL: 0x00450660 _$E794 0x00450660-0x0045066A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006824A8 selects init 0x00450640-0x00450656, registering fini 0x00450660-0x0045066A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078A310; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E796 via .CRT$XCU and registers _$E794, with relocations naming ?g_UNUSED_SPRITE_VAR60@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR60; no callback body is authored."}
// symbol    _$E1384

// ORIGINAL: 0x00450670 _$E801 0x00450670-0x00450686 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006824AC selects init 0x00450670-0x00450686, registering fini 0x00450690-0x0045069A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0076DC60; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E801 via .CRT$XCU and registers _$E799, with relocations naming ?g_UNUSED_SPRITE_VAR61@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR61; no callback body is authored."}
// symbol    _$E1391

// ORIGINAL: 0x00450690 _$E799 0x00450690-0x0045069A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006824AC selects init 0x00450670-0x00450686, registering fini 0x00450690-0x0045069A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0076DC60; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E801 via .CRT$XCU and registers _$E799, with relocations naming ?g_UNUSED_SPRITE_VAR61@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR61; no callback body is authored."}
// symbol    _$E1389

// ORIGINAL: 0x004506A0 _$E806 0x004506A0-0x004506B6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006824B0 selects init 0x004506A0-0x004506B6, registering fini 0x004506C0-0x004506CA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00789B18; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E806 via .CRT$XCU and registers _$E804, with relocations naming ?g_UNUSED_SPRITE_VAR62@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR62; no callback body is authored."}
// symbol    _$E1396

// ORIGINAL: 0x004506C0 _$E804 0x004506C0-0x004506CA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006824B0 selects init 0x004506A0-0x004506B6, registering fini 0x004506C0-0x004506CA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00789B18; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E806 via .CRT$XCU and registers _$E804, with relocations naming ?g_UNUSED_SPRITE_VAR62@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR62; no callback body is authored."}
// symbol    _$E1394

// ORIGINAL: 0x004506D0 _$E811 0x004506D0-0x004506E6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006824B4 selects init 0x004506D0-0x004506E6, registering fini 0x004506F0-0x004506FA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007A68C0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E811 via .CRT$XCU and registers _$E809, with relocations naming ?g_UNUSED_SPRITE_VAR63@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR63; no callback body is authored."}
// symbol    _$E1401

// ORIGINAL: 0x004506F0 _$E809 0x004506F0-0x004506FA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006824B4 selects init 0x004506D0-0x004506E6, registering fini 0x004506F0-0x004506FA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007A68C0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E811 via .CRT$XCU and registers _$E809, with relocations naming ?g_UNUSED_SPRITE_VAR63@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR63; no callback body is authored."}
// symbol    _$E1399

// ORIGINAL: 0x00450700 _$E816 0x00450700-0x00450716 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006824B8 selects init 0x00450700-0x00450716, registering fini 0x00450720-0x0045072A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0077A588; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E816 via .CRT$XCU and registers _$E814, with relocations naming ?g_UNUSED_SPRITE_VAR64@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR64; no callback body is authored."}
// symbol    _$E1406

// ORIGINAL: 0x00450720 _$E814 0x00450720-0x0045072A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006824B8 selects init 0x00450700-0x00450716, registering fini 0x00450720-0x0045072A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0077A588; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E816 via .CRT$XCU and registers _$E814, with relocations naming ?g_UNUSED_SPRITE_VAR64@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR64; no callback body is authored."}
// symbol    _$E1404

// ORIGINAL: 0x00450730 _$E821 0x00450730-0x00450746 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006824BC selects init 0x00450730-0x00450746, registering fini 0x00450750-0x0045075A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00779710; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E821 via .CRT$XCU and registers _$E819, with relocations naming ?g_UNUSED_SPRITE_VAR65@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR65; no callback body is authored."}
// symbol    _$E1411

// ORIGINAL: 0x00450750 _$E819 0x00450750-0x0045075A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006824BC selects init 0x00450730-0x00450746, registering fini 0x00450750-0x0045075A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00779710; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E821 via .CRT$XCU and registers _$E819, with relocations naming ?g_UNUSED_SPRITE_VAR65@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR65; no callback body is authored."}
// symbol    _$E1409

// ORIGINAL: 0x00450760 _$E826 0x00450760-0x00450776 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006824C0 selects init 0x00450760-0x00450776, registering fini 0x00450780-0x0045078A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0079A6C0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E826 via .CRT$XCU and registers _$E824, with relocations naming ?g_UNUSED_SPRITE_VAR66@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR66; no callback body is authored."}
// symbol    _$E1416

// ORIGINAL: 0x00450780 _$E824 0x00450780-0x0045078A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006824C0 selects init 0x00450760-0x00450776, registering fini 0x00450780-0x0045078A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0079A6C0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E826 via .CRT$XCU and registers _$E824, with relocations naming ?g_UNUSED_SPRITE_VAR66@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR66; no callback body is authored."}
// symbol    _$E1414

// ORIGINAL: 0x00450790 _$E831 0x00450790-0x004507A6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006824C4 selects init 0x00450790-0x004507A6, registering fini 0x004507B0-0x004507BA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078DDF0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E831 via .CRT$XCU and registers _$E829, with relocations naming ?g_UNUSED_SPRITE_VAR67@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR67; no callback body is authored."}
// symbol    _$E1421

// ORIGINAL: 0x004507B0 _$E829 0x004507B0-0x004507BA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006824C4 selects init 0x00450790-0x004507A6, registering fini 0x004507B0-0x004507BA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078DDF0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E831 via .CRT$XCU and registers _$E829, with relocations naming ?g_UNUSED_SPRITE_VAR67@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR67; no callback body is authored."}
// symbol    _$E1419

// ORIGINAL: 0x004507C0 _$E836 0x004507C0-0x004507D6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006824C8 selects init 0x004507C0-0x004507D6, registering fini 0x004507E0-0x004507EA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007A7250; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E836 via .CRT$XCU and registers _$E834, with relocations naming ?g_UNUSED_SPRITE_VAR68@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR68; no callback body is authored."}
// symbol    _$E1426

// ORIGINAL: 0x004507E0 _$E834 0x004507E0-0x004507EA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006824C8 selects init 0x004507C0-0x004507D6, registering fini 0x004507E0-0x004507EA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007A7250; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E836 via .CRT$XCU and registers _$E834, with relocations naming ?g_UNUSED_SPRITE_VAR68@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR68; no callback body is authored."}
// symbol    _$E1424

// ORIGINAL: 0x004507F0 _$E841 0x004507F0-0x00450806 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006824CC selects init 0x004507F0-0x00450806, registering fini 0x00450810-0x0045081A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007AD0B0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E841 via .CRT$XCU and registers _$E839, with relocations naming ?g_UNUSED_SPRITE_VAR69@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR69; no callback body is authored."}
// symbol    _$E1431

// ORIGINAL: 0x00450810 _$E839 0x00450810-0x0045081A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006824CC selects init 0x004507F0-0x00450806, registering fini 0x00450810-0x0045081A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007AD0B0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E841 via .CRT$XCU and registers _$E839, with relocations naming ?g_UNUSED_SPRITE_VAR69@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR69; no callback body is authored."}
// symbol    _$E1429

// ORIGINAL: 0x00450820 _$E846 0x00450820-0x00450836 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006824D0 selects init 0x00450820-0x00450836, registering fini 0x00450840-0x0045084A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007AD050; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E846 via .CRT$XCU and registers _$E844, with relocations naming ?g_UNUSED_SPRITE_VAR70@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR70; no callback body is authored."}
// symbol    _$E1436

// ORIGINAL: 0x00450840 _$E844 0x00450840-0x0045084A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006824D0 selects init 0x00450820-0x00450836, registering fini 0x00450840-0x0045084A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007AD050; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E846 via .CRT$XCU and registers _$E844, with relocations naming ?g_UNUSED_SPRITE_VAR70@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR70; no callback body is authored."}
// symbol    _$E1434

// ORIGINAL: 0x00450850 _$E851 0x00450850-0x00450866 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006824D4 selects init 0x00450850-0x00450866, registering fini 0x00450870-0x0045087A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007A6890; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E851 via .CRT$XCU and registers _$E849, with relocations naming ?g_UNUSED_SPRITE_VAR71@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR71; no callback body is authored."}
// symbol    _$E1441

// ORIGINAL: 0x00450870 _$E849 0x00450870-0x0045087A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006824D4 selects init 0x00450850-0x00450866, registering fini 0x00450870-0x0045087A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007A6890; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E851 via .CRT$XCU and registers _$E849, with relocations naming ?g_UNUSED_SPRITE_VAR71@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR71; no callback body is authored."}
// symbol    _$E1439

// ORIGINAL: 0x00450880 _$E856 0x00450880-0x00450896 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006824D8 selects init 0x00450880-0x00450896, registering fini 0x004508A0-0x004508AA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007763F0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E856 via .CRT$XCU and registers _$E854, with relocations naming ?g_UNUSED_SPRITE_VAR72@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR72; no callback body is authored."}
// symbol    _$E1446

// ORIGINAL: 0x004508A0 _$E854 0x004508A0-0x004508AA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006824D8 selects init 0x00450880-0x00450896, registering fini 0x004508A0-0x004508AA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007763F0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E856 via .CRT$XCU and registers _$E854, with relocations naming ?g_UNUSED_SPRITE_VAR72@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR72; no callback body is authored."}
// symbol    _$E1444

// ORIGINAL: 0x004508B0 _$E861 0x004508B0-0x004508C6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006824DC selects init 0x004508B0-0x004508C6, registering fini 0x004508D0-0x004508DA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007ACD30; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E861 via .CRT$XCU and registers _$E859, with relocations naming ?g_UNUSED_SPRITE_VAR73@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR73; no callback body is authored."}
// symbol    _$E1451

// ORIGINAL: 0x004508D0 _$E859 0x004508D0-0x004508DA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006824DC selects init 0x004508B0-0x004508C6, registering fini 0x004508D0-0x004508DA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007ACD30; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E861 via .CRT$XCU and registers _$E859, with relocations naming ?g_UNUSED_SPRITE_VAR73@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR73; no callback body is authored."}
// symbol    _$E1449

// ORIGINAL: 0x004508E0 _$E866 0x004508E0-0x004508F6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006824E0 selects init 0x004508E0-0x004508F6, registering fini 0x00450900-0x0045090A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007ABF90; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E866 via .CRT$XCU and registers _$E864, with relocations naming ?g_UNUSED_SPRITE_VAR74@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR74; no callback body is authored."}
// symbol    _$E1456

// ORIGINAL: 0x00450900 _$E864 0x00450900-0x0045090A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006824E0 selects init 0x004508E0-0x004508F6, registering fini 0x00450900-0x0045090A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007ABF90; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E866 via .CRT$XCU and registers _$E864, with relocations naming ?g_UNUSED_SPRITE_VAR74@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR74; no callback body is authored."}
// symbol    _$E1454

// ORIGINAL: 0x00450910 _$E871 0x00450910-0x00450934 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006824E4 selects init 0x00450910-0x00450934, registering fini 0x00450940-0x00450954; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007A68F0; array count 3, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E871 via .CRT$XCU and registers _$E869, with relocations naming ?g_UNUSED_SPRITES_VAR02@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITES_VAR02; no callback body is authored."}
// symbol    _$E1461

// ORIGINAL: 0x00450940 _$E869 0x00450940-0x00450954 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006824E4 selects init 0x00450910-0x00450934, registering fini 0x00450940-0x00450954; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007A68F0; array count 3, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E871 via .CRT$XCU and registers _$E869, with relocations naming ?g_UNUSED_SPRITES_VAR02@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITES_VAR02; no callback body is authored."}
// symbol    _$E1459

// ORIGINAL: 0x00450960 _$E876 0x00450960-0x00450984 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006824E8 selects init 0x00450960-0x00450984, registering fini 0x00450990-0x004509A4; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00789A90; array count 3, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E876 via .CRT$XCU and registers _$E874, with relocations naming ?g_UNUSED_SPRITES_VAR03@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITES_VAR03; no callback body is authored."}
// symbol    _$E1466

// ORIGINAL: 0x00450990 _$E874 0x00450990-0x004509A4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006824E8 selects init 0x00450960-0x00450984, registering fini 0x00450990-0x004509A4; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00789A90; array count 3, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E876 via .CRT$XCU and registers _$E874, with relocations naming ?g_UNUSED_SPRITES_VAR03@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITES_VAR03; no callback body is authored."}
// symbol    _$E1464

// ORIGINAL: 0x004509B0 _$E881 0x004509B0-0x004509D4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006824EC selects init 0x004509B0-0x004509D4, registering fini 0x004509E0-0x004509F4; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00792160; array count 3, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E881 via .CRT$XCU and registers _$E879, with relocations naming ?g_UNUSED_SPRITES_VAR04@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITES_VAR04; no callback body is authored."}
// symbol    _$E1471

// ORIGINAL: 0x004509E0 _$E879 0x004509E0-0x004509F4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006824EC selects init 0x004509B0-0x004509D4, registering fini 0x004509E0-0x004509F4; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00792160; array count 3, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E881 via .CRT$XCU and registers _$E879, with relocations naming ?g_UNUSED_SPRITES_VAR04@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITES_VAR04; no callback body is authored."}
// symbol    _$E1469

// ORIGINAL: 0x00450A00 _$E886 0x00450A00-0x00450A24 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006824F0 selects init 0x00450A00-0x00450A24, registering fini 0x00450A30-0x00450A44; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0075B0C8; array count 3, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E886 via .CRT$XCU and registers _$E884, with relocations naming ?g_UNUSED_SPRITES_VAR05@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITES_VAR05; no callback body is authored."}
// symbol    _$E1476

// ORIGINAL: 0x00450A30 _$E884 0x00450A30-0x00450A44 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006824F0 selects init 0x00450A00-0x00450A24, registering fini 0x00450A30-0x00450A44; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0075B0C8; array count 3, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E886 via .CRT$XCU and registers _$E884, with relocations naming ?g_UNUSED_SPRITES_VAR05@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITES_VAR05; no callback body is authored."}
// symbol    _$E1474

// ORIGINAL: 0x00450A50 _$E891 0x00450A50-0x00450A74 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006824F4 selects init 0x00450A50-0x00450A74, registering fini 0x00450A80-0x00450A94; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0075B8C8; array count 3, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E891 via .CRT$XCU and registers _$E889, with relocations naming ?g_UNUSED_SPRITES_VAR06@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITES_VAR06; no callback body is authored."}
// symbol    _$E1481

// ORIGINAL: 0x00450A80 _$E889 0x00450A80-0x00450A94 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006824F4 selects init 0x00450A50-0x00450A74, registering fini 0x00450A80-0x00450A94; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0075B8C8; array count 3, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E891 via .CRT$XCU and registers _$E889, with relocations naming ?g_UNUSED_SPRITES_VAR06@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITES_VAR06; no callback body is authored."}
// symbol    _$E1479

// ORIGINAL: 0x00450AA0 _$E896 0x00450AA0-0x00450AC4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006824F8 selects init 0x00450AA0-0x00450AC4, registering fini 0x00450AD0-0x00450AE4; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00787ED0; array count 3, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E896 via .CRT$XCU and registers _$E894, with relocations naming ?g_UNUSED_SPRITES_VAR07@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITES_VAR07; no callback body is authored."}
// symbol    _$E1486

// ORIGINAL: 0x00450AD0 _$E894 0x00450AD0-0x00450AE4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006824F8 selects init 0x00450AA0-0x00450AC4, registering fini 0x00450AD0-0x00450AE4; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00787ED0; array count 3, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E896 via .CRT$XCU and registers _$E894, with relocations naming ?g_UNUSED_SPRITES_VAR07@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITES_VAR07; no callback body is authored."}
// symbol    _$E1484

// ORIGINAL: 0x00450AF0 _$E901 0x00450AF0-0x00450B14 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006824FC selects init 0x00450AF0-0x00450B14, registering fini 0x00450B20-0x00450B34; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007ACE80; array count 3, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E901 via .CRT$XCU and registers _$E899, with relocations naming ?g_UNUSED_SPRITES_VAR08@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITES_VAR08; no callback body is authored."}
// symbol    _$E1491

// ORIGINAL: 0x00450B20 _$E899 0x00450B20-0x00450B34 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x006824FC selects init 0x00450AF0-0x00450B14, registering fini 0x00450B20-0x00450B34; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007ACE80; array count 3, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E901 via .CRT$XCU and registers _$E899, with relocations naming ?g_UNUSED_SPRITES_VAR08@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITES_VAR08; no callback body is authored."}
// symbol    _$E1489

// ORIGINAL: 0x00450B40 _$E906 0x00450B40-0x00450B64 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682500 selects init 0x00450B40-0x00450B64, registering fini 0x00450B70-0x00450B84; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007920A8; array count 3, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E906 via .CRT$XCU and registers _$E904, with relocations naming ?g_UNUSED_SPRITES_VAR09@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITES_VAR09; no callback body is authored."}
// symbol    _$E1496

// ORIGINAL: 0x00450B70 _$E904 0x00450B70-0x00450B84 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682500 selects init 0x00450B40-0x00450B64, registering fini 0x00450B70-0x00450B84; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007920A8; array count 3, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E906 via .CRT$XCU and registers _$E904, with relocations naming ?g_UNUSED_SPRITES_VAR09@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITES_VAR09; no callback body is authored."}
// symbol    _$E1494

// ORIGINAL: 0x00450B90 _$E911 0x00450B90-0x00450BB4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682504 selects init 0x00450B90-0x00450BB4, registering fini 0x00450BC0-0x00450BD4; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007ACF08; array count 3, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E911 via .CRT$XCU and registers _$E909, with relocations naming ?g_UNUSED_SPRITES_VAR10@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITES_VAR10; no callback body is authored."}
// symbol    _$E1501

// ORIGINAL: 0x00450BC0 _$E909 0x00450BC0-0x00450BD4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682504 selects init 0x00450B90-0x00450BB4, registering fini 0x00450BC0-0x00450BD4; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007ACF08; array count 3, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E911 via .CRT$XCU and registers _$E909, with relocations naming ?g_UNUSED_SPRITES_VAR10@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITES_VAR10; no callback body is authored."}
// symbol    _$E1499

// ORIGINAL: 0x00450BE0 _$E916 0x00450BE0-0x00450BF6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682508 selects init 0x00450BE0-0x00450BF6, registering fini 0x00450C00-0x00450C0A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007794A8; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E916 via .CRT$XCU and registers _$E914, with relocations naming ?g_UNUSED_SPRITE_VAR75@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR75; no callback body is authored."}
// symbol    _$E1506

// ORIGINAL: 0x00450C00 _$E914 0x00450C00-0x00450C0A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682508 selects init 0x00450BE0-0x00450BF6, registering fini 0x00450C00-0x00450C0A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007794A8; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E916 via .CRT$XCU and registers _$E914, with relocations naming ?g_UNUSED_SPRITE_VAR75@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR75; no callback body is authored."}
// symbol    _$E1504

// ORIGINAL: 0x00450C10 _$E921 0x00450C10-0x00450C26 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068250C selects init 0x00450C10-0x00450C26, registering fini 0x00450C30-0x00450C3A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00779670; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E921 via .CRT$XCU and registers _$E919, with relocations naming ?g_UNUSED_SPRITE_VAR76@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR76; no callback body is authored."}
// symbol    _$E1511

// ORIGINAL: 0x00450C30 _$E919 0x00450C30-0x00450C3A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068250C selects init 0x00450C10-0x00450C26, registering fini 0x00450C30-0x00450C3A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00779670; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E921 via .CRT$XCU and registers _$E919, with relocations naming ?g_UNUSED_SPRITE_VAR76@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR76; no callback body is authored."}
// symbol    _$E1509

// ORIGINAL: 0x00450C40 _$E926 0x00450C40-0x00450C56 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682510 selects init 0x00450C40-0x00450C56, registering fini 0x00450C60-0x00450C6A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007AB430; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E926 via .CRT$XCU and registers _$E924, with relocations naming ?g_UNUSED_SPRITE_VAR77@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR77; no callback body is authored."}
// symbol    _$E1516

// ORIGINAL: 0x00450C60 _$E924 0x00450C60-0x00450C6A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682510 selects init 0x00450C40-0x00450C56, registering fini 0x00450C60-0x00450C6A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007AB430; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E926 via .CRT$XCU and registers _$E924, with relocations naming ?g_UNUSED_SPRITE_VAR77@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR77; no callback body is authored."}
// symbol    _$E1514

// ORIGINAL: 0x00450C70 _$E931 0x00450C70-0x00450C86 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682514 selects init 0x00450C70-0x00450C86, registering fini 0x00450C90-0x00450C9A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00798CA0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E931 via .CRT$XCU and registers _$E929, with relocations naming ?g_UNUSED_SPRITE_VAR78@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR78; no callback body is authored."}
// symbol    _$E1521

// ORIGINAL: 0x00450C90 _$E929 0x00450C90-0x00450C9A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682514 selects init 0x00450C70-0x00450C86, registering fini 0x00450C90-0x00450C9A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00798CA0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E931 via .CRT$XCU and registers _$E929, with relocations naming ?g_UNUSED_SPRITE_VAR78@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR78; no callback body is authored."}
// symbol    _$E1519

// ORIGINAL: 0x00450CA0 _$E936 0x00450CA0-0x00450CB6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682518 selects init 0x00450CA0-0x00450CB6, registering fini 0x00450CC0-0x00450CCA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078E040; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E936 via .CRT$XCU and registers _$E934, with relocations naming ?g_UNUSED_SPRITE_VAR79@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR79; no callback body is authored."}
// symbol    _$E1526

// ORIGINAL: 0x00450CC0 _$E934 0x00450CC0-0x00450CCA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682518 selects init 0x00450CA0-0x00450CB6, registering fini 0x00450CC0-0x00450CCA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0078E040; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E936 via .CRT$XCU and registers _$E934, with relocations naming ?g_UNUSED_SPRITE_VAR79@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR79; no callback body is authored."}
// symbol    _$E1524

// ORIGINAL: 0x00450CD0 _$E941 0x00450CD0-0x00450CE6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068251C selects init 0x00450CD0-0x00450CE6, registering fini 0x00450CF0-0x00450CFA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007A67F0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E941 via .CRT$XCU and registers _$E939, with relocations naming ?g_UNUSED_SPRITE_VAR80@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR80; no callback body is authored."}
// symbol    _$E1531

// ORIGINAL: 0x00450CF0 _$E939 0x00450CF0-0x00450CFA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068251C selects init 0x00450CD0-0x00450CE6, registering fini 0x00450CF0-0x00450CFA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007A67F0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E941 via .CRT$XCU and registers _$E939, with relocations naming ?g_UNUSED_SPRITE_VAR80@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR80; no callback body is authored."}
// symbol    _$E1529

// ORIGINAL: 0x00450D00 _$E946 0x00450D00-0x00450D16 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682520 selects init 0x00450D00-0x00450D16, registering fini 0x00450D20-0x00450D2A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00779618; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E946 via .CRT$XCU and registers _$E944, with relocations naming ?g_UNUSED_SPRITE_VAR81@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR81; no callback body is authored."}
// symbol    _$E1536

// ORIGINAL: 0x00450D20 _$E944 0x00450D20-0x00450D2A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682520 selects init 0x00450D00-0x00450D16, registering fini 0x00450D20-0x00450D2A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x00779618; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E946 via .CRT$XCU and registers _$E944, with relocations naming ?g_UNUSED_SPRITE_VAR81@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR81; no callback body is authored."}
// symbol    _$E1534

// ORIGINAL: 0x00450D30 _$E951 0x00450D30-0x00450D46 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682524 selects init 0x00450D30-0x00450D46, registering fini 0x00450D50-0x00450D5A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007ACB58; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E951 via .CRT$XCU and registers _$E949, with relocations naming ?g_UNUSED_SPRITE_VAR82@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR82; no callback body is authored."}
// symbol    _$E1541

// ORIGINAL: 0x00450D50 _$E949 0x00450D50-0x00450D5A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682524 selects init 0x00450D30-0x00450D46, registering fini 0x00450D50-0x00450D5A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007ACB58; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E951 via .CRT$XCU and registers _$E949, with relocations naming ?g_UNUSED_SPRITE_VAR82@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR82; no callback body is authored."}
// symbol    _$E1539

// ORIGINAL: 0x00450D60 _$E956 0x00450D60-0x00450D76 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682528 selects init 0x00450D60-0x00450D76, registering fini 0x00450D80-0x00450D8A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007ACC20; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E956 via .CRT$XCU and registers _$E954, with relocations naming ?g_UNUSED_SPRITE_VAR83@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR83; no callback body is authored."}
// symbol    _$E1546

// ORIGINAL: 0x00450D80 _$E954 0x00450D80-0x00450D8A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682528 selects init 0x00450D60-0x00450D76, registering fini 0x00450D80-0x00450D8A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x007ACC20; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Earlier owner physical COFF selects _$E956 via .CRT$XCU and registers _$E954, with relocations naming ?g_UNUSED_SPRITE_VAR83@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR83; no callback body is authored."}
// symbol    _$E1544

// ORIGINAL: 0x00450D90 _$E961 0x00450D90-0x00450DB4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068252C selects init 0x00450D90-0x00450DB4, registering fini 0x00450DC0-0x00450DD4; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0077A5C8; array count 27, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E961 via .CRT$XCU and registers _$E959, with relocations naming ?g_BASEWIN_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_BASEWIN_SPRITES; no callback body is authored."}
// symbol    _$E1551

// ORIGINAL: 0x00450DC0 _$E959 0x00450DC0-0x00450DD4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068252C selects init 0x00450D90-0x00450DB4, registering fini 0x00450DC0-0x00450DD4; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0077A5C8; array count 27, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Earlier owner physical COFF selects _$E961 via .CRT$XCU and registers _$E959, with relocations naming ?g_BASEWIN_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_BASEWIN_SPRITES; no callback body is authored."}
// symbol    _$E1549

// ORIGINAL: 0x00450DE0 sub_450de0 0x00450DE0-0x00450E2D BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Earlier observation in the retired donor/seed: git:0055b26d54f1ca15f91ee7b0cd93b1e99441cfe2:src/recovered/00450de0.cpp", "pinned:terranx_original.exe:01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf:0x450de0 complete native body and call ordering.", "source:src/buffer.cpp:g_PCX_PARSE_TEMP_BUFFER1 binds original storage 0x00798668; source:src/graphicwin.h:public Buffer secondary base supplies the original +0x444 draw receiver adjustment."], "reason": "Sprite/Texture extraction helper using the real shared PCX scratch Buffer; preserve palette remap order, native dimensions and result contract."}
// symbol    ?pcx_sprite_100x50@@YAHPAVSprite@@HH@Z
int __cdecl pcx_sprite_100x50(Sprite *sprite, int x, int y) {
    Buffer *buffer = &PcxParseTemp1Surface;
    buffer->change_color(0x107, 0x109);
    buffer->change_color(0x106, 0x109);
    return sprite->extract(buffer, 0x109, x, y, 100, 50, 0);
}

// ORIGINAL: 0x00450E30 sub_450e30 0x00450E30-0x00450E7D BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Earlier observation in the retired donor/seed: git:0055b26d54f1ca15f91ee7b0cd93b1e99441cfe2:src/recovered/00450e30.cpp", "pinned:terranx_original.exe:01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf:0x450e30 complete native body and call ordering.", "source:src/buffer.cpp:g_PCX_PARSE_TEMP_BUFFER1 binds original storage 0x00798668; source:src/graphicwin.h:public Buffer secondary base supplies the original +0x444 draw receiver adjustment."], "reason": "Sprite/Texture extraction helper using the real shared PCX scratch Buffer; preserve palette remap order, native dimensions and result contract."}
// symbol    ?pcx_sprite_100x62@@YAHPAVSprite@@HH@Z
int __cdecl pcx_sprite_100x62(Sprite *sprite, int x, int y) {
    Buffer *buffer = &PcxParseTemp1Surface;
    buffer->change_color(0x107, 0x109);
    buffer->change_color(0x106, 0x109);
    return sprite->extract(buffer, 0x109, x, y, 0x64, 0x3e, 0);
}

// ORIGINAL: 0x00450E80 sub_450e80 0x00450E80-0x00450ECD BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Earlier observation in the retired donor/seed: git:0055b26d54f1ca15f91ee7b0cd93b1e99441cfe2:src/recovered/00450e80.cpp", "pinned:terranx_original.exe:01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf:0x450e80 complete native body and call ordering.", "source:src/buffer.cpp:g_PCX_PARSE_TEMP_BUFFER1 binds original storage 0x00798668; source:src/graphicwin.h:public Buffer secondary base supplies the original +0x444 draw receiver adjustment."], "reason": "Sprite/Texture extraction helper using the real shared PCX scratch Buffer; preserve palette remap order, native dimensions and result contract."}
// symbol    ?pcx_sprite_100x75@@YAHPAVSprite@@HH@Z
int __cdecl pcx_sprite_100x75(Sprite *sprite, int x, int y) {
    Buffer *buffer = &PcxParseTemp1Surface;
    buffer->change_color(0x107, 0x109);
    buffer->change_color(0x106, 0x109);
    return sprite->extract(buffer, 0x109, x, y, 0x64, 0x4b, 0);
}

// ORIGINAL: 0x00450ED0 sub_450ed0 0x00450ED0-0x00450F21 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Earlier observation in the retired donor/seed: git:0055b26d54f1ca15f91ee7b0cd93b1e99441cfe2:src/recovered/units/00450ed0.cpp", "pinned:terranx_original.exe:01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf:0x450ed0 complete native body and call ordering.", "source:src/buffer.cpp:g_PCX_PARSE_TEMP_BUFFER1 binds original storage 0x00798668; source:src/graphicwin.h:public Buffer secondary base supplies the original +0x444 draw receiver adjustment."], "reason": "Sprite/Texture extraction helper using the real shared PCX scratch Buffer; preserve palette remap order, native dimensions and result contract."}
// symbol    ?pcx_sprite@@YAHPAVSprite@@HHHH@Z
int __cdecl pcx_sprite(Sprite *sprite, int x, int y,
                       int width, int height) {
    Buffer *buffer = &PcxParseTemp1Surface;
    buffer->change_color(0x107, 0x109);
    buffer->change_color(0x106, 0x109);
    return sprite->extract(buffer, 0x109, x, y, width, height, 0);
}

// ORIGINAL: 0x00450F30 sub_450f30 0x00450F30-0x00450F81 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Earlier observation in the retired donor/seed: git:0055b26d54f1ca15f91ee7b0cd93b1e99441cfe2:src/recovered/units/00450f30.cpp", "pinned:terranx_original.exe:01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf:0x450f30 complete native body and call ordering.", "source:src/buffer.cpp:g_PCX_PARSE_TEMP_BUFFER1 binds original storage 0x00798668; source:src/graphicwin.h:public Buffer secondary base supplies the original +0x444 draw receiver adjustment."], "reason": "Sprite/Texture extraction helper using the real shared PCX scratch Buffer; preserve palette remap order, native dimensions and result contract."}
// symbol    ?pcx_sprite_no_result@@YAXPAVSprite@@HHHH@Z
void __cdecl pcx_sprite_no_result(Sprite *sprite, int x, int y,
                        int width, int height) {
    Buffer *buffer = &PcxParseTemp1Surface;
    buffer->change_color(0x107, 0x109);
    buffer->change_color(0x106, 0x109);
    sprite->extract(buffer, 0x109, x, y, width, height, 0);
}

// ORIGINAL: 0x00450F90 sub_450f90 0x00450F90-0x00450FB0 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Earlier observation in the retired donor/seed: git:0055b26d54f1ca15f91ee7b0cd93b1e99441cfe2:src/recovered/00450f90.cpp", "pinned:terranx_original.exe:01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf:0x450f90 complete native body and call ordering.", "source:src/buffer.cpp:g_PCX_PARSE_TEMP_BUFFER1 binds original storage 0x00798668; source:src/graphicwin.h:public Buffer secondary base supplies the original +0x444 draw receiver adjustment."], "reason": "Sprite/Texture extraction helper using the real shared PCX scratch Buffer; preserve palette remap order, native dimensions and result contract."}
// symbol    ?pcx_texture_56x56@@YAHPAVTexture@@HH@Z
int __cdecl pcx_texture_56x56(Texture *texture, int x, int y) {
    return texture->extract(&PcxParseTemp1Surface, x, y, 0x38, 0x38, 0);
}

// ORIGINAL: 0x00450FB0 sub_450fb0 0x00450FB0-0x00451021 FILE BYTE_EXACT
// symbol    ?extract_sheet_icon@@YAHPAVSprite@@HHHH@Z
// LEVER: the fixed-address binding renamed to buffer.h's
//         PcxParseTemp1Surface (0x00798668, defined in buffer.cpp) - the
//         tree already owns that name, so no anonymous g_ binding arrived.
// TRIED: signature had 0 params in the scaffold but the disassembly reads 5
//         stack args - changed to the five below. `-static_cast<int>((x&2)!=0)
//         &0x1d` for the neg/sbb/and offset mask compiles close but diverges at
//         instr #17 ('and' vs rebuilt 'shr').
// TRIED: the image gives this body no direct caller (0 in the image's call
//         graph), so the parameter names below are read off the body's own
//         uses - `sprite` is the extract receiver, `sheet_x`/`sheet_y` land in
//         extract's second and third slots, `quadrant` feeds only the two
//         &2 masks, `recolor` guards the two change_color calls. Nothing in
//         the image ties them to a caller-side meaning.

int __cdecl extract_sheet_icon(Sprite *sprite, int sheet_x, int sheet_y,
                                         int quadrant, int recolor) {
    if (recolor != 0) {
        PcxParseTemp1Surface.change_color(0x107, 0x109);
        PcxParseTemp1Surface.change_color(0x106, 0x109);
    }
    int off_x = sheet_x + (((quadrant + 1) & 2) ? 0x1d : 0);
    int off_y = sheet_y + ((quadrant & 2) ? 0x1d : 0);
    return sprite->extract(
        &PcxParseTemp1Surface, 0x109, off_x, off_y, 0x1c, 0x1c, 0);
}

// ORIGINAL: 0x00451030 ?load_voxels@@YAXXZ 0x00451030-0x00451A09;0x00655030-0x00655042 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned original133ordered init calls establish model receivers, array indices and filename case. Existing caviar.cpp owners supply the actual objects; no original-address pointer stand-ins.", "Original four temporary records read first-part vectors only when step_count is2; null records zero the output and other counts retain it. Only the first two have explicit close calls; the third is replaced by init and the fourth is destroyed after configuration/table work. Original EH655030 reaches CaviarData destructor456100.", "Original4519BA high multiply0x2AAAAAAB and arithmetic shift2 implement signed divide24. Advancing the numerator24 per row yields24rows numbered0..23; the seed divide3 was incorrect. Light settings are individually converted/stored before in-place normalization."], "reason": "Recover voxel asset loading through genuine model objects, renderer setup, typed record parts and source-owned output tables; retain the temporary model through normal and exceptional scope exit."}
// TRIED: real `CaviarData scratch;` local (constructor + init()/ close() reused for the four embedded-record loads, real `.record_` member instead of raw ebp-relative offsets), all ~130 CaviarData::init(str) calls generated from the (ecx-target, pushed-string) pairs in the raw disasm, the table-fill loop rewritten as plain `base / 3` (0x2AAAAAAB is the textbook divide-by-3 magic constant, so /O2 should regenerate the same imul/sar/shr sequence); compiles, MISMATCH #2 (this early is almost certainly frame size - not chased further given the ~130-call body).
void __cdecl load_voxels() {
    CaviarData scratch;
    VehCaviarModel.init();
    vehdraw_setup();
    SsfVoxelPart.init("ssf.cvr");
    UnitSdpPart.init("sdp.cvr");
    CaviarObjectSas.init("sas.cvr");
    UnitSCDVoxelModel.init("scd.cvr");
    UnitScjVoxelObject.init("scj.cvr");
    g_SAGS_CAVIARDATA.init("sags.cvr");
    SftVoxelObject.init("sft.cvr");
    UnitVhrCaviar1.init("vhr.cvr");
    ShtCvr.init("sht.cvr");
    SrbVoxelObject.init("srb.cvr");
    AsasShape.init("asas.cvr");
    VoxReslaser.init("reslaser.cvr");
    ResboltVoxelModel.init("resbolt.cvr");
    UnitFUNLOADVox.init("funload.cvr");
    ModelTecload.init("tecload.cvr");
    UnitSpSoporificCaviar.init("SP-SOPORIFIC.cvr");
    SpDisswaveModelData.init("SP-DISSWAVE.cvr");
    SpMarinedModelData.init("SP-MARINED.cvr");
    UnitSPNANOOVoxelModel.init("SP-NANOO.cvr");
    AA01Cvr.init("AA01.cvr");
    VehAaRoverCaviar.init("AA-Rover.cvr");
    AaWingCaviar[0].init("AA-WING0.cvr");
    AaWingCaviar[1].init("AA-WING.cvr");
    CaviarModelAcp[0].init("ACP00.cvr");
    CaviarModelAcp[1].init("ACP01.cvr");
    CaviarModelAcp[2].init("ACP02.cvr");
    CaviarModelAcp[3].init("ACP03.cvr");
    VehAAPart.init("AA.cvr");
    CvrDataSSFA.init("SSFA.CVR");
    VoxelVehSfta.init("SFTA.CVR");
    Vw00VoxelPart.init("vw00.cvr");
    ViptawlCaviarModel.init("viptawal.cvr");
    ObjectDataViptasgn.init("viptasgn.cvr");
    ViptapsiObj.init("viptapsi.cvr");
    VehViptrVoxelObj[0].init("viptr00.cvr");
    VehViptrVoxelObj[1].init("viptr01.cvr");
    VehViptrVoxelObj[2].init("viptr02.cvr");
    VehViptrVoxelObj[3].init("viptr03.cvr");
    VehicleVIPTAModel[0].init("vipta00.cvr");
    VehicleVIPTAModel[1].init("vipta01.cvr");
    PtmodCaviarModel.init("ptmod.cvr");
    VoxelModelVpt.init("vpt.cvr");
    AModel.init("a.cvr");
    CaviarApwall.init("apwall.cvr");
    ApsidVoxelModel.init("apsid.cvr");
    ASGENVoxelPart.init("asgen.cvr");
    VbCaviar.init("VB.CVR");
    VbpCaviarData.init("VBP.CVR");
    UnitVgmcShape.init("VGMC.CVR");
    VoxelDataVgmcp.init("VGMCP.CVR");
    VlightsVoxelModel.init("VLIGHTS.CVR");
    VehVA01CvrModel.init("VA01.cvr");
    VehicleVRObject[0].init("VR00.cvr");
    VehicleVRObject[1].init("VR01.cvr");
    VehicleVRObject[2].init("VR02.cvr");
    VehicleVRObject[3].init("VR03.cvr");
    PartVHR2.init("VHR.CVR");
    VehVrcModel[0].init("VRCP00.cvr");
    VehVrcModel[1].init("VRCP01.cvr");
    VehVrcModel[2].init("VRCP02.cvr");
    VehVrcModel[3].init("VRCP03.cvr");
    VoxelVi.init("VI.CVR");
    VGMTCaviar.init("VGMT.CVR");
    VgmtpVoxelShape.init("VGMTP.CVR");
    VWCaviarModel[0].init("VW01.CVR");
    VWCaviarModel[1].init("VW02.CVR");
    VWCaviarModel[2].init("VW03.CVR");
    VWCaviarModel[3].init("VW04.CVR");
    VWCaviarModel[4].init("VW05.CVR");
    VWCaviarModel[5].init("VW06.CVR");
    VWCaviarModel[6].init("VW07.CVR");
    VWCaviarModel[7].init("VW08.CVR");
    VWCaviarModel[8].init("VW09.CVR");
    VWCaviarModel[9].init("VW10.CVR");
    VWCaviarModel[10].init("VW11.CVR");
    VWCaviarModel[11].init("VW12.CVR");
    VWCaviarModel[13].init("VW14.CVR");
    VWCaviarModel[14].init("VW12.CVR");
    ObjectUnitAx.init("AX.CVR");
    CaviarModelAcolpod.init("ACOLPOD.CVR");
    VoxelShapeUnitAt.init("AT.CVR");
    VTACaviarModel.init("VTA.CVR");
    AtpVoxelData.init("ATp.CVR");
    scratch.init("AVGMTGUN.CVR");
    {
        const CvrRecord *record = scratch.record();
        if (record) {
            if (record->step_count_ == 2) {
                const VOX_Vect *vectors = record->parts_[0].vectors_;
                vec3_subtract(vectors[1].values, vectors[0].values, VehGunDeltaMount.values);
            }
        } else {
            VehGunDeltaMount.values[0] = 0.0f;
            VehGunDeltaMount.values[1] = 0.0f;
            VehGunDeltaMount.values[2] = 0.0f;
        }
    }
    scratch.close();
    CaviarDROP.init("drop.cvr");
    DROPLETCaviar.init("droplet.cvr");
    scratch.init("adroper.cvr");
    {
        const CvrRecord *record = scratch.record();
        if (record) {
            if (record->step_count_ == 2) {
                const VOX_Vect *vectors = record->parts_[0].vectors_;
                vec3_subtract(vectors[1].values, vectors[0].values, VehPodShift.values);
            }
        } else {
            VehPodShift.values[0] = 0.0f;
            VehPodShift.values[1] = 0.0f;
            VehPodShift.values[2] = 0.0f;
        }
    }
    scratch.close();
    VwntuVoxelData.init("vwntu.cvr");
    VtVoxelModel.init("vt.cvr");
    VclVoxelPart.init("VCL.cvr");
    VoxVclt00.init("VCLT00.CVR");
    VSPModelData.init("VSP.cvr");
    VSPA0Model[0].init("VSPA01.CVR");
    VSPA0Model[1].init("VSPA02.CVR");
    CvrVSPTF.init("vsptf.cvr");
    VehVSPTBCaviarObj.init("vsptb.cvr");
    VHTVBPObject.init("vht-vbp.cvr");
    VhtpMesh.init("vhtp.cvr");
    UnitVhta0Voxel[0].init("vhta00.cvr");
    UnitVhta0Voxel[1].init("vhta01.cvr");
    UnitVhttpModelObj.init("vhttp.cvr");
    Vhttpa0Caviar[0].init("vhtta00.cvr");
    Vhttpa0Caviar[1].init("vhtta01.cvr");
    scratch.init("AVHT-GunReposition.cvr");
    {
        const CvrRecord *record = scratch.record();
        if (record) {
            if (record->step_count_ == 2) {
                const VOX_Vect *vectors = record->parts_[0].vectors_;
                vec3_subtract(vectors[1].values, vectors[0].values, VehicleHovercraftGunOffset.values);
            }
        } else {
            VehicleHovercraftGunOffset.values[0] = 0.0f;
            VehicleHovercraftGunOffset.values[1] = 0.0f;
            VehicleHovercraftGunOffset.values[2] = 0.0f;
        }
    }
    scratch.init("AVHT-LightsReposition.cvr");
    {
        const CvrRecord *record = scratch.record();
        if (record) {
            if (record->step_count_ == 2) {
                const VOX_Vect *vectors = record->parts_[0].vectors_;
                vec3_subtract(vectors[1].values, vectors[0].values, VehicleLightsHoverOffset.values);
            }
        } else {
            VehicleLightsHoverOffset.values[0] = 0.0f;
            VehicleLightsHoverOffset.values[1] = 0.0f;
            VehicleLightsHoverOffset.values[2] = 0.0f;
        }
    }
    VehVflVoxelObject.init("VFL.cvr");
    CaviarVehVGS.init("VGS.cvr");
    VGSPVoxel.init("VGSP.CVR");
    VJTPCaviar.init("VJTP.CVR");
    Vjt0Voxel[0].init("VJT00.cvr");
    Vjt0Voxel[1].init("VJT01.cvr");
    g_VCU_CAVIARDATA.init("VCU.cvr");
    ObjectDataUnitVCUP.init("VCUP.CVR");
    VehicleVcua0VoxelShape[0].init("VCUA00.cvr");
    VehicleVcua0VoxelShape[1].init("VCUA01.cvr");
    UnitVcuwVoxelPart.init("VCUW.CVR");
    CaviarVCT.init("vct.cvr");
    VctpCaviarModel.init("VCTP.CVR");
    VCT0Mesh[0].init("vct00.cvr");
    VCT0Mesh[1].init("vct01.cvr");
    g_VCTB_CAVIARDATA.init("VCTB.CVR");
    VwnttModelData.init("VWNTT.CVR");
    VwnstCaviar.init("VWNST.CVR");
    VWNAAMesh.init("VWNAA.CVR");
    CaviarDataVPBR0[0].init("vpbr00.cvr");
    CaviarDataVPBR0[1].init("vpbr01.cvr");
    CaviarDataVPBR0[2].init("vpbr02.cvr");
    CaviarDataVPBR0[3].init("vpbr03.cvr");
    UnitVmModel.init("VM.CVR");
    ObjectVm13.init("vw13.cvr");
    CvrNW.init("nw.CVR");
    NICaviar.init("ni.CVR");
    CaviarModelNlc.init("nlc.cvr");
    if (text_open("system", "VEH_LIGHT_DIR_MAP") == 0) {
        text_get();
        VehLightDirMap.values[0] = (float)text_item_number();
        VehLightDirMap.values[1] = (float)text_item_number();
        VehLightDirMap.values[2] = (float)text_item_number();
        vox_normalise_vector(VehLightDirMap.values, VehLightDirMap.values);
    }
    // The original signed divide-by-24 advances its numerator by 24 per row.
    int num = 0;
    VoxelRow *const end = IndexCaviarTables + 24;
    // WORKAROUND(type): 0x4519E8 compares row addresses with a signed jl.
    for (VoxelRow *row = IndexCaviarTables;
         reinterpret_cast<intptr_t>(row) < reinterpret_cast<intptr_t>(end);
         ++row, num += 24) {
        for (int color = 0; color < 256; ++color) {
            (*row)[color] = static_cast<unsigned char>(num / 24);
        }
    }
}

// RECOVERY_OBJECT: v4 0x007A81A0 0x007A99A0 ?VoxelRowColorTables@@3PAY0BAA@EA 0x00451030 target ?IndexCaviarTables@@3PAY0BAA@EA
VoxelRow IndexCaviarTables[24];



// RECOVERY_LITERAL: v1 0x00684F9C 0x00684FAD $SG60208 0x00451A10
// RECOVERY_LITERAL: v1 0x00684FB0 0x00684FBC $SG60209 0x00451A10
// ORIGINAL: 0x00451A10 ?load_palette@@YAXXZ 0x00451A10-0x00451C44;0x00655042-0x006550F9 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Earlier observation in the retired donor/seed: historical seed:src/recovered/units/00451a10.cpp", "task:asset-startup-loader-owner", "Native Buffer then Gamma lifetime; prefs key/default100; float operand66C540(0.01f) and existing PrefWinGammaCorrection6846A8; Palette1 PCX range10/236, Palette2 copy direction and Gamma apply1. Separate VGA port helper5D4240 is not this loader or a proved equivalent device path."], "reason": "Recover the complete asset loader through source-owned C++ objects, arrays and normal lifecycle while retaining original mappings and historical findings; no asset/runtime acceptance claimed."}
void __cdecl load_palette() {
    Buffer buffer;
    Gamma gamma;
    PrefWinGammaCorrection = 0.01f * (static_cast<float>(prefs_get("Gamma Correction", 100, 0)));

    buffer.load_pcx("PALETTE.PCX", &g_PALETTE1, 0x0A, 0xEC);
    g_PALETTE2 = g_PALETTE1;
    gamma.exec(&g_PALETTE1, PrefWinGammaCorrection, 1);
}

// RECOVERY_LITERAL: v1 0x00684FE4 0x00684FF2 $SG60341 0x00451C50
// ORIGINAL: 0x00451C50 ?load_terrain@@YAXXZ 0x00451C50-0x0045370C;0x006550F9-0x0065513A BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Body451C50..45370C and cleanup6550F9..65513A construct two four-Sprite arrays then a Buffer, with reverse destruction and partial-construction unwind. The unused first array remains real. CRT initializer/exit evidence beside asset definitions determines their counts and extents, not adjacency.", "Original451CD2 sets TextureRasterKey before the first load;452BB7 reinitializes scratch100x62 after TER1.PCX. Both correct retained-seed omissions/order. All service results are ignored; no rollback or early return is invented.", "Five sheets drive163 Texture extracts,101 Sprite extracts and198 repeated recolors. Twelve get_pixel results publish their low bytes immediately into TerrainCoastPalette. Two conversions call the genuine five-argument source-remap Sprite::draw5E9D44, reading its key after scratch init/fill.", "Original452258 reads the bounded53-byte remap input6846F8..68472D. The palette offsets precede the matching mask rows in writable data. Source owns its mapping and type; CMake materializes only pinned data into ignored build context. No runtime access to the old executable is used.", "Rocky receiver order0,2,1,3; fungus banks15+15; wreck/fossil/nexus/resource/pod permutations follow original calls. Source grouping is not proof of the historical TU or cross-TU CRT order. Buffer::change_color and other existing callees retain separate structural debt. Preserve full seed git:276d612614085e5d57743cf8cc92903d9468e346:src/unrecovered/00451c50.cpp; no byte or runtime acceptance is claimed."], "reason": "Recover the complete terrain-sheet loader through genuine Texture, Sprite and Buffer owners, preserving asset ordering, shared palette publication and C++ lifetime."}
// TRIED: sim 0.94, 1704/1715 mnemonics (99.4%); first divergence is the missing `mov byte ptr[ebp-4],N` SEH local-unwind state byte the compiler writes between constructing locals and the first call - not reproduced since it falls out of the compiler's own bookkeeping for the `Sprite arr1[4]; Sprite arr2[4]; Buffer buf804;` RAII locals (matching the original's `??_L`/`??_M` array-constructor-iterator calls) rather than anything we write by hand. Every Texture::extract/Sprite::extract/ change_color loop (including the two 4x4 grids with the `ebx==3&&esi==3` skip, the register-relative `esi±0x2c` sprite-table walks, and the get_pixel/palette-remap blocks) is transcribed from the disassembly, not approximated.
void __cdecl load_terrain() {
    // Both four-Sprite arrays are constructed; only remapped[0] is used.
    Sprite unused[4];
    Sprite remapped[4];
    Buffer scratch;
    int i;
    int j;
    int row;
    int col;
    int x;
    int y;
    int n;
    unsigned char *coast;
    unsigned char remap[256];

    TextureRasterKey = 9;
    // RECOVERY_LITERAL: v1 0x00684FBC 0x00684FC8 $SG60230 0x00451C50
    PcxParseTemp1Surface.load_pcx("TEXTURE.PCX", 0, 10, 236);
    scratch.init(28, 28, 0, 0);
    Radius1Surface.extract(&PcxParseTemp1Surface, 1, 571, 56, 56, 0);
    GroundRadius2Texture.extract(&PcxParseTemp1Surface, 58, 571, 56, 56, 0);
    // Column-major fill of a 2x2 block: slots 0, 2, 1, 3.
    x = 1;
    for (i = 0; i < 2; ++i) {
        for (j = 0; j < 2; ++j) {
            PlanetRockySurfaces[j * 2 + i].extract(&PcxParseTemp1Surface, x, 1, 56, 56, 0);
            x += 57;
        }
    }
    for (i = 0, y = 79; i < 2; ++i, y += 57) {
        OceanGroundTextures[i].extract(&PcxParseTemp1Surface, 280, y, 56, 56, 0);
    }
    MaterialLandscapeFlatAridLand.extract(&PcxParseTemp1Surface, 1, 58, 56, 56, 0);
    for (x = 1, y = 115, row = 0; row < 4; ++row, y += 57, x = 1) {
        for (col = 0; col < 4; x += 57, ++col) {
            MoistLandLandscapeGround[row * 4 + col].extract(&PcxParseTemp1Surface, x, y, 56, 56, 0);
        }
    }
    for (x = 1, y = 343, row = 0; row < 4; ++row, y += 57, x = 1) {
        for (col = 0; col < 4; x += 57, ++col) {
            RainyLandMaterials[row * 4 + col].extract(&PcxParseTemp1Surface, x, y, 56, 56, 0);
        }
    }
    // 4x4 grid without its final cell.
    for (x = 526, y = 259, row = 0; row < 4; x = 526, y += 57, ++row) {
        for (col = 0; col < 4; x += 57, ++col) {
            if (row == 3 && col == 3) {
                break;
            }
            JungleLandMapSkins[row * 4 + col].extract(&PcxParseTemp1Surface, x, y, 56, 56, 0);
        }
    }
    TileTextureDuneLandOverlay.extract(&PcxParseTemp1Surface, 229, 1, 56, 56, 0);
    for (x = 768, y = 15, row = 0; row < 2; ++row, y += 57, x = 768) {
        for (col = 0; col < 4; x += 57, ++col) {
            g_SUNNY_MESA_TEXTURES[row * 4 + col].extract(&PcxParseTemp1Surface, x, y, 56, 56, 0);
        }
    }
    for (x = 775, y = 395, row = 0; row < 3; ++row, y += 57, x = 775) {
        for (col = 0; col < 3; x += 57, ++col) {
            RoadLandscapeTexs[row * 3 + col].extract(&PcxParseTemp1Surface, x, y, 56, 56, 0);
        }
    }
    for (x = 775, y = 566, row = 0; row < 3; ++row, y += 57, x = 775) {
        for (col = 0; col < 3; x += 57, ++col) {
            MagtubeMaterials[row * 3 + col].extract(&PcxParseTemp1Surface, x, y, 56, 56, 0);
        }
    }
    for (x = 280, y = 259, row = 0; row < 4; ++row, y += 57, x = 280) {
        for (col = 0; col < 4; x += 57, ++col) {
            RiverLandscapeTerrains[row * 4 + col].extract(&PcxParseTemp1Surface, x, y, 56, 56, 0);
        }
    }
    for (i = 0, x = 1; i < 3; ++i, x += 57) {
        TerrainMountPlanetTexs[i].extract(&PcxParseTemp1Surface, x, 628, 56, 56, 0);
    }
    for (i = 0, x = 1; i < 3; ++i, x += 57) {
        GarlandCraterPlanetTileTextures[i].extract(&PcxParseTemp1Surface, x, 685, 56, 56, 0);
    }
    // Two 4x4 grids without their final cells; the second bank starts at 15.
    for (x = 280, y = 516, row = 0; row < 4; x = 280, y += 57, ++row) {
        for (col = 0; col < 4; x += 57, ++col) {
            if (row == 3 && col == 3) {
                break;
            }
            FungusMaterials[row * 4 + col].extract(&PcxParseTemp1Surface, x, y, 56, 56, 0);
        }
    }
    for (x = 508, y = 516, row = 0; row < 4; x = 508, y += 57, ++row) {
        for (col = 0; col < 4; x += 57, ++col) {
            if (row == 3 && col == 3) {
                break;
            }
            FungusMaterials[15 + row * 4 + col].extract(&PcxParseTemp1Surface, x, y, 56, 56, 0);
        }
    }
    for (x = 775, y = 219, row = 0; row < 3; ++row, y += 57, x = 775) {
        for (col = 0; col < 3; x += 57, ++col) {
            FarmLandscapeTextures[row * 3 + col].extract(&PcxParseTemp1Surface, x, y, 56, 56, 0);
        }
    }
    for (x = 526, y = 6, row = 0; row < 4; ++row, y += 57, x = 526) {
        for (col = 0; col < 4; x += 57, ++col) {
            ForestTexs[row * 4 + col].extract(&PcxParseTemp1Surface, x, y, 56, 56, 0);
        }
    }

    // RECOVERY_LITERAL: v1 0x00684FC8 0x00684FD5 $SG60315 0x00451C50
    PcxParseTemp1Surface.load_pcx("RAINFALL.PCX", 0, 10, 236);
    pcx_sprite(&RainDoubleTileSymbols[0], 1, 52, 100, 100);
    remapped[0].extract(&PcxParseTemp1Surface, 265, 2, 333, 113, 56, 0);
    // Each sampled byte is stored before the next get_pixel call.
    coast = CoastPaletteValues;
    for (y = 344; y < 395; y += 17) {
        for (x = 130; x < 186; x += 14) {
            *coast++ = static_cast<unsigned char>(PcxParseTemp1Surface.get_pixel(x, y));
        }
    }
    for (i = 0; i < 256; ++i) {
        remap[i] = 0;
    }
    for (i = 0; i < 53; ++i) {
        remap[static_cast<unsigned char>(TerrainCoastRemapSource[i] + 10)] =
            static_cast<unsigned char>(i);
    }
    scratch.init(170, 60, 0, 0);
    remapped[0].draw(&scratch, remapped[0].transparent_index(), 0, 0, remap);
    RainfallSingleSquareMaterials[0].extract(&scratch, 0, 0, 56, 56, 0);
    RainfallSingleSquareMaterials[1].extract(&scratch, 57, 0, 56, 56, 0);
    const unsigned char nine_colors[9] = {211, 208, 41, 143, 116, 151, 206, 95, 192};
    remapped[0].extract(&PcxParseTemp1Surface, 265, 2, 254, 60, 60, 0);
    for (i = 0; i < 256; ++i) {
        remap[i] = 0;
    }
    for (i = 0; i < 9; ++i) {
        remap[static_cast<unsigned char>(nine_colors[i] + 10)] = static_cast<unsigned char>(i);
    }
    scratch.fill(9);
    remapped[0].draw(&scratch, remapped[0].transparent_index(), 0, 0, remap);
    OverlayRainfallSingleTileTileTexture.extract(&scratch, 0, 0, 60, 60, 0);

    // RECOVERY_LITERAL: v1 0x00684FD8 0x00684FE1 $SG60340 0x00451C50
    PcxParseTemp1Surface.load_pcx("glow.pcx", 0, 0, 256);
    pcx_sprite_100x62(&UiGlowImages[0], 1, 1);
    pcx_sprite_100x62(&UiGlowImages[1], 102, 1);
    PcxParseTemp1Surface.load_pcx("TER1WRECK.PCX", 0, 10, 236);
    pcx_sprite_100x62(&WreckUnityDebrisUiImages[13], 26, 21);
    pcx_sprite_100x62(&WreckUnityDebrisUiImages[10], 127, 21);
    pcx_sprite_100x62(&WreckUnityDebrisUiImages[14], 228, 21);
    pcx_sprite_100x62(&WreckUnityDebrisUiImages[6], 26, 84);
    pcx_sprite_100x62(&WreckUnityDebrisUiImages[7], 127, 84);
    pcx_sprite_100x62(&WreckUnityDebrisUiImages[8], 228, 84);
    pcx_sprite_100x62(&WreckUnityDebrisUiImages[5], 26, 147);
    pcx_sprite_100x62(&WreckUnityDebrisUiImages[0], 127, 147);
    pcx_sprite_100x62(&WreckUnityDebrisUiImages[1], 228, 147);
    pcx_sprite_100x62(&WreckUnityDebrisUiImages[4], 26, 210);
    pcx_sprite_100x62(&WreckUnityDebrisUiImages[3], 127, 210);
    pcx_sprite_100x62(&WreckUnityDebrisUiImages[2], 228, 210);
    pcx_sprite_100x62(&WreckUnityDebrisUiImages[12], 26, 273);
    pcx_sprite_100x62(&WreckUnityDebrisUiImages[9], 127, 273);
    pcx_sprite_100x62(&WreckUnityDebrisUiImages[11], 228, 273);
    pcx_sprite_100x62(&MarkerWreckUnityWreckageAltSprites[0], 329, 147);
    pcx_sprite_100x62(&MarkerWreckUnityWreckageAltSprites[1], 430, 147);
    pcx_sprite_100x62(&MarkerWreckUnityWreckageAltSprites[2], 329, 210);
    pcx_sprite_100x62(&MarkerWreckUnityWreckageAltSprites[3], 430, 210);
    pcx_sprite_100x62(&FossilFieldRidgeDrawings[5], 329, 21);
    pcx_sprite_100x62(&FossilFieldRidgeDrawings[0], 430, 21);
    pcx_sprite_100x62(&FossilFieldRidgeDrawings[1], 531, 21);
    pcx_sprite_100x62(&FossilFieldRidgeDrawings[4], 329, 84);
    pcx_sprite_100x62(&FossilFieldRidgeDrawings[3], 430, 84);
    pcx_sprite_100x62(&FossilFieldRidgeDrawings[2], 531, 84);
    // RECOVERY_LITERAL: v1 0x00684FF4 0x00684FFD $SG60342 0x00451C50
    PcxParseTemp1Surface.load_pcx("TER1.PCX", 0, 10, 236);
    scratch.init(100, 62, 0, 0);
    for (n = 0, x = 1; n < 3; ++n, x += 101) {
        pcx_sprite_100x62(&TerrainWhiteOrangeYellowCellTiles[n * 2], x, 447);
        pcx_sprite_100x62(&TerrainWhiteOrangeYellowCellTiles[n * 2 + 1], x, 579);
    }
    for (n = 0, x = 1; n < 3; ++n, x += 101) {
        pcx_sprite_100x62(&MapBottomLeftTileImages[n * 3], x, 510);
        pcx_sprite_100x62(&MapBottomLeftTileImages[n * 3 + 1], x, 642);
        pcx_sprite_100x62(&MapBottomLeftTileImages[n * 3 + 2], x, 705);
    }
    pcx_sprite_100x62(&TerrainUnusedAnimatedPictures2[1], 506, 1);
    pcx_sprite_100x62(&IfaceTerrainMineCel, 607, 64);
    pcx_sprite_100x62(&TerrainMiningPlatformShape, 506, 64);
    pcx_sprite_100x62(&TerSolarCollectorImage, 607, 127);
    pcx_sprite_100x62(&WorldTerrainTidalHarnessSprite, 506, 127);
    pcx_sprite_100x62(&SpriteTerrainTutorialBlank, 506, 190);
    pcx_sprite_100x62(&InterfaceTerrainKelpFarmPicture, 607, 190);
    pcx_sprite_100x62(&BunkerAnimSprite, 506, 316);
    pcx_sprite_100x62(&WorldAirbaseSprite, 607, 316);
    pcx_sprite_100x62(&MapSensorArrayTile, 708, 316);
    for (n = 0, y = 453; n < 5; ++n, y += 63) {
        pcx_sprite_100x62(&TerrainUnusedMapSprites1[n], 620, y);
        pcx_sprite_100x62(&PicturesUiTerrainSoilEnricher[n], 822, y);
        pcx_sprite_100x62(&IfaceTerrainFarmPictures[n], 923, y);
    }
    pcx_sprite_100x62(&CondenserIfaceSymbol, 506, 253);
    pcx_sprite_100x62(&UiLandEchelonMirrorSprite, 607, 253);
    pcx_sprite_100x62(&TerrainBoreholeBitmap, 708, 253);
    pcx_sprite_100x62(&TerrainBoreholeClusterSprite, 708, 190);
    pcx_sprite_100x62(&GraphicsTerrainLandmarkResource[4], 822, 253);
    pcx_sprite_100x62(&GraphicsTerrainLandmarkResource[5], 822, 190);
    pcx_sprite_100x62(&SmTerrainManifoldNexusIcons[3], 478, 632);
    pcx_sprite_100x62(&SmTerrainManifoldNexusIcons[2], 478, 695);
    pcx_sprite_100x62(&SmTerrainManifoldNexusIcons[4], 579, 632);
    pcx_sprite_100x62(&SmTerrainManifoldNexusIcons[0], 579, 695);
    pcx_sprite_100x62(&SmTerrainManifoldNexusIcons[5], 680, 632);
    pcx_sprite_100x62(&SmTerrainManifoldNexusIcons[1], 680, 695);
    for (n = 0, y = 253; n < 3; ++n, y += 63) {
        pcx_sprite_100x62(&LandSeaLandResourceSymbols[n * 4 + 2], 1, y);
        pcx_sprite_100x62(&LandSeaLandResourceSymbols[n * 4 + 3], 102, y);
        pcx_sprite_100x62(&LandSeaLandResourceSymbols[n * 4], 203, y);
        pcx_sprite_100x62(&LandSeaLandResourceSymbols[n * 4 + 1], 304, y);
    }
    // Pairs swapped: slots 1, 0, 3, 2, 5, 4.
    for (x = 418, n = 0; n < 6; x += 101, ++n) {
        pcx_sprite_100x62(&TerrainUnityPodInterfaceGraphics[(n / 2) * 2 + !(n & 1)], x, 379);
    }
    pcx_sprite_100x62(&AnimTerrainMonolithSprite, 304, 1);
    PcxParseTemp1Surface.close();
}

// RECOVERY_OBJECT: v4 0x00787E54 0x00787E60 ?TerrainCoastPalette@@3PAEA 0x00451C50 target ?CoastPaletteValues@@3PAEA
unsigned char CoastPaletteValues[12];

// ORIGINAL: 0x00453710 ?load_faction_art@@YAXH@Z 0x00453710-0x00453A17 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["historical retired seed src/unrecovered/00453710.cpp", "recovery/tasks/ambience-faction-art-owner-oct5.json", "pinned complete original spans; fresh native owner compilation and actual-source behavior controls"], "reason": "Complete semantic recovery through genuine source-owned members, globals and lifetime operations; retain original defects and historical obligations. Current byte restoration remains unfinished."}
// symbol    ?load_faction_art@@YAXH@Z
// Historical forwarder discovery (Git 380e4070, pending_bodies.cpp):
// read_faction/read_factions in init.cpp require this genuine out-of-line
// definition. The earlier temp.h function-pointer spelling emitted indirect
// calls instead of the original direct calls. Retain the real function ABI.
// TRIED: caching (Buffer*)0x798668 in a local `buf` (no change, still diverges at #7 push-vs-call in the prologue call setup).
void __cdecl load_faction_art(int faction_id) {
    colortables_init_faction(faction_id);

    Buffer &canvas = PcxParseTemp1Surface;
    clear();
    says(Players[faction_id].filename);
    says(".pcx");
    // The native test branches around the fallback on zero; a nonzero status
    // is the one path that attempts the stock faction sheet.
    if (canvas.load_pcx(StringTemp, nullptr, 10, 0xEC) != 0) {
        canvas.load_pcx("faction.pcx", nullptr, 10, 0xEC);
    }

    InfoFactionTextColors[faction_id] = canvas.get_pixel(4, 0x2E3);
    InfoFactionShadowColors[faction_id] = canvas.get_pixel(4, 0x2EB);
    ChatItemIdTable[faction_id] = canvas.get_pixel(4, 0x2F3);
    ChatShadowColors[faction_id] = canvas.get_pixel(4, 0x2FB);

    int code_x = 1;
    int code_y = 1;
    for (int set = 0; set < 2; ++set) {
        for (int column = 0; column < 3; ++column) {
            for (int row = 0; row < 4; ++row) {
                FactionsImagesTable[faction_id].base[set][row][column].extract(
                    &canvas, 9, code_x, code_y, 0x64, 0x4B, nullptr);
                code_x += 0x65;
            }
            code_y += 0x4C;
            code_x = 1;
        }
    }

    code_y = 0x1C9;
    for (int council_logo_index = 0; council_logo_index < 2;
         ++council_logo_index) {
        FactionsImagesTable[faction_id].council_logo[council_logo_index].extract(
            &canvas, 9, 1, code_y, 0x56, 0x48, nullptr);
        code_y += 0x49;
    }
    FactionsImagesTable[faction_id].council_small.extract(&canvas, 9, 0x58, 0x1C9, 0x60, 0x73, nullptr);
    FactionsImagesTable[faction_id].council_big.extract(&canvas, 9, 0xB9, 0x1C9, 0x76, 0x90, nullptr);
    FactionsImagesTable[faction_id].diplomacy.extract(&canvas, 9, 0x130, 0x1C9, 0x83, 0x9D, nullptr);
    FactionsImagesTable[faction_id].diplomacy_logo.extract(&canvas, 9, 0x1B4, 0x1C9, 0x41, 0x32, nullptr);
    FactionsImagesTable[faction_id].diplomacy_landscape.extract(&canvas, 9, 0x1F6, 0x1C9,
                                    0xE9, 0x7C, nullptr);
    FactionsImagesTable[faction_id].datalink.extract(&canvas, 9, 0x213, 1, 0xA4, 0xC6, nullptr);
    FactionsImagesTable[faction_id].report_logo[0].extract(&canvas, 9, 0x2BD, 1, 0x46, 0x46, nullptr);
    FactionsImagesTable[faction_id].report_logo[1].extract(&canvas, 9, 0x2BD, 0x48, 0x46, 0x46, nullptr);

    code_y = 1;
    Sprite *logo = FactionsImagesTable[faction_id].report_logo_small;
    for (; code_y < 0x5B; code_y += 0x1E, ++logo) {
        logo->extract(&canvas, 9, 0x304, code_y, 0x25, 0x1D, nullptr);
    }

    canvas.close();
}

// RECOVERY_OBJECT: v4 0x0076E590 0x0076E890 ?FactionBaseSprites@@3PAY2132PAVSprite@@A 0x00453A20 target ?FactionBaseSpritesSet@@3PAY2132PAVSprite@@A
Sprite *FactionBaseSpritesSet[MaxPlayerNum][2][4][3];

// ORIGINAL: 0x00453A20 ?load_bases@@YAXXZ 0x00453A20-0x00453A6A FILE BYTE_EXACT
// LEVER: the two fixed-address bindings renamed off their addresses.
//         0x0076E890 is caviar.cpp's g_VCTB_CAVIARDATA (now declared in
//         caviar.h, so the same address does not carry two names), which makes
//         the table it terminates the 0x300 bytes immediately in front of it.
//         0x0078E978 is what the table points into - general.cpp's
//         FactionArtGlobal_storage, 8 FactionArt elements of 0x65c - and the
//         strides say so: 0x2c per Sprite (24 of them = FactionArt::base[6][4],
//         the 0x420 row bound), 0x84 per three sprites, 0x65c per faction.
//         load_sprites (0x00455EB0), now source-owned below, walks the same table
//         with the same three strides, which corroborates both names
//         independently of this body.
// TRIED: the storage base spelled as a one-byte extern symbol, as a const
//         int, as a const pointer, and as the literal - all four measure the
//         same 13/26 here. The 25/26 the carried note records was scored
//         against 00453a20.cpp's OWN translation unit, whose scaffold
//         declarations differ; in this tree the wall is register ASSIGNMENT,
//         not the spelling of the binding: the image zeroes the outer
//         accumulator into EBX and keeps the table in EAX, this tree puts the
//         table in ECX and the inner 4-counter in EBX, so the accumulator's
//         `xor ebx, ebx` never appears at all.

void __cdecl load_bases() {
    for (int faction = 0; faction < MaxPlayerNum; ++faction) {
        for (int terrain = 0; terrain < 2; ++terrain) {
            for (int size = 0; size < 4; ++size) {
                for (int defense = 0; defense < 3; ++defense) {
                    FactionBaseSpritesSet[faction][terrain][size][defense] =
                        &FactionsImagesTable[faction].base[terrain][size][defense];
                }
            }
        }
    }
}

// ORIGINAL: 0x00453A70 ?load_box_sprites@@YAXXZ 0x00453A70-0x00453F6F BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Earlier observation in the retired donor/seed: Original453A70..453F6F and retained src/recovered/units/00453a70.cpp. Original455E35 calls this body from load_interface; that caller remains a separate unfinished startup dependency.", "Original453B43..453D4A advances three columns over seventeen rows, with 0x28-byte records and 0x588-byte mask buffers. Eight sprite pointers precede each current-mask get_pixel call; transparent masks publish null before close, and color7 follows either branch.", "Original453A82 loads interface.pcx. The complete body also extracts leading icons, popup edges/middle, tech arrows and six column-major new-tech icons, then closes the shared source canvas. Ignored return values remain ignored as in the original."], "reason": "The interface asset loader owns publication of 51 mutable shared panel-style records and populates existing Sprite/Buffer assets. Genuine member receivers replace the seed transcription's lost extraction and pixel-test receivers."}
void __cdecl load_box_sprites() {
    Buffer &canvas = PcxParseTemp1Surface;
    // Original ignores failure and continues the full publication sequence.
    // Original 0x453A82 names this 14-byte NUL-terminated literal.
    // RECOVERY_LITERAL: v1 0x00685014 0x00685022 $SG60408 0x00453A70
    canvas.load_pcx("interface.pcx", 0, 10, 236);
    extract_interface_box_sprite(AnimatedInterfaceLockSprites[0], 247, 71, 15, 19);
    extract_interface_box_sprite(AnimatedInterfaceLockSprites[1], 263, 71, 15, 19);
    extract_interface_box_sprite(g_IFACE_GREEN_RIGHT_ARROW_SPRITE[0], 615, 530, 16, 15);
    int arrow;
    int arrow_x;
    for (arrow = 0, arrow_x = 534; arrow < 3; ++arrow, arrow_x += 8) {
        extract_interface_box_sprite(MultiplayerComboArrowShapes[arrow], arrow_x, 537, 7, 13);
    }

    // Seventeen rows of three columns (51 styles). The edge column is
    // col * 39 + 8; the corner columns sit 7 left and 25 right of it. Each
    // column is written as its own col * 39 offset, as the Mac twin forms
    // them (one col * 39 product, then +1/+33/+8): a named edge local makes
    // the x + 25 induction start after the y + 32 one (0x00453B50).
    int row;
    int col;
    int y = 229;
    for (row = 0; row < 17; row++) {
    for (col = 0; col < 3; col++) {
        const int style = row * 3 + col;
        extract_interface_box_sprite(TopLeftPanelRimImages[style], col * 39 + 1, y, 6, 6);
        extract_interface_box_sprite(TopRightFrameBorderImages[style], col * 39 + 33, y, 6, 6);
        extract_interface_box_sprite(BottomLeftBoxBorderImages[style], col * 39 + 1, y + 32, 6, 6);
        extract_interface_box_sprite(BottomBoxRightBorderImages[style], col * 39 + 33, y + 32, 6, 6);
        extract_interface_box_sprite(TopBoxFrameArt[style], col * 39 + 8, y, 24, 6);
        extract_interface_box_sprite(LowerFrameBorderPieces[style], col * 39 + 8, y + 32, 24, 6);
        extract_interface_box_sprite(BoxLeftBorderImages[style], col * 39 + 1, y + 7, 6, 24);
        extract_interface_box_sprite(RightBoxRimPictures[style], col * 39 + 33, y + 7, 6, 24);

        BorderUiMaskBuffers[style].init(24, 24, 0, nullptr);
        canvas.copy(&BorderUiMaskBuffers[style], col * 39 + 8, y + 7, 0, 0, 24, 24);
        BoxKinds[style].corner0_ = &TopLeftPanelRimImages[style];
        BoxKinds[style].corner1_ = &TopRightFrameBorderImages[style];
        BoxKinds[style].corner2_ = &BottomLeftBoxBorderImages[style];
        BoxKinds[style].corner3_ = &BottomBoxRightBorderImages[style];
        BoxKinds[style].edge0_ = &TopBoxFrameArt[style];
        BoxKinds[style].edge1_ = &LowerFrameBorderPieces[style];
        BoxKinds[style].edge2_ = &BoxLeftBorderImages[style];
        BoxKinds[style].edge3_ = &RightBoxRimPictures[style];
        // This style's Buffer, not canvas. Pointer publication precedes the
        // pixel test; a transparent mask is cleared before close can observe it.
        if (BorderUiMaskBuffers[style].get_pixel(0, 0) == 9) {
            BoxKinds[style].mask_ = nullptr;
            BorderUiMaskBuffers[style].close();
        } else {
            BoxKinds[style].mask_ = &BorderUiMaskBuffers[style];
        }
        BoxKinds[style].mask_color_ = 7;
    }
    y += 39;
    }

    extract_interface_box_sprite(StdPopupsTopLeftIcon, 296, 711, 61, 44);
    extract_interface_box_sprite(IfaceStandardPopupTopMiddleImage, 358, 711, 61, 44);
    extract_interface_box_sprite(PopupTopRightPicture, 420, 711, 61, 44);
    extract_interface_box_sprite(WindowStandardDialogMiddleLeftImage, 296, 756, 61, 44);
    extract_interface_box_sprite(PopupCentreRightSprite, 420, 756, 61, 44);
    extract_interface_box_sprite(IfaceStandardDialogBottomLeftTile, 296, 801, 61, 44);
    extract_interface_box_sprite(PopupBottomMiddleSprite, 358, 801, 61, 44);
    extract_interface_box_sprite(PopupBottomRightSprite, 420, 801, 61, 44);
    StandardPopupMiddleImage.init(61, 44, 0, nullptr);
    canvas.copy(&StandardPopupMiddleImage, 358, 756, 0, 0, 61, 44);

    // The Mac counts the arrows (`cmpwi i, 3`, x = i * 8 + 140); an x-bound
    // loop starts the x induction before the sprite pointer (0x00453ED7).
    for (arrow = 0; arrow < 3; ++arrow) {
        extract_interface_box_sprite(TechTreeArrowsIcons[arrow], arrow * 8 + 140, 37, 7, 13);
    }
    // Unlike the style pool, these six slots are column-major.
    int tech_column;
    int tech_row;
    int tech_x;
    int tech_y;
    for (tech_x = 391, tech_y = 566, tech_column = 0; tech_column < 2;
         tech_x += 29, ++tech_column, tech_y = 566) {
        for (tech_row = 0; tech_row < 3; tech_y += 35, ++tech_row) {
            extract_interface_box_sprite(
                NewTechWin::tech_sprites_[tech_column * 3 + tech_row],
                tech_x, tech_y, 28, 34);
        }
    }
    canvas.close();
}

// RECOVERY_OBJECT: v4 0x0078D528 0x0078DD20 ?InterfaceBoxStyles@@3PAUBoxSpriteParams@@A 0x00453A70 target ?BoxKinds@@3PAUBoxSpriteParams@@A
BoxSpriteParams BoxKinds[51];

// RECOVERY_LITERAL: v1 0x00685024 0x0068502E $SG60446 0x00453F70
// ORIGINAL: 0x00453F70 ?load_flags@@YAXXZ 0x00453F70-0x00454261;0x0065513A-0x0065515A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"reason":"Recover the complete faction flag sprite loader with real local lifetimes and shared palette/asset owners.","evidence":["Original453F70..454261 and unwind65513A..65515A construct fourteen local Sprites and destroy successful constructions in reverse. UNITS extracts seven pairs at y700/731; FLAGS extracts the same locals at y1/32, with repeated recolors before each extraction.","Every faction receives fourteen copies from UNITS, each followed by foreground then shadow recoloring. FLAGS replaces only factions whose live Players.rule_flags contains RFLAG_ALIEN; no expansion-aware extra guard. Color entries are reloaded after the preceding service call.","The shared PCX buffer closes once on ordinary completion, not during local Sprite exception cleanup. All service return values are ignored. Existing empty placeholder and obsolete image-string aliases are replaced; separate original-only callers and asset startup remain unfinished."]}

void __cdecl load_flags() {
    // RECOVERY_LITERAL: v1 0x00685030 0x0068503A $SG60465 0x00453F70
    Sprite source[7][2];
    Buffer &sheet = PcxParseTemp1Surface;
    sheet.load_pcx("UNITS.PCX", 0, 10, 236);
    int kind;
    int frame;
    int faction;
    int x;
    for (x = 1, kind = 0; kind < 7; x += 24, ++kind) {
        pcx_sprite(&source[kind][0], x, 700, 23, 30);
        pcx_sprite(&source[kind][1], x, 731, 23, 30);
    }
    for (faction = 0; faction < 8; ++faction) {
        for (kind = 0; kind < 7; ++kind) {
            for (frame = 0; frame < 2; ++frame) {
                source[kind][frame].copy(&MarkerFlagsVehicleArt[faction * 14 + kind * 2 + frame]);
                int text_color = InfoFactionTextColors[faction];
                MarkerFlagsVehicleArt[faction * 14 + kind * 2 + frame].change_color(0x104, text_color);
                int shadow_color = InfoFactionShadowColors[faction];
                MarkerFlagsVehicleArt[faction * 14 + kind * 2 + frame].change_color(0x103, shadow_color);
            }
        }
    }
    sheet.load_pcx("FLAGS.PCX", 0, 10, 236);
    for (x = 1, kind = 0; kind < 7; x += 24, ++kind) {
        pcx_sprite(&source[kind][0], x, 1, 23, 30);
        pcx_sprite(&source[kind][1], x, 32, 23, 30);
    }
    for (faction = 0; faction < 8; ++faction) {
        // Original tests the rule bit directly, not the expansion-aware helper.
        if (Players[faction].rule_flags & RFLAG_ALIEN) {
            for (kind = 0; kind < 7; ++kind) {
                for (frame = 0; frame < 2; ++frame) {
                    source[kind][frame].copy(&MarkerFlagsVehicleArt[faction * 14 + kind * 2 + frame]);
                    int text_color = InfoFactionTextColors[faction];
                    MarkerFlagsVehicleArt[faction * 14 + kind * 2 + frame].change_color(0x104, text_color);
                    int shadow_color = InfoFactionShadowColors[faction];
                    MarkerFlagsVehicleArt[faction * 14 + kind * 2 + frame].change_color(0x103, shadow_color);
                }
            }
        }
    }
    sheet.close();
}

// RECOVERY_LITERAL: v1 0x00685058 0x00685062 $SG60519 0x00454270
// ORIGINAL: 0x00454270 ?load_vehicles@@YAXXZ 0x00454270-0x004547DB;0x0065515A-0x00655182 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Original454270..4547DB plus unwind65515A..655182 constructs Sprite[2] then a singleton, and destroys them in reverse including partial unwind. All are real even though apparently unused; the shared PCX buffer is not a local lifetime.", "XI is9x16 sprites, XF is4 pairs of8 with receiver indices16*row+column and +8, not seed pointer+0x98. Original CRT construction/destruction independently bounds each Sprite bank. Four sheets perform244 extracts,74 Buffer recolors and37354 pixel queries before load_flags.", "Original palette loop only updates faction0, publishing each of four get_pixel results immediately into distinct eight-color owners. Two UNITS.PCX strings have distinct original storage685024 and685058; named constant arrays preserve the identities without old-image access or forced literal pooling.", "UNITS rows populate chassis9..18 with1,7 or3 variants; marker defaults and repeated get_pixel calls follow original order. The vertical marker scan uses sourceX-2/-1, not seed sourceY. Final chassis0..8 marker-Y stores target slot1 at4546CC while X uses slot0; no normalization or omitted ignored probes.", "load_flags is called after all marker scans; it closes the shared buffer once, followed by two further closes here. Service errors are ignored as in the original and exceptions only destroy locals. Existing unfinished loader/callee/runtime work remains separate; no byte claim or whole asset-startup acceptance."], "reason": "Recover the complete vehicle asset loader through genuine Sprite banks, chassis marker fields and shared palette owners."}
void __cdecl load_vehicles() {
    // RECOVERY_LITERAL: v1 0x0068503C 0x00685043 $SG60489 0x00454270
    // RECOVERY_LITERAL: v1 0x00685044 0x0068504B $SG60507 0x00454270
    // RECOVERY_LITERAL: v1 0x0068504C 0x00685058 $SG60514 0x00454270
    // These apparently unused objects are real original lifetimes: two array
    // elements first, then a separate Sprite; exception cleanup reverses this.
    Sprite scratch[2];
    Sprite temporary;
    Buffer &sheet = PcxParseTemp1Surface;
    sheet.load_pcx("XI.PCX", 0, 0, 18);
    sheet.change_color(253, 255);
    int row;
    int chassis;
    int variant;
    int count;
    int x;
    int y;
    int marker_x;
    int marker_y;
    int source_y;
    int border_y;
    int faction;
    // The image keeps each sheet coordinate as its own induction variable
    // (x += 45, x += 102, ...) beside a separate down-counted loop index.
    // The column loops run on variant: the image stores its exit value
    // (8) to variant's home ahead of the XF loop (loopexitscan).
    for (x = 2, source_y = 2, row = 0; row < 9; source_y += 49, ++row, x = 2) {
        for (variant = 0; variant < 16; x += 45, ++variant) {
            LargeBoomVehicleSmallImages[row * 16 + variant].extract(
                &sheet, 255, x, source_y, 43, 47, 0);
        }
    }
    sheet.load_pcx("XF.PCX", 0, 0, 18);
    sheet.change_color(253, 255);
    for (x = 2, source_y = 2, row = 0; row < 4; source_y += 304, ++row, x = 2) {
        for (variant = 0; variant < 8; x += 102, ++variant) {
            SmallBoomUnitTerSprites[row * 16 + variant].extract(
                &sheet, 255, x, source_y, 100, 150, 0);
            SmallBoomUnitTerSprites[row * 16 + variant + 8].extract(
                &sheet, 255, x, source_y + 152, 100, 150, 0);
        }
    }
    sheet.load_pcx("PALETTE.PCX", 0, 10, 236);
    // The original's eight-iteration loop performs work only for faction 0.
    for (x = 580, faction = 0; faction < 8; ++faction) {
        if (faction == 0) {
            InfoFactionTextColors[faction] = sheet.get_pixel(x, 23);
            InfoFactionShadowColors[faction] = sheet.get_pixel(x, 31);
            ChatItemIdTable[faction] = sheet.get_pixel(x, 39);
            ChatShadowColors[faction] = sheet.get_pixel(x, 47);
            x += 8; // 454401 jumps past the advance
        }
    }
    sheet.load_pcx("UNITS.PCX", 0, 10, 236);

    // Chassis 0..8 are walked and skipped; the UNITS rows start at 9.
    for (chassis = 0; chassis < 19; ++chassis) {
        row = chassis - 9;
        // The image counts `row` (edx from -9, `lea eax,[edx+9]; cmp eax,9`
        // here and `cmp eax,0x13` at the latch, `cmp edx,9` for row == 9);
        // a `chassis < 9` test keeps chassis as the counter and folds the
        // tests into source_y (`cmp ecx,2`). The test reads row.
        if (row + 9 < 9) {
            continue;
        }
        source_y = 2 + row * 77;
        count = 1;
        if (source_y == 233) {
            count = 7;
        } else if (source_y == 79) {
            count = 7;
        } else if (source_y == 310) {
            count = 7;
        } else if (source_y == 387) {
            count = 7;
        } else if (source_y == 464) {
            count = 3;
        }
        for (variant = 0; variant < count; ++variant) {
            int source_x = 2 + variant * 102;
            if (row == 9) {
                source_x = 716;
                source_y = 233;
            }
            pcx_sprite_100x75(&WorldVehicleTiles[chassis * 8 + variant], source_x, source_y);
            Chassis[chassis].sprite_flag_y_off[variant] = 0;
            Chassis[chassis].sprite_flag_x_off[variant] = 0;
            Chassis[chassis].sprite_unk1_y_off[variant] = 0;
            Chassis[chassis].sprite_unk1_x_off[variant] = 0;
            Chassis[chassis].sprite_unk2_y_off[variant] = 157;
            Chassis[chassis].sprite_unk2_x_off[variant] = 157;
            Chassis[chassis].sprite_unk3_y_off[variant] = 157;
            Chassis[chassis].sprite_unk3_x_off[variant] = 157;
            for (x = 0; x < 100; ++x) {
                for (marker_y = source_y - 2; marker_y <= source_y - 1; ++marker_y) {
                    // The first probe's result is ignored, but its call is real.
                    sheet.get_pixel(source_x + x, marker_y - 1);
                    if (sheet.get_pixel(source_x + x, marker_y) == 5)
                        Chassis[chassis].sprite_flag_x_off[variant] = static_cast<unsigned char>(x);
                    if (sheet.get_pixel(source_x + x, marker_y) == 2)
                        Chassis[chassis].sprite_unk1_x_off[variant] = static_cast<unsigned char>(x);
                }
            }
            for (y = 0; y < 75; ++y) {
                for (marker_x = source_x - 2; marker_x <= source_x - 1; ++marker_x) {
                    if (sheet.get_pixel(marker_x, source_y + y) == 5)
                        Chassis[chassis].sprite_flag_y_off[variant] = static_cast<unsigned char>(y);
                    if (sheet.get_pixel(marker_x, source_y + y) == 2)
                        Chassis[chassis].sprite_unk1_y_off[variant] = static_cast<unsigned char>(y);
                }
            }
        }
    }
    for (border_y = 2, row = 0; row < 9; border_y += 77, ++row) {
        for (x = 0; x < 100; ++x) {
            for (y = border_y - 1; y <= border_y; ++y) {
                sheet.get_pixel(918 + x, y - 1);
                if (sheet.get_pixel(918 + x, y) == 5)
                    Chassis[row].sprite_flag_x_off[0] = static_cast<unsigned char>(x);
            }
        }
        for (y = 0; y < 75; ++y) {
            for (marker_x = 916; marker_x <= 917; ++marker_x) {
                if (sheet.get_pixel(marker_x, border_y + 1 + y) == 5) {
                    // 4546CC indexes with the variant left over from the
                    // chassis loop (1 after chassis 18's single variant).
                    // Preserve this original asymmetry; do not normalize to 0.
                    Chassis[row].sprite_flag_y_off[variant] = static_cast<unsigned char>(y);
                }
            }
        }
    }
    load_flags();
    sheet.close();
    sheet.close();
    // Automatic destructors: temporary first, then scratch[1], scratch[0].
    // On exceptions there is no compensating close of the shared Buffer.
}

// RECOVERY_LITERAL: v1 0x00685064 0x00685071 $SG60584 0x004547E0
// RECOVERY_LITERAL: v1 0x00685074 0x00685082 $SG60600 0x004547E0
// ORIGINAL: 0x004547E0 ?load_icons@@YAXXZ 0x004547E0-0x00454D0C BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Earlier observation in the retired donor/seed: Full original4547E0..454D0C and retained seed src/recovered/units/004547e0.cpp establish the single no-argument loader, three sheet loads, recolor pairs before every extraction, all receivers/rectangles and unconditional terminal close.", "All service results are ignored. Original454B04 resets the arrow-column coordinate to104 before filler extraction. Menu and checkbox receivers belong to existing arrays, including checkbox element1 rather than separate75AF94 storage.", "Original per-asset CRT constructors/teardowns independently establish element counts and44-byte stride. Existing load_sprites startup and raw caption-icon publisher are separate unfinished ownership dependencies, not proof supplied by this binding."], "reason": "Complete original icon-sheet loader uses the existing shared PCX Buffer and thirteen existing Sprite groups. Recover ordinary C++ object/array accesses without original-address aliases or replacement assets."}
void __cdecl load_icons() {
    Buffer &buffer = PcxParseTemp1Surface;
    int source_x;
    int source_y;
    int row;
    int column;

    // Pinned sheet literals 685064 and 685084 accompany the separately
    // source-owned wreck-sheet array. All loads use palette 0, base 10, count 236.
    // There is no DirectDraw guard here, unlike load_cursors.
    buffer.load_pcx("NEWICONS.PCX", 0, 10, 236);
    source_y = 13;
    for (row = 0; row < 4; ++row) {
        source_x = 1;
        for (column = 0; column < 4; ++column) {
            pcx_sprite(&TerIconSprites[row * 4 + column], source_x, source_y, 22, 22);
            source_x += 23;
        }
        source_y += 23;
    }

    pcx_sprite(&NullYieldTerSprite, 1, 174, 22, 22);

    source_y = 220;
    for (row = 0; row < 2; ++row) {
        pcx_sprite(&UiPeaceSignIcons[row], 1, source_y, 22, 22);
        source_y += 23;
    }

    source_y = 304;
    for (row = 0; row < 4; ++row) {
        source_x = 174;
        for (column = 0; column < 8; ++column) {
            pcx_sprite(&ResourceIfaceImages[row * 8 + column], source_x, source_y, 40, 40);
            source_x += 41;
        }
        source_y += 41;
    }
    buffer.load_pcx("TER1WRECK.PCX", 0, 10, 236);
    pcx_sprite(&RedAlFacePic, 768, 148, 28, 42);

    // RECOVERY_LITERAL: v1 0x00685084 0x0068508E $SG60601 0x004547E0
    buffer.load_pcx("ICONS.PCX", 0, 10, 236);
    pcx_sprite_100x50(&TileSquareUiIcon, 1, 1);

    pcx_sprite(&SmallRedMaleHeadTile, 46, 303, 33, 30);

    source_x = 104;
    source_y = 1;
    for (row = 0; row < 4; ++row) {
        for (column = 0; column < 3; ++column) {
            pcx_sprite(&g_SCROLL_BAR_ARROW_ICON_SPRITES[row * 3 + column], source_x, source_y, 24, 24);
            source_x += 25;
        }
        source_y += 25;
        source_x = 104;
    }

    // Original EDI is reset to 104 after the final arrow row; the filler
    // source X is not the previous row's final icon or its one-past position.
    pcx_sprite(&ScrollBarFillerCels, source_x, 101, 18, 18);

    source_x = 192;
    source_y = 1;
    for (row = 0; row < 4; ++row) {
        for (column = 0; column < 3; ++column) {
            pcx_sprite(&UiScrollBarSmallArrowsIcons[row * 3 + column], source_x, source_y, 10, 10);
            source_x += 11;
        }
        source_y += 11;
        source_x = 192;
    }

    pcx_sprite(&ScrollBarSmFillerDrawing, 225, 1, 10, 10);

    source_x = 320;
    for (column = 0; column < 4; ++column) {
        pcx_sprite(&SilverMenuTiles[column], source_x, 1, 15, 15);
        source_x += 16;
    }

    pcx_sprite(&SilverCheckboxAnimatedPictures[0], 320, 20, 16, 16);

    pcx_sprite(&SilverCheckboxAnimatedPictures[1], 337, 20, 16, 16);

    // Every service result above is deliberately ignored, including failed
    // loads and extractions. Close occurs only after all 86 extraction attempts.
    buffer.close();
}

// ORIGINAL: 0x00454D10 ?load_misc@@YAXXZ 0x00454D10-0x00454FB6 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Earlier observation in the retired donor/seed: historical seed:src/recovered/units/00454d10.cpp", "task:asset-startup-loader-owner", "Native229 init receivers:89 tech,70 facility,64 project and6 battle Sprites;44-byte element stride; facility34..64 x prefix and >64 index-31; native files/dimensions/order. Existing Sprite storage is constructed in this owner, not original-address aliases."], "reason": "Recover the complete asset loader through source-owned C++ objects, arrays and normal lifecycle while retaining original mappings and historical findings; no asset/runtime acceptance claimed."}
void __cdecl load_misc() {
    int index;
    char number[80];
    char second_number[80];

    for (index = 0; index < 89; ++index) {
        clear();
        says("techs\\tech0");
        if (index < 10) {
            says("0");
        }
        itoa(index, number, 10);
        says(number);
        WorldTechnologySymbols[index].init(StringTemp, 0, 0);
        WorldTechnologySymbols[index].iWidth_ = 0xD7;
        WorldTechnologySymbols[index].iHeight_ = 0xD7;
    }

    for (index = 0; index < 70; ++index) {
        clear();
        says("facs\\");
        if (index >= 34 && index <= 64) {
            says("x");
        }
        says("fac0");
        if (index < 10) {
            says("0");
        }
        if (index > 64) {
            itoa(index - 0x1F, number, 10);
            says(number);
        } else {
            itoa(index, second_number, 10);
            says(second_number);
        }
        FacilityTerGraphics[index].init(StringTemp, 0, 0);
        FacilityTerGraphics[index].iWidth_ = 0xD7;
        FacilityTerGraphics[index].iHeight_ = 0xD7;
    }

    for (index = 0; index < 64; ++index) {
        clear();
        says("projs\\proj0");
        if (index < 10) {
            says("0");
        }
        itoa(index, second_number, 10);
        says(second_number);
        SecretProjMapShapes[index].init(StringTemp, 0, 0);
        SecretProjMapShapes[index].iWidth_ = 0xD7;
        SecretProjMapShapes[index].iHeight_ = 0xD7;
    }

    SmallBattleMindWormSprite.init("btwrm.pcx", 0, 0);
    SmallBattleMindWormSprite.iWidth_ = 0x60;
    SmallBattleMindWormSprite.iHeight_ = 0x73;
    WorldBattleIsleDeepTile.init("btisl.pcx", 0, 0);
    WorldBattleIsleDeepTile.iWidth_ = 0x60;
    WorldBattleIsleDeepTile.iHeight_ = 0x73;
    BattleLocustsChironWorldPicture.init("btchi.pcx", 0, 0);
    BattleLocustsChironWorldPicture.iWidth_ = 0x60;
    BattleLocustsChironWorldPicture.iHeight_ = 0x73;
    CombatFungalTowerFrame.init("BTfungtow.pcx", 0, 0);
    CombatFungalTowerFrame.iWidth_ = 0x60;
    CombatFungalTowerFrame.iHeight_ = 0x73;
    BattleSporeLauncherIfaceImage.init("BTsporlnch.pcx", 0, 0);
    BattleSporeLauncherIfaceImage.iWidth_ = 0x60;
    BattleSporeLauncherIfaceImage.iHeight_ = 0x73;
    AttackSealurkSmallIcon.init("BTsealrk.pcx", 0, 0);
    AttackSealurkSmallIcon.iWidth_ = 0x60;
    AttackSealurkSmallIcon.iHeight_ = 0x73;
}

// RECOVERY_LITERAL: v1 0x00685128 0x00685135 $SG60672 0x00454FC0
// RECOVERY_LITERAL: v1 0x0068511C 0x00685127 $SG60654 0x00454FC0
// RECOVERY_LITERAL: v1 0x00685138 0x00685145 $SG60695 0x00454FC0
// ORIGINAL: 0x00454FC0 ?load_cursors@@YAXXZ 0x00454FC0-0x004553F3 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["image:0x00454FC0-0x004553F3 complete body; 0x00454FC6 reads DirectDraw state and skips on nonnull.", "image:0x00455006-0x00455049 scans 32 samples in each axis, including vertical row32; 0x00455099-0x0045509F publishes the last marker only after extraction.", "image:0x0045512E and 0x004551FB advance human receiver by four Sprite objects for the second variant. Original initializer/destructor loops at 0x0044F420-0x0044F693 independently establish citizen array extents.", "image:0x0068511C,0x00685128,0x00685138 contain independently inspected bounded filename strings CURSOR.PCX, NEWICONS.PCX and ALIENCIT.PCX."], "reason": "Populate genuine cursor and citizen Sprite arrays from the three asset sheets, preserving hotspot scanning, extraction order and original mode/failure behavior."}
void __cdecl load_cursors() {
    if (BufferDirectDraw) {
        return;
    }

    PcxParseTemp1Surface.load_pcx("CURSOR.PCX", 0, 10, 236);
    int x = 1;
    for (int cursor = 0; cursor < 12; ++cursor) {
        int hot_y = 0;
        int hot_x = 0;
        for (int column = 0; column < 32; ++column) {
            if (PcxParseTemp1Surface.get_pixel(x + column, 0) == 5) {
                hot_x = column;
            }
        }
        for (int row = 0; row < 32; ++row) {
            if (PcxParseTemp1Surface.get_pixel(x - 1, row + 1) == 5) {
                hot_y = row;
            }
        }
        pcx_sprite(&Cursors[cursor], x, 1, 32, 32);
        CursorHotspotX[cursor] = hot_x;
        CursorHotspotY[cursor] = hot_y;
        x += 33;
    }

    PcxParseTemp1Surface.load_pcx("NEWICONS.PCX", 0, 10, 236);
    x = 1;
    int mood;
    int specialist;
    for (mood = 0; mood < 4; ++mood) {
        for (int variant = 0; variant < 2; ++variant) {
            pcx_sprite(&CitizenLargeCursorSprites[mood + 4 * variant], x, 501, 38, 48);
            x += 39;
        }
    }
    for (specialist = 0; specialist < 7; ++specialist) {
        pcx_sprite(&SpecialistLargeCursorAnimatedSprites[specialist], x, 501, 38, 48);
        x += 39;
    }

    x = 44;
    for (mood = 0; mood < 4; ++mood) {
        for (int variant = 0; variant < 2; ++variant) {
            pcx_sprite(&CitizenSmallPointerSprites[mood + 4 * variant], x, 458, 30, 38);
            x += 31;
        }
    }
    for (specialist = 0; specialist < 7; ++specialist) {
        pcx_sprite(&SpecialistMiniCursorGraphics[specialist], x, 458, 30, 38);
        x += 31;
    }

    PcxParseTemp1Surface.load_pcx("ALIENCIT.PCX", 0, 10, 236);
    x = 1;
    for (mood = 0; mood < 4; ++mood) {
        pcx_sprite(&AlienPopSmallCursorSymbols[mood], x, 1, 30, 38);
        x += 31;
    }
    for (specialist = 0; specialist < 7; ++specialist) {
        pcx_sprite(&MapAlienSpecialistSmallCursorGraphics[specialist], x, 1, 30, 38);
        x += 31;
    }

    x = 1;
    for (mood = 0; mood < 4; ++mood) {
        pcx_sprite(&AlienCitizenLargePointerPictures[mood], x, 41, 38, 48);
        x += 39;
    }
    for (specialist = 0; specialist < 7; ++specialist) {
        pcx_sprite(&MapAlienSpecialistBigCursorPictures[specialist], x, 41, 38, 48);
        x += 39;
    }
    PcxParseTemp1Surface.close();
}

// RECOVERY_LITERAL: v1 0x00685150 0x00685157 $SG60712 0x00455400
// RECOVERY_LITERAL: v1 0x00685168 0x0068516F $SG60727 0x00455400
// RECOVERY_LITERAL: v1 0x00685148 0x00685150 $SG60711 0x00455400
// RECOVERY_LITERAL: v1 0x00685158 0x00685165 $SG60726 0x00455400
// ORIGINAL: 0x00455400 ?load_cycling@@YAXXZ 0x00455400-0x004554C0 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["45540F guards both sections; 455432..45546B read three cycle arguments and call Palette init/start in order; 45547C..4554B9 accept ASCII-digit-led ocean lines with an eighty-entry bound and one trailing read. The retained seed and exact startup table remain available."], "reason": "The original ordered configuration loader owns palette cycle setup and writes the shared eighty-entry ocean shade table consumed by terrain generation."}
// TRIED: nothing ruled out; landed at MISMATCH #50 (deep, near the second text_open/do-while), for-loop + do-while over text_get/text_item_number, Palette::init_cycle/start_cycle on the fixed g_0094c590 object
void __cdecl load_cycling() {
    if (text_open("system", "cycling") != 0) {
        return;
    }
    text_get();
    const int count = text_item_number();
    for (int cycle = 0; cycle < count; ++cycle) {
        text_get();
        const int first = text_item_number();
        const int colors = text_item_number();
        const unsigned long interval =
            static_cast<unsigned int>(text_item_number());
        const int palette_first = static_cast<int>(static_cast<unsigned int>(first) + 10u);
        g_PALETTE1.init_cycle(cycle, palette_first, colors, interval);
        g_PALETTE1.start_cycle(cycle);
    }
    if (text_open("system", "oceanoffsets") != 0) {
        return;
    }
    int offset = 0;
    for (char *line = text_get(); line != 0; line = text_get()) {
        if (offset >= 80) {
            break;
        }
        if (*line >= '0' && *line <= '9') {
            OceanDetailShade[offset++] = text_item_number();
        }
        // The original reads another line after the eightieth accepted
        // value, before the next iteration checks the table boundary.
    }
}

/*
Purpose: Paint a window caption's text through the caller's canvas, honouring
         the caption alignment flags, then restore the canvas clip.

         The receiver is the window being captioned; the guard at entry
         declines to paint the process-wide climate window, whose caption is
         drawn by its own owner.
// ORIGINAL: 0x004554C0 ?def_caption_draw@@YAHPAUGraphicWin@@PADPAUBuffer@@@Z 0x004554C0-0x00455606 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Original4554C0..455606; retired seed git:da8a4b7f:src/unrecovered/004554c0.cpp records the same identity and spans with its historical register-schedule TRIED note (kept below).", "The receiver state is Win's protected caption block (style word 0x98, font 0xF8, four text colours 0x104..0x110), GraphicWin's private frame sprites 0x9DC/0x9E8 with their +0x20/+0x24 offsets, and Buffer's protected rect1_ at 0x30: all spelled as documented offsets because this free painter is not a member or friend of those classes.", "0x008E9F60 is worldwin.h's WorldClimateWorldWin. All five callees are buffer.cpp's set_clip/set_font/set_text_color/write_l/write_cent_l/write_right_l overloads."], "reason": "Coverage transcription of the free caption painter with typed receivers; the emitted name spells class GraphicWin where the catalogue wrote the struct tag."}
// symbol    ?def_caption_draw@@YAHPAVGraphicWin@@PADPAVBuffer@@@Z
// TRIED: the four locals (local_14/local_10/local_c/local_8, adjacent on the stack in that order) are exactly a RECT (left, top, right, bottom) in memory order, so assigning through a local RECT was tried directly - it compiles but the register-save schedule differs (rebuilt saves ebx/edi immediately, the original defers them past both early-exit guards). Best reached: MISMATCH, edit_count 25, 317 bytes vs 326, mnemonic similarity ~0.73.
Return Value: the restored set_clip verdict
Status: Coverage transcription - unclaimed body
*/
int __cdecl def_caption_draw(GraphicWin *window, char *text, Buffer *canvas) {
    // The pinned climate-window and null-text exits jump straight to the
    // shared epilogue and leave EAX unspecified; redraw_nc_buffer ignores
    // the callback result. The caption works on Buffer+0x30 (rect2_).
    if (window != &WorldClimateWorldWin && text != 0) {
        RECT area = canvas->rect2_;
        area.left += 0x23 + window->frame_left_->left_offset();
        area.right -= 0x28;
        area.top += 0xB + window->frame_top_->top_offset();
        area.bottom -= 0xC;

        canvas->set_text_color(window->caption_color1_, window->caption_color2_,
                               window->caption_color3_, window->caption_color4_);
        canvas->set_font(window->window_font_, 0, 0, 0);
        canvas->set_clip(&area);

        if ((window->iFlags_ & 0x10000) != 0) {
            canvas->write_l(text, &area, strlen(text));
        } else if ((window->iFlags_ & 0x40000) != 0) {
            canvas->write_right_l(text, &area, strlen(text));
        } else {
            canvas->write_cent_l(text, &area, strlen(text));
        }
        return canvas->set_clip(&canvas->rect2_);
    }
}

// These metric cells lie in the game's .data among interface_assets' own
// objects (0x00759E20..0x007ACF04), not in Jackal's; jackal/sprite.h keeps
// their declarations visible to the Win/Sprite consumers.
// Independent DWORD geometry outputs from load_interface (0x455610).
// At 455Bxx the original sums frame sprite bounds for the caption/border
// and subtracts bottom sprite bounds. popups_normal copies these into the
// corresponding Win defaults. Their initial image storage is zero; the
// recovered producer supplies measured frame geometry, not fallback values.
// RECOVERY_OBJECT: v4 0x0075ADE8 ?InterfaceCaptionHeight@@3HA target ?CaptionSize@@3HA
int CaptionSize;         // 0x0075ADE8
// RECOVERY_OBJECT: v4 0x00759E20 ?InterfaceBorderThickness@@3HA target ?GuiRimThickness@@3HA
int GuiRimThickness;       // 0x00759E20
// RECOVERY_OBJECT: v4 0x00779644 ?InterfaceBottomBorderThickness@@3HA target ?BottomFrameThickness@@3HA
int BottomFrameThickness; // 0x00779644
// Other independent DWORD outputs published by 455B1F..455C55. These
// formulas are frame measurements; no containing allocation is asserted.
// RECOVERY_OBJECT: v4 0x0079A5E4 ?InterfaceAltCaptionHeight@@3HA target ?InterfaceTitleAltHeight@@3HA
int InterfaceTitleAltHeight;          // 0x0079A5E4
// RECOVERY_OBJECT: v4 0x007ACD2C ?InterfaceAltBorderThickness@@3HA target ?InterfaceAltThicknessEdge@@3HA
int InterfaceAltThicknessEdge;        // 0x007ACD2C
// RECOVERY_OBJECT: v4 0x0076DC90 ?InterfaceAltBottomBorderThickness@@3HA target ?InterfaceAlternateLowerWidthBorder@@3HA
int InterfaceAlternateLowerWidthBorder;  // 0x0076DC90
// RECOVERY_OBJECT: v4 0x00791D60 ?InterfaceThirdCaptionHeight@@3HA target ?ThirdInterfaceCaptionSize@@3HA
int ThirdInterfaceCaptionSize;        // 0x00791D60
// RECOVERY_OBJECT: v4 0x007ACF04 ?InterfaceThirdBottomBorderThickness@@3HA target ?InterfaceThirdLowerBorderThickness@@3HA
int InterfaceThirdLowerBorderThickness;// 0x007ACF04
// RECOVERY_OBJECT: v4 0x0077970C ?InterfaceFourthBorderThickness@@3HA target ?FourthInterfaceRimThickness@@3HA
int FourthInterfaceRimThickness;     // 0x0077970C
// RECOVERY_OBJECT: v4 0x007ACE78 ?InterfaceFourthBottomBorderThickness@@3HA target ?InterfaceQuaternaryBottomBorderSize@@3HA
int InterfaceQuaternaryBottomBorderSize;// 0x007ACE78
// RECOVERY_OBJECT: v4 0x0076DC8C ?InterfaceDefaultMetric@@3HA target ?WindowDefaultMetric@@3HA
int WindowDefaultMetric;             // 0x0076DC8C
// RECOVERY_OBJECT: v4 0x0078DD7C ?InterfaceTopLeftMetric@@3HA target ?TopLeftMeasure@@3HA
int TopLeftMeasure;             // 0x0078DD7C
// RECOVERY_OBJECT: v4 0x0078A30C ?InterfaceMidRightMetric@@3HA target ?MidRightExtentValues@@3HA
int MidRightExtentValues;            // 0x0078A30C

// The frame pieces on iface.pcx have one-pixel gutters.
enum InterfaceFrame {
    FrameLeftX = 547, FrameLeftWidth = 77,
    FrameCenterX = FrameLeftX + FrameLeftWidth + 1, FrameCenterWidth = 36,
    FrameRightX = FrameCenterX + FrameCenterWidth + 1, FrameRightWidth = 61,
    FrameTopY = 38, FrameTopHeight = 66,
    FrameMiddleY = FrameTopY + FrameTopHeight + 1, FrameMiddleHeight = 38,
    FrameBottomY = FrameMiddleY + FrameMiddleHeight + 1, FrameBottomHeight = 41,
    NonCaptionY = 195, NonCaptionHeight = 31,
    NonCaptionLeftWidth = 35,
    NonCaptionCenterX = FrameLeftX + NonCaptionLeftWidth + 1, NonCaptionCenterWidth = 48,
    NonCaptionRightX = NonCaptionCenterX + NonCaptionCenterWidth + 1, NonCaptionRightWidth = 36
};

enum BaseButtonPiece {
    FirstRowLeft = 18, FirstRowCenter, FirstRowRight,
    SecondRowLeft, SecondRowCenter, SecondRowRight,
    ThirdRowLeft, ThirdRowCenter, ThirdRowRight
};

enum InterfaceSwatches { SwatchX = 931, SwatchStartY = 2, SwatchStep = 11, SwatchCount = 10 };

// ORIGINAL: 0x00455610 ?load_interface@@YAXH@Z 0x00455610-0x00455E41 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["source:src/unrecovered/00455610.cpp: retained original spans and seed history", "source:recovery/tasks/popup-font-configuration-owner-closure.json: coordinator-authorized ownership scope", "manual: independent frozen C++ review of original callback, font style order, palette, geometry and sprite assignments", "compiler:build/recovery/popup-font-physical-emission.json;build/recovery/interface-producer-physical.json: actual emitted symbols in both historical flag sets"], "reason": "Original-backed real font/default producer and consumer closure through source-owned storage and C++ classes; preserves seed extents and historical matching obligations without granting a new claim."}
// symbol    ?load_interface@@YAXH@Z
void __cdecl load_interface(int mode) {
    Buffer &canvas = PcxParseTemp1Surface;
    GraphicWin::default_caption_draw_ = &def_caption_draw;
    canvas.load_pcx("iface.pcx", 0, 10, 0xEC);
    int y = SwatchStartY;
    for (int i = 0; i < SwatchCount; ++i, y += SwatchStep)
        IfaceColorTable[i] = canvas.get_pixel(SwatchX, y);

    canvas.change_color(0x108, 0x109);
    pcx_sprite(&InterfaceGeneralWindowTopLeftGlyph, FrameLeftX, FrameTopY, FrameLeftWidth, FrameTopHeight);
    pcx_sprite(&IfaceMainWindowTopRightSprite, FrameRightX, FrameTopY, FrameRightWidth, FrameTopHeight);
    pcx_sprite(&InterfaceCommonWindowBottomLeftTile, FrameLeftX, FrameBottomY, FrameLeftWidth, FrameBottomHeight);
    pcx_sprite(&InterfaceGeneralWindowsLowerRightSprite, FrameRightX, FrameBottomY, FrameRightWidth, FrameBottomHeight);
    pcx_sprite(&InterfaceGeneralWindowUpperMiddleImage, FrameCenterX, FrameTopY, FrameCenterWidth, FrameTopHeight);
    pcx_sprite(&InterfaceCommonWindowLowerMiddleSprite, FrameCenterX, FrameBottomY, FrameCenterWidth, FrameBottomHeight);
    pcx_sprite(&IfaceGeneralPanelMiddleLeftPicture, FrameLeftX, FrameMiddleY, FrameLeftWidth, FrameMiddleHeight);
    pcx_sprite(&InterfaceGeneralWindowMiddleRightCel, FrameRightX, FrameMiddleY, FrameRightWidth, FrameMiddleHeight);
    pcx_sprite(&g_IFACE_GENERAL_WINDOWS_NONCAP_LEFT_SPRITE, FrameLeftX, NonCaptionY, NonCaptionLeftWidth, NonCaptionHeight);
    pcx_sprite(&g_IFACE_GENERAL_WINDOWS_NONCAP_MID_SPRITE, NonCaptionCenterX, NonCaptionY, NonCaptionCenterWidth, NonCaptionHeight);
    pcx_sprite(&IfaceGeneralWindowsUncaptionedRightIcon, NonCaptionRightX, NonCaptionY, NonCaptionRightWidth, NonCaptionHeight);

    NCSprites defaults;
    defaults.top_left = &InterfaceGeneralWindowTopLeftGlyph;
    defaults.top_right = &IfaceMainWindowTopRightSprite;
    defaults.bottom_left = &InterfaceCommonWindowBottomLeftTile;
    defaults.bottom_right = &InterfaceGeneralWindowsLowerRightSprite;
    defaults.top = &InterfaceGeneralWindowUpperMiddleImage;
    defaults.left = &IfaceGeneralPanelMiddleLeftPicture;
    defaults.bottom = &InterfaceCommonWindowLowerMiddleSprite;
    defaults.right = &InterfaceGeneralWindowMiddleRightCel;
    defaults.noncaption_middle = &g_IFACE_GENERAL_WINDOWS_NONCAP_MID_SPRITE;
    defaults.noncaption_left = &g_IFACE_GENERAL_WINDOWS_NONCAP_LEFT_SPRITE;
    defaults.noncaption_right = &IfaceGeneralWindowsUncaptionedRightIcon;
    GraphicWin::set_def_nc_sprites(&defaults);
    GraphicWin::load_all_nc_sprites_from_defs();

    // These are borrowed entries into BasePop's default button rows.
    BasePopDefaultBlock31E8[0] = &IfaceBasewinGraphics[FirstRowLeft];
    BasePopDefaultBlock31E8[1] = &IfaceBasewinGraphics[SecondRowLeft];
    BasePopDefaultBlock31E8[2] = &IfaceBasewinGraphics[ThirdRowLeft];
    BasePopDefaultBlock31F4[0] = &IfaceBasewinGraphics[FirstRowRight];
    BasePopDefaultBlock31F4[1] = &IfaceBasewinGraphics[SecondRowRight];
    BasePopDefaultBlock31F4[2] = &IfaceBasewinGraphics[ThirdRowRight];
    BasePopDefaultBlock31D0[0] = &IfaceBasewinGraphics[FirstRowCenter];
    BasePopDefaultBlock31D0[1] = &IfaceBasewinGraphics[SecondRowCenter];
    BasePopDefaultBlock31D0[2] = &IfaceBasewinGraphics[ThirdRowCenter];
    PushButtonDefaults[4] = &IfaceBasewinGraphics[FirstRowLeft];
    PushButtonDefaults[13] = &IfaceBasewinGraphics[ThirdRowLeft];
    PushButtonDefaults[2] = &IfaceBasewinGraphics[FirstRowCenter];
    PushButtonDefaults[11] = &IfaceBasewinGraphics[ThirdRowCenter];
    PushButtonDefaults[5] = &IfaceBasewinGraphics[FirstRowRight];
    PushButtonDefaults[14] = &IfaceBasewinGraphics[ThirdRowRight];
    PushButtonDefaults[6] = 0;
    PushButtonDefaults[15] = 0;
    PushButtonDefaults[7] = 0;
    PushButtonDefaults[16] = 0;
    PushButtonDefaults[3] = 0;
    PushButtonDefaults[12] = 0;
    PushButtonDefaults[0] = 0;
    PushButtonDefaults[9] = 0;
    PushButtonDefaults[1] = 0;
    PushButtonDefaults[10] = 0;
    PushButtonDefaults[8] = 0;
    PushButtonDefaults[17] = 0;
    // Mac witness order: the FlatButton defaults as one block, then the three
    // constant metrics, then the sprite-derived ones (18 -> 5 fe rows).
    FlatButtonDefaultTopLeft[0] = &IfaceBasewinGraphics[FirstRowLeft];
    FlatButtonDefaultTopLeft[1] = &IfaceBasewinGraphics[SecondRowLeft];
    FlatButtonDefaultTopLeft[2] = &IfaceBasewinGraphics[ThirdRowLeft];
    FlatButtonDefaultTopTiles[0] = &IfaceBasewinGraphics[FirstRowCenter];
    FlatButtonDefaultTopTiles[1] = &IfaceBasewinGraphics[SecondRowCenter];
    FlatButtonDefaultTopTiles[2] = &IfaceBasewinGraphics[ThirdRowCenter];
    FlatButtonDefaultTopRight[0] = &IfaceBasewinGraphics[FirstRowRight];
    FlatButtonDefaultTopRight[1] = &IfaceBasewinGraphics[SecondRowRight];
    FlatButtonDefaultTopRight[2] = &IfaceBasewinGraphics[ThirdRowRight];
    FlatButtonDefaultBottomLeft[0] = 0;
    FlatButtonDefaultBottomLeft[1] = 0;
    FlatButtonDefaultBottomLeft[2] = 0;
    FlatButtonDefaultBottomRight[0] = 0;
    FlatButtonDefaultBottomRight[1] = 0;
    FlatButtonDefaultBottomRight[2] = 0;
    FlatButtonDefaultBottomTiles[0] = 0;
    FlatButtonDefaultBottomTiles[1] = 0;
    FlatButtonDefaultBottomTiles[2] = 0;
    FlatButtonDefaultLeftTiles[0] = 0;
    FlatButtonDefaultLeftTiles[1] = 0;
    FlatButtonDefaultLeftTiles[2] = 0;
    FlatButtonDefaultRightTiles[0] = 0;
    FlatButtonDefaultRightTiles[1] = 0;
    FlatButtonDefaultRightTiles[2] = 0;
    FlatButtonDefaultCenterTiles[0] = 0;
    FlatButtonDefaultCenterTiles[1] = 0;
    FlatButtonDefaultCenterTiles[2] = 0;
    WindowDefaultMetric = 45;
    TopLeftMeasure = 10;
    MidRightExtentValues = 10;
    InterfaceTitleAltHeight = ReservedIcon29.source_height() + ReservedIcon29.top_offset();
    InterfaceAltThicknessEdge = SpareFrame27.source_width() + SpareFrame27.left_offset();
    InterfaceAlternateLowerWidthBorder = UnusedIcon30.height() - UnusedIcon30.top_offset();
    CaptionSize = InterfaceGeneralWindowUpperMiddleImage.source_height()
        + InterfaceGeneralWindowUpperMiddleImage.top_offset();
    GuiRimThickness = IfaceGeneralPanelMiddleLeftPicture.source_width()
        + IfaceGeneralPanelMiddleLeftPicture.left_offset();
    BottomFrameThickness = InterfaceCommonWindowLowerMiddleSprite.height()
        - InterfaceCommonWindowLowerMiddleSprite.top_offset();
    ThirdInterfaceCaptionSize = PopupFrameThirdTopEdge.source_height() + PopupFrameThirdTopEdge.top_offset();
    FourthInterfaceRimThickness = PopupWindowFourthSideFrame.source_width() + PopupWindowFourthSideFrame.left_offset();
    InterfaceThirdLowerBorderThickness = PopupFrameThirdBottom.height() - PopupFrameThirdBottom.top_offset();
    InterfaceQuaternaryBottomBorderSize = PopupFourthBottomBorder.height() - PopupFourthBottomBorder.top_offset();
    for (int window_id = 1; window_id < 8; ++window_id) {
        MapWin *window = MapWinTable[window_id];
        if (window != 0 && window->view_active_ != 0) {
            GraphicWin *display = static_cast<GraphicWin *>(window);
            display->set_frame_top_right(&SpareButtonSprite31);
            display->compute_min_size();
            // Reload the published slot after the call, as the original does.
            MapWinTable[window_id]->on_redraw_nc(0, -1);
        }
    }
    Win::static_defaults_[5] = GuiRimThickness;
    Win::static_defaults_[1] = CaptionSize;
    canvas.load_pcx("interface.pcx", 0, 10, 0xEC);
    for (int group = 0; group < 3; ++group) {
        for (int member = 0; member < 3; ++member) {
            const int row = group * 3 + member;
            pcx_sprite(&IfaceBasewinGraphics[row * 3], 0x40, 1 + row * 21, 3, 20);
            pcx_sprite(&IfaceBasewinGraphics[row * 3 + 1], 0x44, 1 + row * 21, 0x43, 20);
            pcx_sprite(&IfaceBasewinGraphics[row * 3 + 2], 0x88, 1 + row * 21, 3, 20);
        }
    }
    int icon_y = 1;
    for (int icon = 0; icon < 3; ++icon, icon_y += 19) {
        canvas.change_color(0x107, 0x109);
        canvas.change_color(0x106, 0x109);
        UiCloseXSprites[icon].extract(&canvas, 0x109, 0xE3,
            icon_y, 18, 18, 0);
    }
    canvas.close();
    load_box_sprites();
}

// ORIGINAL: 0x00455E50 ?load_deswin_sprites@@YAXXZ 0x00455E50-0x00455E73 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["pinned 0x00455E80 load_fixed_sprites calls 0x00455E50 in its documented fixed-art call order", "the pinned body invokes only Buffer construction then destruction on the same local object; the projected source uses Buffer automatic storage", "src/game.cpp already owns load_fixed_sprites and includes buffer.h"], "reason": "Move the helper beside the startup loader that directly calls it and express its single Buffer object's original construction/destruction lifetime through automatic storage; no DesignWin instance or sprite state is inferred."}
// Historical spelling experiments before the automatic-storage recovery:
// direct calls to the named redirects, not through the
// `LeafBufferConstruct`/`LeafBufferDestruct` pointer variables (an indirect
// `call dword ptr [...]` where the image has a direct `call rel32`, since
// the target is a relocation on both sides). `listing_diff` no longer shows
// an unresolved `call dword ptr [0]` after this.
// redirects - PLACEMENT NEW PULLS IN AN SEH FRAME here (Buffer's destructor
// is non-trivial and its constructor calls non-intrinsics), even though
// `scratch` is a local array's address and provably non-null. Similarity
// fell from 0.909 to 0.474 (`push -1; push 0; mov eax, fs:[0]` unwind
// prologue the image does not pay for). Reverted. Still MISMATCH at 0.909
// (3/10 agreeing, best `/c /O2 /Gy /GR- /Oy- /GX`) - the residual gap is
// the two redirects' unused `void *` second parameter, called with
// `nullptr`, costing an `xor edx, edx` each the image does not emit.
// RENAMED from leaf_00455e50_redirect on 2026-09-03, when load_fixed_sprites
// (0x00455E80, its one caller in the image) was homed into game.cpp and
// needed to name it: the body was BYTE_EXACT under a seam name it did not
// need, the `symbol` fact that recorded the mismatch is gone with the old
// name, and the tree now emits the image's own `?load_deswin_sprites@@YAXXZ`.
// size      35 bytes
// prototype
// callers   1   call targets   2
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x005D7210 0x005D7410
// historical Return Value: n/a
// historical Status: Complete
// LEVER: same fix as leaf_004080b0_redirect/leaf_00406af0_redirect above -
void __cdecl load_deswin_sprites() {
    Buffer scratch;
}

/*
Purpose: Load the art that never changes between games: the palette, the
         miscellaneous bitmaps, the interface sprites (mode 0), the voxels,
         the Deswin sprites, the colour tables, and the cycling palette, in
         that order. system_init's only art step; the per-game art load is
         game_init's load_sprites.
// ORIGINAL: 0x00455E80 ?load_fixed_sprites@@YAXXZ 0x00455E80-0x00455EA8 BYTE_EXACT
// size      40 bytes
// prototype void (__cdecl ?load_fixed_sprites@@YAXXZ)(void)
// callers   1   call targets   6
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     0x00423570 0x00451030 0x00451A10 0x00454D10 0x00455610 0x00455E50
// tail      0x00455400 - load_cycling, the image's closing `jmp`, which a
//           void function's last statement compiles the same way
// LEVER: byte-exact, promoted from the src/recovered/00455e80.cpp archive
//   unit. Nothing to it but the order: seven calls, six of them `call rel32`
//   and the last a tail `jmp`, which is what `load_cycling();` in tail
//   position compiles to for a void callee.
Return Value: n/a
Status: homed on this pass; its forwarder and its archive unit are gone. Six
        of its seven callees were declared nowhere in the tree, so the
        forwarders that carry them arrived with this body (game.h); the
        seventh was already compiled under a seam name.
*/
void __cdecl load_fixed_sprites() {
    load_palette();
    load_misc();
    load_interface(0);
    load_voxels();
    load_deswin_sprites();
    colortables_init();
    load_cycling();
}

// ORIGINAL: 0x00455EB0 ?load_sprites@@YAXXZ 0x00455EB0-0x00455F0E BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Earlier observation in the retired donor/seed: historical seed:src/recovered/units/00455eb0.cpp", "task:asset-startup-loader-owner", "Native vehicles/terrain then192 borrowed pointers to existing FactionsArt[8].base[2][4][3], then icons/cursors. FactionArt stride65C/Sprite2C and pointer order are independent evidence. Preserve unresolved artwork/consumer-lifetime discoveries in task journals7f55ff69/92,e77bebe/6,2192f473/153; startup coverage alone does not close them."], "reason": "Recover the complete asset loader through source-owned C++ objects, arrays and normal lifecycle while retaining original mappings and historical findings; no asset/runtime acceptance claimed."}
void __cdecl load_sprites() {
    int faction;
    int terrain;
    int size;
    int defense;

    load_vehicles();
    load_terrain();

    for (faction = 0; faction < MaxPlayerNum; ++faction) {
        for (terrain = 0; terrain < 2; ++terrain) {
            for (size = 0; size < 4; ++size) {
                for (defense = 0; defense < 3; ++defense) {
                    FactionBaseSpritesSet[faction][terrain][size][defense] =
                        &FactionsImagesTable[faction].base[terrain][size][defense];
                }
            }
        }
    }

    load_icons();
    load_cursors();
}

// ORIGINAL: 0x00456100 ??1CaviarData@@QAE@XZ 0x00456100-0x00456105 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned original destructor span and its direct close target.", "Original model arrays and renderer embedding EH cleanup distinguish loaded-model and instance lifetimes.", "Fresh VC6 observations under both configured flag sets identify this natural emission host and preserve normal versus EH call targets."], "reason": "Genuine header-defined destructor in src/caviar.h; this translation unit naturally emits the original five-byte cleanup tail through real object lifetime use, without synthetic calls or forced exports."}
// body      libs/jackal/caviar.h

inline void GraphicWin::set_frame_top_right(Sprite *sprite) { frame_top_right_ = sprite; }

// Inferred unused palette banks. In terran.exe the last Texture ends at
// 0x786A98 and the voxel rows start at 0x78E298. The body palette loop
// stops at 0x79BA98 and the armor palette starts at 0x7A7A98. Those same
// two extents survive separately among the expansion's icon objects.
// Neither build reads them directly. The subdivision into 24-row palettes
// follows the neighboring live tables. Their original roles are unknown.
// RECOVERY_OBJECT: v4 0x0076EBF0 ?UnusedVoxelColorTables@@3PAY1BI@BAA@EA target ?ReservedVoxelPaletteTables@@3PAY1BI@BAA@EA
VoxelRow ReservedVoxelPaletteTables[5][24];
// RECOVERY_OBJECT: v4 0x0077B100 ?UnusedBodyColorTables@@3PAY1BI@BAA@EA target ?SpareBodyColorBanksInfo@@3PAY1BI@BAA@EA
VoxelRow SpareBodyColorBanksInfo[8][24];
