// Copyright 2026 Citra Emulator Project / Azahar Emulator Project
// Licensed under GPLv2 or any later version
// Refer to the misc/licenses/gplv2.txt file included.

#include <QImage>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include "citra_qt/two_screens/phone_dialog.h"
#include "citra_qt/two_screens/phone_server.h"
#ifdef __APPLE__
#include "citra_qt/two_screens/qr_code.h"
#endif

PhoneDialog::PhoneDialog(PhoneServer* server_, QWidget* parent)
    : QDialog(parent), server(server_), code(new QLabel), link(new QLabel), status(new QLabel) {
    setWindowTitle(tr("iPhone Touch Screen"));
    auto* box = new QVBoxLayout(this);
    box->setContentsMargins(28, 24, 28, 24);
    box->setSpacing(14);

    auto* intro = new QLabel(tr("Connect your iPhone to the same Wi-Fi as this computer, then scan "
                                "the code with the Camera app."));
    intro->setWordWrap(true);
    auto* warning = new QLabel(tr("While this is on, anyone on your Wi-Fi who has this link can "
                                  "see the touch screen and control the game. The connection isn't "
                                  "encrypted, so use a network you trust."));
    warning->setWordWrap(true);
    code->setAlignment(Qt::AlignCenter);
    link->setTextInteractionFlags(Qt::TextSelectableByMouse);
    link->setAlignment(Qt::AlignCenter);
    status->setAlignment(Qt::AlignCenter);
    QFont bold = status->font();
    bold.setBold(true);
    status->setFont(bold);
    auto* stop = new QPushButton(tr("Turn Off"));
    stop->setAutoDefault(false);

    for (QWidget* widget : std::initializer_list<QWidget*>{intro, code, link, status, warning, stop}) {
        box->addWidget(widget);
    }
    connect(stop, &QPushButton::clicked, this, [this] {
        server->Stop();
        close();
    });
    connect(server, &PhoneServer::StateChanged, this, &PhoneDialog::Refresh);
    Refresh();
}

void PhoneDialog::Refresh() {
    if (!server->IsRunning()) {
        code->clear();
        link->clear();
        status->setText(tr("Off"));
        return;
    }
    const QString url = server->Url();
    link->setText(url);
    status->setText(server->IsConnected() ? tr("iPhone connected") : tr("Waiting for your iPhone"));
#ifdef __APPLE__
    const QImage image = CreateQrCode(url);
    if (!image.isNull()) {
        // Keep a white margin so cameras can read the code in dark mode
        QImage framed(image.width() + 8, image.height() + 8, QImage::Format_RGB32);
        framed.fill(Qt::white);
        for (int y = 0; y < image.height(); ++y) {
            for (int x = 0; x < image.width(); ++x) {
                framed.setPixel(x + 4, y + 4, image.pixel(x, y));
            }
        }
        code->setPixmap(QPixmap::fromImage(
            framed.scaled(framed.size() * 6, Qt::KeepAspectRatio, Qt::FastTransformation)));
    }
#endif
}
