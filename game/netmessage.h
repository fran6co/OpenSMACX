/*
 * OpenSMACX - an open source clone of Sid Meier's Alpha Centauri.
 * Copyright (C) 2013-2021 Brendan Casey
 *
 * OpenSMACX is free software: you can redistribute it and / or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 */
#pragma once

// The words that open a network message. The names follow the strings that the
// handlers log ("From Server: LOCK OK", "From Client: DONE TURN"). The high bits
// route the message: 0x1000 to one player, 0x2000 to the host, 0x4000 to all.
enum NetMessage {
    FilePath = 0x0F05,
    FileInfo = 0x0F06,
    FilePhase = 0x0F07,
    FileInfoReceived = 0x0F08,
    FilePhaseReady = 0x0F0A,
    FileData = 0x0F0B,
    FilePhaseDone = 0x0F0C,
    FilePathReceived = 0x0F0F,
    LockOk = 0x1201,
    LockFailed = 0x1202,
    LockFailedGlobal = 0x1203,
    LockFailedUpkeep = 0x1204,
    LockGlobalReady = 0x1205,
    LockExecDone = 0x1206,
    LockAddOk = 0x1207,
    LockAddFailed = 0x1208,
    ChannelReply = 0x1240,
    TurnInfo = 0x1301,
    TurnWithdrawApproved = 0x1302,
    UpkeepInfo = 0x1303,
    ChatPlayer = 0x1E00,
    LockRequest = 0x2210,
    LockRequestGlobal = 0x2211,
    LockRelease = 0x2212,
    LockAcknowledge = 0x2213,
    LockRelock = 0x2214,
    LockAdd = 0x2215,
    LockOkGlobal = 0x2216,
    TurnDone = 0x2301,
    TurnWithdraw = 0x2302,
    UpkeepDone = 0x2303,
    HelpRequest = 0x2308,
    NextTurn = 0x4301,
    NextUpkeep = 0x4303,
    UpkeepBase = 0x4304,
    UpkeepEvents = 0x4305,
    TimeBonus = 0x4306,
    TurnChecksums = 0x4307,
    NextPlayerTurn = 0x4309,
    CouncilConvene = 0x4600,
    CouncilVote = 0x4601,
    CouncilArrive = 0x4602,
    CouncilResolution = 0x4603,
    ServerChange = 0x4B00,
    GamePause = 0x4C00,
    GameUnpause = 0x4C01,
    GameTimeControl = 0x4C02,
    ChatAll = 0x4E00,
    LandmarkNew = 0x4E01,
    LandmarkKill = 0x4E02,
    LandmarkRename = 0x4E03,
    ChannelOpen = 0x8240,
    ChannelClose = 0x8241,
    TurnDoneAll = 0x8301,
};

// Message words of the lobby. The high bits route the message, so a word can
// carry 0x4000 (all players) or 0x1000 (one player) as well.
enum LobbyMessage {
  LobbyRows = 0x0F04,
  LobbyRow = 0x2F04,
  LobbyPassword = 0x2F0E,
};
