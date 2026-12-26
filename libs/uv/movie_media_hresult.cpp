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

// The pinned image credits the EA uV/uV2 1.50 player at file offset 0x291F08.
// This is subsystem provenance, not proof of per-function original modules
// or permission to replace these mappings with an unverified dependency.
#include "stdafx.h"
#include <dsetup.h>

// The DirectDraw lookup ends at the first setup error (0x00695108).
struct MediaHResultText {
  HRESULT result;
  const char *text;
};

// RECOVERY_OBJECT: v1 0x00694E28 _media_hresult_texts
static MediaHResultText media_hresult_texts[] = {
    {0x88760005L, "DDERR_ALREADYINITIALIZED"},
    {0x8876000AL, "DDERR_CANNOTATTACHSURFACE"},
    {0x88760014L, "DDERR_CANNOTDETACHSURFACE"},
    {0x88760028L, "DDERR_CURRENTLYNOTAVAIL"},
    {0x88760037L, "DDERR_EXCEPTION"},
    {0x80004005L, "DDERR_GENERIC"},
    {0x8876005AL, "DDERR_HEIGHTALIGN"},
    {0x8876005FL, "DDERR_INCOMPATIBLEPRIMARY"},
    {0x88760064L, "DDERR_INVALIDCAPS"},
    {0x8876006EL, "DDERR_INVALIDCLIPLIST"},
    {0x88760078L, "DDERR_INVALIDMODE"},
    {0x88760082L, "DDERR_INVALIDOBJECT"},
    {0x80070057L, "DDERR_INVALIDPARAMS"},
    {0x88760091L, "DDERR_INVALIDPIXELFORMAT"},
    {0x88760096L, "DDERR_INVALIDRECT"},
    {0x887600A0L, "DDERR_LOCKEDSURFACES"},
    {0x887600AAL, "DDERR_NO3D"},
    {0x887600B4L, "DDERR_NOALPHAHW"},
    {0x887600CDL, "DDERR_NOCLIPLIST"},
    {0x887600D2L, "DDERR_NOCOLORCONVHW"},
    {0x887600D4L, "DDERR_NOCOOPERATIVELEVELSET"},
    {0x887600D7L, "DDERR_NOCOLORKEY"},
    {0x887600DCL, "DDERR_NOCOLORKEYHW"},
    {0x887600DEL, "DDERR_NODIRECTDRAWSUPPORT"},
    {0x887600E1L, "DDERR_NOEXCLUSIVEMODE"},
    {0x887600E6L, "DDERR_NOFLIPHW"},
    {0x887600F0L, "DDERR_NOGDI"},
    {0x887600FAL, "DDERR_NOMIRRORHW"},
    {0x887600FFL, "DDERR_NOTFOUND"},
    {0x88760104L, "DDERR_NOOVERLAYHW"},
    {0x88760118L, "DDERR_NORASTEROPHW"},
    {0x88760122L, "DDERR_NOROTATIONHW"},
    {0x88760136L, "DDERR_NOSTRETCHHW"},
    {0x8876013CL, "DDERR_NOT4BITCOLOR"},
    {0x8876013DL, "DDERR_NOT4BITCOLORINDEX"},
    {0x88760140L, "DDERR_NOT8BITCOLOR "},
    {0x8876014AL, "DDERR_NOTEXTUREHW"},
    {0x8876014FL, "DDERR_NOVSYNCHW"},
    {0x88760154L, "DDERR_NOZBUFFERHW"},
    {0x8876015EL, "DDERR_NOZOVERLAYHW"},
    {0x88760168L, "DDERR_OUTOFCAPS"},
    {0x8007000EL, "DDERR_OUTOFMEMORY"},
    {0x8876017CL, "DDERR_OUTOFVIDEOMEMORY"},
    {0x8876017EL, "DDERR_OVERLAYCANTCLIP"},
    {0x88760180L, "DDERR_OVERLAYCOLORKEYONLYONEACTIVE"},
    {0x88760183L, "DDERR_PALETTEBUSY"},
    {0x88760190L, "DDERR_COLORKEYNOTSET"},
    {0x8876019AL, "DDERR_SURFACEALREADYATTACHED"},
    {0x887601A4L, "DDERR_SURFACEALREADYDEPENDENT"},
    {0x887601AEL, "DDERR_SURFACEBUSY"},
    {0x887601B8L, "DDERR_SURFACEISOBSCURED"},
    {0x887601C2L, "DDERR_SURFACELOST"},
    {0x887601CCL, "DDERR_SURFACENOTATTACHED"},
    {0x887601D6L, "DDERR_TOOBIGHEIGHT"},
    {0x887601E0L, "DDERR_TOOBIGSIZE"},
    {0x887601EAL, "DDERR_TOOBIGWIDTH"},
    {0x80004001L, "DDERR_UNSUPPORTED"},
    {0x887601FEL, "DDERR_UNSUPPORTEDFORMAT"},
    {0x88760208L, "DDERR_UNSUPPORTEDMASK"},
    {0x88760219L, "DDERR_VERTICALBLANKINPROGRESS"},
    {0x8876021CL, "DDERR_WASSTILLDRAWING"},
    {0x88760230L, "DDERR_XALIGN"},
    {0x88760231L, "DDERR_INVALIDDIRECTDRAWGUID"},
    {0x88760232L, "DDERR_DIRECTDRAWALREADYCREATED"},
    {0x88760233L, "DDERR_NODIRECTDRAWHW"},
    {0x88760234L, "DDERR_PRIMARYSURFACEALREADYEXISTS"},
    {0x88760235L, "DDERR_NOEMULATION"},
    {0x88760236L, "DDERR_REGIONTOOSMALL"},
    {0x88760237L, "DDERR_CLIPPERISUSINGHWND"},
    {0x88760238L, "DDERR_NOCLIPPERATTACHED"},
    {0x88760239L, "DDERR_NOHWND"},
    {0x8876023AL, "DDERR_HWNDSUBCLASSED"},
    {0x8876023BL, "DDERR_HWNDALREADYSET"},
    {0x8876023CL, "DDERR_NOPALETTEATTACHED"},
    {0x8876023DL, "DDERR_NOPALETTEHW"},
    {0x8876023EL, "DDERR_BLTFASTCANTCLIP"},
    {0x8876023FL, "DDERR_NOBLTHW"},
    {0x88760240L, "DDERR_NODDROPSHW"},
    {0x88760241L, "DDERR_OVERLAYNOTVISIBLE"},
    {0x88760242L, "DDERR_NOOVERLAYDEST"},
    {0x88760243L, "DDERR_INVALIDPOSITION"},
    {0x88760244L, "DDERR_NOTAOVERLAYSURFACE"},
    {0x88760245L, "DDERR_EXCLUSIVEMODEALREADYSET"},
    {0x88760246L, "DDERR_NOTFLIPPABLE"},
    {0x88760247L, "DDERR_CANTDUPLICATE"},
    {0x88760248L, "DDERR_NOTLOCKED"},
    {0x88760249L, "DDERR_CANTCREATEDC"},
    {0x8876024AL, "DDERR_NODC"},
    {0x8876024BL, "DDERR_WRONGMODE"},
    {0x8876024CL, "DDERR_IMPLICITLYCREATED"},
    {0x8876024DL, "DDERR_NOTPALETTIZED"},
    {0x8876024EL, "DDERR_UNSUPPORTEDMODE"},
};

// The two Windows releases retain these nine setup errors in this order.
// No separate setup error lookup has been identified.
// RECOVERY_OBJECT: v1 0x00695108 ?media_setup_errors@@3PAUMediaHResultText@@A
MediaHResultText media_setup_errors[] = {
    {DSETUPERR_BADWINDOWSVERSION, "The Windows version on your system is not supported by DirectX."},
    {DSETUPERR_SOURCEFILENOTFOUND, "The required source files could not be found."},
    {DSETUPERR_BADSOURCESIZE, "A file's size could not be verified or was incorrect."},
    {DSETUPERR_BADSOURCETIME, "A file's date and time could not be verified or was incorrect."},
    {DSETUPERR_NOCOPY, "A file's version could not be verified or was incorrect."},
    {DSETUPERR_CANTFINDINF, "A required .INF file could not be found."},
    {DSETUPERR_OUTOFDISKSPACE, "The setup program ran out of disk space during installation."},
    {DSETUPERR_CANTFINDDIR, "The setup program could not find the working directory."},
    {DSETUPERR_INTERNAL, "A Direct X internal error occurred."},
};

// ORIGINAL: 0x005CF120 sub_5cf120 0x005CF120-0x005CF144 BYTE_EXACT
// symbol    @media_hresult_text@4
// kind      game
extern "C" char *__fastcall media_hresult_text(int code) {
  for (unsigned int i = 0;
       i < sizeof(media_hresult_texts) / sizeof(media_hresult_texts[0]);
       ++i) {
    if (code == media_hresult_texts[i].result)
      return (char *)media_hresult_texts[i].text;
  }
  // RECOVERY_LITERAL: v2 merged 0x00695B34 0x00695B46 ??_C@_0BC@FGFP@Uknown?5Error?5Code?$AA@ 0x005CF120
  return "Uknown Error Code";
}
