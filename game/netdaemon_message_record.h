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
#pragma once
#include <stddef.h>

// The two bytes after opcode are observed unwritten in the native stack record;
// keep them unresolved and do not value-initialize the local object.
struct MessageDataRecord {
    unsigned short opcode_;
    unsigned char unresolved_2_[2];
    int faction_;
    unsigned int timestamp_;
    int sequence_;
    int payload_10_;
    int payload_14_;
    int payload_18_;
    int payload_1C_;
};

struct MessageVehicleRecord {
    unsigned short opcode_;
    unsigned char unresolved_2_[2];
    int faction_;
    unsigned int time_;
    int sequence_;
    int field_10_;
    int field_14_;
};

struct MessageLockRecord {
    unsigned short opcode_;
    unsigned char unresolved_2_[2];
    int faction_;
    unsigned int time_;
    int sequence_;
    int field_10_;
    int field_14_;
    int field_18_;
    int field_1C_;
    int field_20_;
    int field_24_;
};

struct MessageBaseTextRecord {
    unsigned short opcode_;
    unsigned char unresolved_2_[2];
    int faction_;
    unsigned int time_;
    int sequence_;
    int payload_10_;
    char text_[24];
};

// Native automatic wire records. Bytes 2..3 remain unwritten in all three
// builders; the raw bulk sender also leaves data_[8..31] unwritten. These
// objects must not be value-initialized merely to make the wire deterministic.
struct MessageBigDataRecord {
    unsigned short opcode_;
    unsigned char unresolved_2_[2];
    int faction_;
    unsigned int timestamp_;
    int sequence_;
    int data_[32];
};

struct MessageLandmarkRecord {
    unsigned short opcode_;
    unsigned char unresolved_2_[2];
    int faction_;
    unsigned int timestamp_;
    int sequence_;
    int payload_10_;
    int payload_14_;
    int payload_18_;
    int payload_1C_;
    char text_[32];
};

// The synchronization packet's serialized header prefix is 0x24 bytes. It is
// a field map over borrowed bytes, not the type or extent of the allocated
// packet. In particular, the sender leaves +2..+3 and +0x20..+0x23 unwritten,
// so neither view constructs or copies a complete prefix object. The first
// sixteen bytes are the header every message carries: send_message tests the
// flag word and, for 0x4000 messages, stamps the clock at +8.
struct SyncHeaderPrefix {
    short flags;
    unsigned char unresolved_2[2];
    unsigned int faction;
    unsigned int timestamp;
    unsigned int sequence;
    short opcode;
    short index;
    int argument_2;
    int argument_3;
    int argument_4;
    unsigned char unresolved_20[4];
};

