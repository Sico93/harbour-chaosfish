// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QString>

struct Session;
struct Room;

// Aufzeichnungsstatus und Modusfilter nach ADR-003.
namespace RecordingStatus {

enum Status { Yes, No, Unknown };
enum Mode { All, Remote, OnEvent };

// Erste zutreffende Regel gilt:
// 1 Aufzeichnung vorhanden -> Yes; 2 DO_NOT_RECORD -> No;
// 3/4 Raum FORBIDDEN, NOT_POSSIBLE, NOT_RECORDED_BY_DEFAULT -> No;
// 5 Raum RECORD_BY_DEFAULT -> Yes; 6 kein Raum (room: null) -> No; 7 sonst Unknown.
// room ist der aufgelöste Raum oder nullptr; ein Session mit roomGuid, dessen Raum
// nicht in der Raumliste steht, fällt unter Regel 7.
Status compute(const Session &session, const Room *room, bool hasRecording);

// hideUnknownInRemote: Unklare im Modus Remote ausblenden (Option, Nano 28.12.2026).
bool visibleIn(Mode mode, Status status, bool hideUnknownInRemote = false);

QString statusName(Status status);// "YES" | "NO" | "UNKNOWN"
QString modeName(Mode mode);       // "all" | "remote" | "on_event"
Mode modeFromString(const QString &s, Mode fallback = All);

} // namespace RecordingStatus
