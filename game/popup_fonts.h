#pragma once

class Font;

// Application popup/interlude font policy, published by config_popups.
// These borrowed pointers do not belong to the generic Font subsystem.
// Borrowed pointers into FontTable, published by config_popups; no Font
// lifetime belongs to these caches.
extern Font *PopupMainTypeface;
extern Font *DialogMainBoldFont;
extern Font *ItalicMainPopupFont;
extern Font *InterfaceSmallFont;
extern Font *PopupFontBoldSmall;
extern Font *PopupSmallItalicFont;
extern Font *PopupMenuTypeface;
extern Font *PopupBoxMenuBoldFont;
extern Font *PopupMenuItalicFont;
extern Font *PopupBoxMediumTextFont;
extern Font *BoldMediumPopupFont;
extern Font *PopupItalicMediumFont;
extern Font *InterludeMainTextFont;
extern Font *InterludePopupBoldTypeface;
extern Font *InterludePopupItalicFont;
extern Font *DefaultPopupLargeFont;
extern Font *PopupDialogBoldLargeFont;
extern Font *PopupDialogLargeItalicFont;
extern Font *WindowMapLabelTypeface;
extern Font *DialogFontDefaultWindow;
