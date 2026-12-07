// Copyright 2026 Citra Emulator Project / Azahar Emulator Project
// Licensed under GPLv2 or any later version
// Refer to the misc/licenses/gplv2.txt file included.

#pragma once

#include <QModelIndex>
#include <QPixmap>
#include <QString>

class QWidget;

/// Names and covers the user picks for games. Both are kept in the "covers" user folder: one image
/// per game, plus names.json.
namespace GameArt {
/// Returns the user's name for a game, or else its full title.
QString Name(const QModelIndex& index);
/// Returns the user's cover for a game, or a null pixmap.
QPixmap Cover(const QModelIndex& index);
/// Lets the user edit a game's name and cover. Returns true if anything was saved.
bool Edit(const QModelIndex& index, QWidget* parent);
} // namespace GameArt
