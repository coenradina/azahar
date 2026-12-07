// Copyright 2026 Citra Emulator Project / Azahar Emulator Project
// Licensed under GPLv2 or any later version
// Refer to the misc/licenses/gplv2.txt file included.

#pragma once

#include <QString>

/// Maps emulated controls to the keyboard keys in the active input profile.
namespace ControlKeys {
/// Ids below CirclePad are Settings::NativeButton values. Stick ids add up, down, left, right.
constexpr int CirclePad = 100;
constexpr int CStick = 110;

/// Returns the Qt key code for a control, or 0 if it is not mapped to the keyboard.
int KeyCode(int id);
/// Returns a short name for the mapped key.
QString KeyName(int id);
/// Presses or releases a control through its mapped key.
void Press(int id, bool pressed);
} // namespace ControlKeys
