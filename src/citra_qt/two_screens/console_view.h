// Copyright 2026 Citra Emulator Project / Azahar Emulator Project
// Licensed under GPLv2 or any later version
// Refer to the misc/licenses/gplv2.txt file included.

#pragma once

#include <QRectF>
#include <QSet>
#include <QVector>
#include <QWidget>

class QHBoxLayout;

/// Hosts the render window and optionally draws a 3DS or a strip of controls around it.
class ConsoleView : public QWidget {
    Q_OBJECT

public:
    explicit ConsoleView(QWidget* parent = nullptr);

    void Attach(QWidget* render_window);
    void Detach(QWidget* render_window);
    void SetShell(bool enabled);
    void SetShowKeys(bool enabled);

    QSize minimumSizeHint() const override;

protected:
    bool eventFilter(QObject* object, QEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void hideEvent(QHideEvent* event) override;

private:
    struct Control {
        int id;
        QRectF rect;
        QString label;
        qreal radius;
    };

    void Relayout();
    void AddPad(int base, QPointF center, qreal size);
    void ReleaseMouse();

    QHBoxLayout* box;
    QVector<Control> controls;
    QSet<int> pressed_keys;
    QPointF origin;
    qreal scale = 1.0;
    int mouse_control = -1;
    bool shell = false;
    bool show_keys = false;
};
