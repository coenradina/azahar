// Copyright 2026 Citra Emulator Project / Azahar Emulator Project
// Licensed under GPLv2 or any later version
// Refer to the misc/licenses/gplv2.txt file included.

#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QImageReader>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSaveFile>
#include <QVBoxLayout>
#include "citra_qt/game_list_p.h"
#include "citra_qt/two_screens/game_art.h"
#include "common/file_util.h"

namespace GameArt {
namespace {
constexpr int MaxCoverSize = 1024;

QDir Folder() {
    return QDir(QString::fromStdString(FileUtil::GetUserPath(FileUtil::UserPath::UserDir)) +
                QStringLiteral("covers"));
}

/// Game files are keyed by file name. Installed titles share file names, so they use their id.
QString Key(const QModelIndex& index) {
    const QFileInfo info(index.data(GameListItemPath::FullPathRole).toString());
    if (info.suffix() == QStringLiteral("app")) {
        return QStringLiteral("%1").arg(index.data(GameListItemPath::ProgramIdRole).toULongLong(),
                                        16, 16, QLatin1Char('0'));
    }
    return info.completeBaseName();
}

QString CoverPath(const QString& key) {
    return Folder().filePath(key + QStringLiteral(".png"));
}

QJsonObject ReadNames() {
    QFile file(Folder().filePath(QStringLiteral("names.json")));
    return file.open(QFile::ReadOnly) ? QJsonDocument::fromJson(file.readAll()).object()
                                      : QJsonObject{};
}

QString OriginalName(const QModelIndex& index) {
    for (const int role : {GameListItemPath::LongTitleRole, GameListItemPath::TitleRole}) {
        const QString title = index.data(role).toString().simplified();
        if (!title.isEmpty()) {
            return title;
        }
    }
    return QFileInfo(index.data(GameListItemPath::FullPathRole).toString()).completeBaseName();
}

bool Save(const QString& key, const QString& name) {
    QJsonObject names = ReadNames();
    if (name.isEmpty()) {
        names.remove(key);
    } else {
        names[key] = name;
    }
    QSaveFile file(Folder().filePath(QStringLiteral("names.json")));
    return file.open(QFile::WriteOnly) && file.write(QJsonDocument(names).toJson()) >= 0 &&
           file.commit();
}
} // namespace

QString Name(const QModelIndex& index) {
    const QString name = ReadNames().value(Key(index)).toString();
    return name.isEmpty() ? OriginalName(index) : name;
}

QPixmap Cover(const QModelIndex& index) {
    const QString path = CoverPath(Key(index));
    return QFile::exists(path) ? QPixmap(path) : QPixmap{};
}

bool Edit(const QModelIndex& index, QWidget* parent) {
    // Copy everything first, because the game list can refresh while the dialog is open
    const QString key = Key(index);
    const QString original_name = OriginalName(index);
    const QPixmap original_icon = index.data(GameListItemPath::IconRole).value<QPixmap>();
    QPixmap cover = Cover(index);
    bool cover_changed = false;

    QDialog dialog(parent);
    dialog.setWindowTitle(QObject::tr("Edit Name and Icon"));
    dialog.setMinimumWidth(460);
    auto* box = new QVBoxLayout(&dialog);
    auto* preview = new QLabel;
    preview->setAlignment(Qt::AlignCenter);
    preview->setMinimumHeight(220);
    box->addWidget(preview);
    auto* buttons = new QHBoxLayout;
    auto* choose = new QPushButton(QObject::tr("Choose Image..."));
    auto* reset = new QPushButton(QObject::tr("Use Original Icon"));
    choose->setAutoDefault(false);
    reset->setAutoDefault(false);
    buttons->addWidget(choose);
    buttons->addWidget(reset);
    box->addLayout(buttons);
    auto* label = new QLabel(QObject::tr("Name"));
    auto* edit = new QLineEdit(Name(index));
    edit->setPlaceholderText(original_name);
    edit->setMaxLength(200);
    label->setBuddy(edit);
    box->addWidget(label);
    box->addWidget(edit);
    auto* hint = new QLabel(QObject::tr("Leave the name empty to use the game's own title."));
    box->addWidget(hint);
    auto* actions = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel);
    box->addWidget(actions);

    const auto refresh = [&] {
        const bool custom = !cover.isNull();
        const QPixmap& source = custom ? cover : original_icon;
        const qreal dpr = dialog.devicePixelRatioF();
        QPixmap scaled;
        if (!source.isNull()) {
            scaled = source.scaled(QSize(220, 200) * dpr, Qt::KeepAspectRatio,
                                   custom ? Qt::SmoothTransformation : Qt::FastTransformation);
            scaled.setDevicePixelRatio(dpr);
        }
        preview->setPixmap(scaled);
        reset->setEnabled(custom);
    };
    QObject::connect(choose, &QPushButton::clicked, &dialog, [&] {
        const QString path = QFileDialog::getOpenFileName(
            &dialog, QObject::tr("Choose Image"), QString{},
            QObject::tr("Images (*.png *.jpg *.jpeg *.gif *.bmp)"));
        if (path.isEmpty()) {
            return;
        }
        QImageReader reader(path);
        reader.setAutoTransform(true);
        QImage image = reader.read();
        if (image.isNull()) {
            QMessageBox::warning(&dialog, QObject::tr("Choose Image"),
                                 QObject::tr("Azahar couldn't open that image."));
            return;
        }
        if (image.width() > MaxCoverSize || image.height() > MaxCoverSize) {
            image = image.scaled(MaxCoverSize, MaxCoverSize, Qt::KeepAspectRatio,
                                 Qt::SmoothTransformation);
        }
        cover = QPixmap::fromImage(image);
        cover_changed = true;
        refresh();
    });
    QObject::connect(reset, &QPushButton::clicked, &dialog, [&] {
        cover = {};
        cover_changed = true;
        refresh();
    });
    QObject::connect(actions, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    QObject::connect(actions, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    refresh();
    edit->setFocus();
    if (dialog.exec() != QDialog::Accepted) {
        return false;
    }

    const QString name = edit->text().simplified();
    bool ok = Folder().mkpath(QStringLiteral("."));
    ok = ok && Save(key, name == original_name ? QString{} : name);
    if (cover_changed) {
        const QString path = CoverPath(key);
        ok = ok && (cover.isNull() ? !QFile::exists(path) || QFile::remove(path)
                                   : cover.save(path, "PNG"));
    }
    if (!ok) {
        QMessageBox::warning(parent, QObject::tr("Edit Name and Icon"),
                             QObject::tr("Azahar couldn't save all of your changes."));
    }
    return true;
}

} // namespace GameArt
