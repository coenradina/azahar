// Copyright 2026 Citra Emulator Project / Azahar Emulator Project
// Licensed under GPLv2 or any later version
// Refer to the misc/licenses/gplv2.txt file included.

#pragma once

class QImage;
class QString;

/// Creates a QR code with one pixel per module.
QImage CreateQrCode(const QString& text);
