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
#include "citra_qt/two_screens/home_view.h"

namespace {
constexpr int TileSize = 112;
constexpr int TileGap = 16;

QPixmap GameIcon(const QModelIndex& index) {
    return index.data(GameListItemPath::IconRole).value<QPixmap>();
}

QString GameTitle(const QModelIndex& index) {
    const QString title = index.data(GameListItemPath::TitleRole).toString().simplified();
    return title.isEmpty() ? QFileInfo(index.data(GameListItemPath::FullPathRole).toString())
                                 .completeBaseName()
                           : title;
}

/// Scales an icon in whole steps so its pixels stay sharp, then rounds the corners.
QPixmap RoundedIcon(const QPixmap& icon, int size, qreal dpr) {
    const int pixels = static_cast<int>(size * dpr);
    QPixmap out(pixels, pixels);
    out.fill(Qt::transparent);
    QPainter p(&out);
    p.setRenderHint(QPainter::Antialiasing);
    QPainterPath path;
    path.addRoundedRect(QRectF(0, 0, pixels, pixels), pixels * 0.16, pixels * 0.16);
    p.setClipPath(path);
    p.drawPixmap(0, 0, icon.scaled(pixels, pixels, Qt::IgnoreAspectRatio, Qt::FastTransformation));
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
        title = GameTitle(index_);
        icon = GameIcon(index_);
        setFixedSize(TileSize, TileSize);
        setCheckable(true);
        setAutoExclusive(true);
        setFocusPolicy(Qt::StrongFocus);
        setToolTip(title);
        setAccessibleName(title);
    }

    QPersistentModelIndex index;
    QString path;
    QString title;
    std::function<void()> launch;
    std::function<void(QPoint)> menu;

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        if (isChecked()) {
            p.setPen(QPen(QColor(0x16, 0x67, 0xB7), 4));
            p.drawRoundedRect(QRectF(2, 2, TileSize - 4, TileSize - 4), 22, 22);
        } else if (underMouse() || hasFocus()) {
            p.setPen(QPen(QColor(0xA9, 0xB8, 0xC6), 3));
            p.drawRoundedRect(QRectF(2, 2, TileSize - 4, TileSize - 4), 22, 22);
        }
        p.drawPixmap(8, 8, RoundedIcon(icon, 96, devicePixelRatioF()));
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
    QPixmap icon;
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
        "#HomeAction { background: #DFE6ED; color: #1E2A36; border: none; border-radius: 22px;"
        "  font-size: 14px; font-weight: 700; min-height: 44px; padding: 0 20px; }"
        "#HomeAction:hover, #HomeAction:focus { background: #CBD7E2; }"
        "#HomeAdd { background: transparent; color: #4A5B6B; border: 2px dashed #66788A;"
        "  border-radius: 20px; font-size: 32px; }"
        "#HomeAdd:hover, #HomeAdd:focus { background: #E6ECF2; }"));

    auto* outer = new QVBoxLayout(this);
    outer->setContentsMargins(24, 24, 24, 16);
    outer->setSpacing(16);

    // Top screen
    hero = new QWidget;
    hero->setObjectName(QStringLiteral("HomeHero"));
    hero->setAttribute(Qt::WA_StyledBackground);
    hero->setMaximumWidth(1000);
    hero->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    auto* hero_row = new QHBoxLayout(hero);
    hero_row->setContentsMargins(40, 20, 40, 20);
    hero_row->setSpacing(36);
    hero_icon = new QLabel;
    hero_icon->setFixedSize(192, 192);
    hero_row->addWidget(hero_icon);
    auto* text = new QVBoxLayout;
    hero_title = new QLabel;
    hero_title->setWordWrap(true);
    hero_title->setTextFormat(Qt::PlainText);
    hero_title->setStyleSheet(QStringLiteral("font-size: 36px; font-weight: 800;"));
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
    text->addWidget(start, 0, Qt::AlignLeft);
    text->addStretch(1);
    hero_row->addLayout(text, 1);

    // Bottom screen
    panel = new QWidget;
    panel->setObjectName(QStringLiteral("HomePanel"));
    panel->setAttribute(Qt::WA_StyledBackground);
    panel->setMaximumWidth(800);
    panel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    auto* panel_box = new QVBoxLayout(panel);
    panel_box->setContentsMargins(20, 20, 20, 20);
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
    centered(hero, 5);
    centered(panel, 6);

    add_tile = new QPushButton(QStringLiteral("+"), content);
    add_tile->setObjectName(QStringLiteral("HomeAdd"));
    add_tile->setFixedSize(TileSize - 8, TileSize - 8);
    add_tile->setToolTip(tr("Add a game folder"));
    add_tile->setAccessibleName(tr("Add a game folder"));
    connect(add_tile, &QPushButton::clicked, this, &HomeView::AddDirectory);
    connect(start, &QPushButton::clicked, this, [this] {
        if (selected.isValid()) {
            emit Launch(selected);
        }
    });
    Select({});
}

void HomeView::Populate(const QStandardItemModel* model) {
    qDeleteAll(tiles);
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
    const QPixmap icon = valid ? GameIcon(index) : QPixmap{};
    hero->setStyleSheet(QStringLiteral("#HomeHero { background: %1; border-radius: 28px; }")
                            .arg(HeroColor(icon).name()));
    hero_icon->setPixmap(icon.isNull() ? QPixmap{} : RoundedIcon(icon, 192, devicePixelRatioF()));
    hero_icon->setVisible(valid);
    start->setVisible(valid);
    if (!valid) {
        hero_title->setText(tr("Add your games"));
        hero_detail->setText(tr("Click + to choose the folder where you keep them."));
        hero_detail->show();
        return;
    }
    selected_path = index.data(GameListItemPath::FullPathRole).toString();
    hero_title->setText(GameTitle(index));
    const QString played = index.sibling(index.row(), GameList::COLUMN_PLAY_TIME).data().toString();
    hero_detail->setText(tr("Play time: %1").arg(played));
    hero_detail->setVisible(!played.isEmpty());
}

void HomeView::Arrange() {
    columns = std::max(1, (scroll->viewport()->width() + TileGap) / (TileSize + TileGap));
    while (QLayoutItem* item = grid->takeAt(0)) {
        delete item;
    }
    int n = 0;
    for (GameTile* tile : tiles) {
        const bool match = filter.isEmpty() || tile->title.contains(filter, Qt::CaseInsensitive) ||
                           tile->path.contains(filter, Qt::CaseInsensitive);
        tile->setVisible(match);
        if (match) {
            grid->addWidget(tile, n / columns, n % columns);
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
