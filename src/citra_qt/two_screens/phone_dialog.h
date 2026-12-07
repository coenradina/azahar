// Copyright 2026 Citra Emulator Project / Azahar Emulator Project
// Licensed under GPLv2 or any later version
// Refer to the misc/licenses/gplv2.txt file included.

#pragma once

#include <QDialog>

class PhoneServer;
class QLabel;

/// Shows the link and QR code that connect a phone to the PhoneServer.
class PhoneDialog : public QDialog {
    Q_OBJECT

public:
    explicit PhoneDialog(PhoneServer* server, QWidget* parent = nullptr);

private:
    void Refresh();

    PhoneServer* server;
    QLabel* code;
    QLabel* link;
    QLabel* status;
};
