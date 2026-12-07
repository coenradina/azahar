// Copyright 2026 Citra Emulator Project / Azahar Emulator Project
// Licensed under GPLv2 or any later version
// Refer to the misc/licenses/gplv2.txt file included.

#pragma once

#include <QPersistentModelIndex>
#include <QPushButton>
#include <QVector>
#include <QWidget>

class QGridLayout;
class QLabel;
class QScrollArea;
class QStandardItemModel;
class GameTile;

/// Home screen with the selected game above a grid of game icons.
class HomeView : public QWidget {
    Q_OBJECT

public:
    explicit HomeView(QWidget* parent = nullptr);

    void Populate(const QStandardItemModel* model);
    void SetFilter(const QString& text);
    /// Lets the user edit the name and icon of the game at this path
    void EditGame(const QString& path);

signals:
    void Launch(const QModelIndex& index);
    void ContextMenu(const QModelIndex& index, const QPoint& global_pos);
    void AddDirectory();
    void ControlsRequested();
    void PhoneRequested();
    void SettingsRequested();

protected:
    void resizeEvent(QResizeEvent* event) override;

private:
    void Select(const QPersistentModelIndex& index);
    void Arrange();

    QWidget* hero;
    QLabel* hero_icon;
    QLabel* hero_title;
    QLabel* hero_detail;
    QPushButton* start;
    QPushButton* edit;
    const QStandardItemModel* model = nullptr;
    QScrollArea* scroll;
    QWidget* panel;
    QGridLayout* grid;
    QVector<GameTile*> tiles;
    QPushButton* add_tile;
    QPersistentModelIndex selected;
    QString selected_path;
    QString filter;
    int columns = 0;
};
