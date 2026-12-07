// Copyright 2026 Citra Emulator Project / Azahar Emulator Project
// Licensed under GPLv2 or any later version
// Refer to the misc/licenses/gplv2.txt file included.

#include <algorithm>
#include <functional>
#include <QContextMenuEvent>
#include <QFileInfo>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QPainter>
#include <QPainterPath>
#include <QScrollArea>
#include <QSet>
#include <QStandardItemModel>
#include <QVBoxLayout>
#include "citra_qt/game_list.h"
#include "citra_qt/game_list_p.h"
#include "citra_qt/two_screens/game_art.h"
#include "citra_qt/two_screens/home_view.h"

namespace {
constexpr int TileWidth = 160;
constexpr int ImageHeight = 140;
constexpr int TileGap = 12;
constexpr QSize HeroImage{180, 164};
constexpr int LabelSize = 13;

/// Draws a cover smoothly, or the game's own 48x48 icon in whole steps so it stays sharp.
QPixmap GameImage(const QPixmap& cover, const QPixmap& icon, QSize size, qreal dpr) {
    QPixmap scaled;
    if (!cover.isNull()) {
        scaled = cover.scaled(size * dpr, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    } else if (!icon.isNull()) {
        const int side = std::min(size.width(), size.height());
        const int step = std::max(1, static_cast<int>(side * dpr * 0.75) / icon.width());
        scaled = icon.scaled(icon.size() * step, Qt::KeepAspectRatio, Qt::FastTransformation);
    } else {
        return {};
    }
    QPixmap out(scaled.size());
    out.fill(Qt::transparent);
    QPainter p(&out);
    p.setRenderHint(QPainter::Antialiasing);
    QPainterPath path;
    const qreal radius = std::min(scaled.width(), scaled.height()) * 0.06;
    path.addRoundedRect(QRectF(scaled.rect()), radius, radius);
    p.setClipPath(path);
    p.drawPixmap(0, 0, scaled);
    p.end();
    out.setDevicePixelRatio(dpr);
    return out;
}

/// Picks a background from the icon's average color, dark enough for white text.
QColor HeroColor(const QPixmap& icon) {
    if (icon.isNull()) {
        return QColor(0x2B, 0x5F, 0x8A);
    }
    const QColor average =
        icon.toImage().scaled(1, 1, Qt::IgnoreAspectRatio, Qt::SmoothTransformation).pixelColor(0, 0);
    return QColor::fromHsl(std::max(0, average.hslHue()),
                           std::clamp(average.hslSaturation(), 60, 140), 70);
}
} // namespace

class GameTile final : public QPushButton {
public:
    GameTile(const QModelIndex& index_, QWidget* parent) : QPushButton(parent), index(index_) {
        path = index_.data(GameListItemPath::FullPathRole).toString();
        title = GameArt::Name(index_);
        icon = index_.data(GameListItemPath::IconRole).value<QPixmap>();
        cover = GameArt::Cover(index_);
        label_font = font();
        label_font.setPixelSize(LabelSize);
        label_font.setWeight(QFont::DemiBold);
        // Tall enough for the whole name
        const int text_height =
            QFontMetrics(label_font)
                .boundingRect(QRect(0, 0, TileWidth - 16, 1000), TextFlags, title)
                .height();
        setFixedSize(TileWidth, ImageHeight + 24 + text_height);
        setCheckable(true);
        setAutoExclusive(true);
        setFocusPolicy(Qt::StrongFocus);
        setToolTip(title);
        setAccessibleName(title);
    }

    QPersistentModelIndex index;
    QString path;
    QString title;
    QPixmap icon;
    QPixmap cover;
    std::function<void()> launch;
    std::function<void(QPoint)> menu;

protected:
    void paintEvent(QPaintEvent*) override {
        const qreal dpr = devicePixelRatioF();
        if (image.isNull() || image.devicePixelRatio() != dpr) {
            image = GameImage(cover, icon, {TileWidth - 20, ImageHeight - 4}, dpr);
        }
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        const QRectF frame = QRectF(rect()).adjusted(2, 2, -2, -2);
        if (isChecked()) {
            p.setPen(QPen(QColor(0x16, 0x67, 0xB7), 4));
            p.drawRoundedRect(frame, 18, 18);
        } else if (underMouse() || hasFocus()) {
            p.setPen(QPen(QColor(0xA9, 0xB8, 0xC6), 3));
            p.drawRoundedRect(frame, 18, 18);
        }
        const QSizeF size = image.deviceIndependentSize();
        p.drawPixmap(QPointF((TileWidth - size.width()) / 2, 10 + (ImageHeight - 4 - size.height()) / 2),
                     image);
        p.setPen(QColor(0x1E, 0x2A, 0x36));
        p.setFont(label_font);
        p.drawText(QRect(8, ImageHeight + 12, TileWidth - 16, height() - ImageHeight - 14), TextFlags,
                   title);
    }
    void mouseDoubleClickEvent(QMouseEvent*) override {
        launch();
    }
    void keyPressEvent(QKeyEvent* event) override {
        if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) {
            launch();
            return;
        }
        QPushButton::keyPressEvent(event);
    }
    void contextMenuEvent(QContextMenuEvent* event) override {
        menu(event->globalPos());
    }

private:
    static constexpr int TextFlags =
        Qt::AlignHCenter | Qt::AlignTop | Qt::TextWordWrap;
    QFont label_font;
    QPixmap image;
};

HomeView::HomeView(QWidget* parent) : QWidget(parent) {
    setObjectName(QStringLiteral("HomeView"));
    setAttribute(Qt::WA_StyledBackground);
    setStyleSheet(QStringLiteral(
        "#HomeView { background: #CBD5DF; }"
        "#HomeView QLabel { color: white; background: transparent; }"
        "#HomePanel { background: #F7F9FB; border-radius: 28px; }"
        "#HomeScroll, #HomeGrid { background: transparent; border: none; }"
        "#HomeStart { background: white; color: #1E2A36; border: none; border-radius: 26px;"
        "  font-size: 20px; font-weight: 800; min-height: 52px; min-width: 160px; }"
        "#HomeStart:hover { background: #E6ECF2; }"
        "#HomeEdit { background: transparent; color: white; border: 2px solid white;"
        "  border-radius: 26px; font-size: 16px; font-weight: 700; min-height: 48px;"
        "  min-width: 96px; }"
        "#HomeEdit:hover, #HomeEdit:focus { background: rgba(255, 255, 255, 50); }"
        "#HomeAction { background: #DFE6ED; color: #1E2A36; border: none; border-radius: 22px;"
        "  font-size: 14px; font-weight: 700; min-height: 44px; padding: 0 20px; }"
        "#HomeAction:hover, #HomeAction:focus { background: #CBD7E2; }"
        "#HomeAdd { background: transparent; color: #4A5B6B; border: 2px dashed #66788A;"
        "  border-radius: 20px; font-size: 32px; }"
        "#HomeAdd:hover, #HomeAdd:focus { background: #E6ECF2; }"));

    auto* outer = new QVBoxLayout(this);
    outer->setContentsMargins(24, 16, 24, 12);
    outer->setSpacing(16);

    // Top screen
    hero = new QWidget;
    hero->setObjectName(QStringLiteral("HomeHero"));
    hero->setAttribute(Qt::WA_StyledBackground);
    hero->setMaximumWidth(1000);
    hero->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    auto* hero_row = new QHBoxLayout(hero);
    hero_row->setContentsMargins(40, 16, 40, 16);
    hero_row->setSpacing(36);
    hero_icon = new QLabel;
    hero_icon->setFixedSize(HeroImage);
    hero_icon->setAlignment(Qt::AlignCenter);
    hero_row->addWidget(hero_icon);
    auto* text = new QVBoxLayout;
    hero_title = new QLabel;
    hero_title->setWordWrap(true);
    hero_title->setTextFormat(Qt::PlainText);
    hero_title->setStyleSheet(QStringLiteral("font-size: 28px; font-weight: 800;"));
    hero_detail = new QLabel;
    hero_detail->setTextFormat(Qt::PlainText);
    hero_detail->setWordWrap(true);
    hero_detail->setStyleSheet(QStringLiteral("font-size: 15px;"));
    start = new QPushButton(tr("Start"));
    start->setObjectName(QStringLiteral("HomeStart"));
    text->addStretch(1);
    text->addWidget(hero_title);
    text->addWidget(hero_detail);
    text->addSpacing(16);
    edit = new QPushButton(tr("Edit"));
    edit->setObjectName(QStringLiteral("HomeEdit"));
    edit->setToolTip(tr("Change this game's name and icon"));
    auto* buttons = new QHBoxLayout;
    buttons->setSpacing(12);
    buttons->addWidget(start);
    buttons->addWidget(edit);
    buttons->addStretch();
    text->addLayout(buttons);
    text->addStretch(1);
    hero_row->addLayout(text, 1);

    // Bottom screen
    panel = new QWidget;
    panel->setObjectName(QStringLiteral("HomePanel"));
    panel->setAttribute(Qt::WA_StyledBackground);
    panel->setMaximumWidth(800);
    panel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    auto* panel_box = new QVBoxLayout(panel);
    panel_box->setContentsMargins(20, 14, 20, 14);
    scroll = new QScrollArea;
    scroll->setObjectName(QStringLiteral("HomeScroll"));
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->viewport()->setAutoFillBackground(false);
    auto* content = new QWidget;
    content->setObjectName(QStringLiteral("HomeGrid"));
    grid = new QGridLayout(content);
    grid->setContentsMargins(0, 0, 0, 0);
    grid->setSpacing(TileGap);
    grid->setAlignment(Qt::AlignTop | Qt::AlignHCenter);
    scroll->setWidget(content);
    panel_box->addWidget(scroll, 1);

    auto* actions = new QHBoxLayout;
    actions->addStretch();
    const auto add_action = [&](const QString& label, void (HomeView::*signal)()) {
        auto* button = new QPushButton(label);
        button->setObjectName(QStringLiteral("HomeAction"));
        connect(button, &QPushButton::clicked, this, signal);
        actions->addWidget(button);
    };
    add_action(tr("Controls"), &HomeView::ControlsRequested);
    add_action(tr("iPhone screen"), &HomeView::PhoneRequested);
    add_action(tr("Settings"), &HomeView::SettingsRequested);
    actions->addStretch();
    panel_box->addLayout(actions);

    const auto centered = [outer](QWidget* widget, int stretch) {
        auto* row = new QHBoxLayout;
        row->addStretch(0);
        row->addWidget(widget, 1);
        row->addStretch(0);
        outer->addLayout(row, stretch);
    };
    centered(hero, 4);
    centered(panel, 7);

    add_tile = new QPushButton(QStringLiteral("+"), content);
    add_tile->setObjectName(QStringLiteral("HomeAdd"));
    add_tile->setFixedSize(ImageHeight - 20, ImageHeight - 20);
    add_tile->setToolTip(tr("Add a game folder"));
    add_tile->setAccessibleName(tr("Add a game folder"));
    connect(add_tile, &QPushButton::clicked, this, &HomeView::AddDirectory);
    connect(start, &QPushButton::clicked, this, [this] {
        if (selected.isValid()) {
            emit Launch(selected);
        }
    });
    connect(edit, &QPushButton::clicked, this, [this] { EditGame(selected_path); });
    Select({});
}

void HomeView::EditGame(const QString& path) {
    const auto it = std::ranges::find_if(tiles, [&path](auto* t) { return t->path == path; });
    if (it != tiles.end() && (*it)->index.isValid() && GameArt::Edit((*it)->index, this)) {
        Populate(model);
    }
}

void HomeView::Populate(const QStandardItemModel* new_model) {
    model = new_model;
    // A tile's menu may still be open, so don't delete it yet
    for (GameTile* tile : tiles) {
        tile->setParent(nullptr);
        tile->deleteLater();
    }
    tiles.clear();
    QSet<QString> seen;
    for (int i = 0; i < model->rowCount(); ++i) {
        const QModelIndex folder = model->index(i, 0);
        const int type = folder.data(GameListItem::TypeRole).toInt();
        if (type != static_cast<int>(GameListItemType::CustomDir) &&
            type != static_cast<int>(GameListItemType::InstalledDir)) {
            continue;
        }
        for (int j = 0; j < model->rowCount(folder); ++j) {
            const QModelIndex index = model->index(j, 0, folder);
            const QString path = index.data(GameListItemPath::FullPathRole).toString();
            if (path.isEmpty() || seen.contains(path)) {
                continue;
            }
            seen.insert(path);
            auto* tile = new GameTile(index, grid->parentWidget());
            tile->launch = [this, tile] {
                if (tile->index.isValid()) {
                    emit Launch(tile->index);
                }
            };
            tile->menu = [this, tile](QPoint pos) {
                if (tile->index.isValid()) {
                    emit ContextMenu(tile->index, pos);
                }
            };
            connect(tile, &QPushButton::toggled, this, [this, tile](bool on) {
                if (on) {
                    Select(tile->index);
                }
            });
            tiles.push_back(tile);
        }
    }
    std::ranges::sort(tiles, [](const GameTile* a, const GameTile* b) {
        return a->title.localeAwareCompare(b->title) < 0;
    });

    auto it = std::ranges::find_if(tiles, [this](auto* t) { return t->path == selected_path; });
    if (it == tiles.end()) {
        it = tiles.begin();
    }
    if (it == tiles.end()) {
        Select({});
    } else {
        (*it)->setChecked(true);
    }
    Arrange();
}

void HomeView::SetFilter(const QString& text) {
    filter = text;
    Arrange();
}

void HomeView::Select(const QPersistentModelIndex& index) {
    selected = index;
    const bool valid = index.isValid();
    const QPixmap original =
        valid ? index.data(GameListItemPath::IconRole).value<QPixmap>() : QPixmap{};
    const QPixmap cover = valid ? GameArt::Cover(index) : QPixmap{};
    const QPixmap& icon = cover.isNull() ? original : cover;
    hero->setStyleSheet(QStringLiteral("#HomeHero { background: %1; border-radius: 28px; }")
                            .arg(HeroColor(icon).name()));
    hero_icon->setPixmap(GameImage(cover, original, HeroImage, devicePixelRatioF()));
    hero_icon->setVisible(valid);
    start->setVisible(valid);
    edit->setVisible(valid);
    if (!valid) {
        hero_title->setText(tr("Add your games"));
        hero_detail->setText(tr("Click + to choose the folder where you keep them."));
        hero_detail->show();
        return;
    }
    selected_path = index.data(GameListItemPath::FullPathRole).toString();
    hero_title->setText(GameArt::Name(index));
    const QString played = index.sibling(index.row(), GameList::COLUMN_PLAY_TIME).data().toString();
    hero_detail->setText(tr("Play time: %1").arg(played));
    hero_detail->setVisible(!played.isEmpty());
}

void HomeView::Arrange() {
    columns = std::max(1, (scroll->viewport()->width() + TileGap) / (TileWidth + TileGap));
    while (QLayoutItem* item = grid->takeAt(0)) {
        delete item;
    }
    int n = 0;
    for (GameTile* tile : tiles) {
        const bool match = filter.isEmpty() || tile->title.contains(filter, Qt::CaseInsensitive) ||
                           tile->path.contains(filter, Qt::CaseInsensitive);
        tile->setVisible(match);
        if (match) {
            grid->addWidget(tile, n / columns, n % columns, Qt::AlignTop);
            ++n;
        }
    }
    grid->addWidget(add_tile, n / columns, n % columns, Qt::AlignCenter);
    add_tile->show();
}

void HomeView::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    layout()->activate();
    panel->layout()->activate();
    Arrange();
}
