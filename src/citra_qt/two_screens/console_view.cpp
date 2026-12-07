// Copyright 2026 Citra Emulator Project / Azahar Emulator Project
// Licensed under GPLv2 or any later version
// Refer to the misc/licenses/gplv2.txt file included.

#include <algorithm>
#include <cmath>
#include <QEvent>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include "citra_qt/two_screens/console_view.h"
#include "citra_qt/two_screens/control_keys.h"
#include "common/settings.h"

namespace {
// The 3DS drawing is laid out in 3DS pixels and scaled to the window.
constexpr qreal ShellWidth = 640;
constexpr qreal ShellHeight = 580;
constexpr QRectF ScreenArea{120, 24, 400, 480};
constexpr int StripHeight = 176;
constexpr int StripWidth = 720;
} // namespace

ConsoleView::ConsoleView(QWidget* parent) : QWidget(parent), box(new QHBoxLayout(this)) {
    box->setContentsMargins(0, 0, 0, 0);
    box->setSizeConstraint(QLayout::SetNoConstraint);
    hide();
}

void ConsoleView::Attach(QWidget* render_window) {
    box->addWidget(render_window);
    render_window->removeEventFilter(this);
    render_window->installEventFilter(this);
    setVisible(!render_window->isHidden());
}

void ConsoleView::Detach(QWidget* render_window) {
    render_window->removeEventFilter(this);
    box->removeWidget(render_window);
    hide();
}

void ConsoleView::SetShell(bool enabled) {
    shell = enabled;
    Relayout();
}

void ConsoleView::SetShowKeys(bool enabled) {
    show_keys = enabled;
    Relayout();
}

QSize ConsoleView::minimumSizeHint() const {
    if (shell) {
        return {static_cast<int>(ShellWidth), static_cast<int>(ShellHeight)};
    }
    return show_keys ? QSize{StripWidth, 480 + StripHeight} : QSize{400, 240};
}

bool ConsoleView::eventFilter(QObject* object, QEvent* event) {
    switch (event->type()) {
    case QEvent::ShowToParent:
        show();
        break;
    case QEvent::HideToParent:
        hide();
        break;
    case QEvent::KeyPress:
        pressed_keys.insert(static_cast<QKeyEvent*>(event)->key());
        update();
        break;
    case QEvent::KeyRelease:
        pressed_keys.remove(static_cast<QKeyEvent*>(event)->key());
        update();
        break;
    case QEvent::FocusOut:
        pressed_keys.clear();
        update();
        break;
    default:
        break;
    }
    return QWidget::eventFilter(object, event);
}

void ConsoleView::AddPad(int base, QPointF center, qreal size) {
    const bool dpad = base == Settings::NativeButton::Up;
    const QPointF offsets[] = {{0, -size}, {0, size}, {-size, 0}, {size, 0}};
    for (int i = 0; i < 4; ++i) {
        const QPointF pos = center + offsets[i];
        controls.push_back({base + i, QRectF(pos.x() - size / 2, pos.y() - size / 2, size, size),
                            QString{}, dpad ? 4 : size / 2});
    }
}

void ConsoleView::Relayout() {
    controls.clear();
    QMargins margins;
    namespace B = Settings::NativeButton;
    const auto face = [this](qreal x, qreal y) {
        const auto add = [this](int id, qreal cx, qreal cy, const QString& label) {
            controls.push_back({id, QRectF(cx - 16, cy - 16, 32, 32), label, 16});
        };
        add(B::A, x + 28, y, QStringLiteral("A"));
        add(B::B, x, y + 28, QStringLiteral("B"));
        add(B::X, x, y - 28, QStringLiteral("X"));
        add(B::Y, x - 28, y, QStringLiteral("Y"));
    };
    const auto pill = [this](int id, qreal x, qreal y, qreal w, const QString& label) {
        controls.push_back({id, QRectF(x, y, w, 26), label, 8});
    };

    if (shell) {
        scale = std::min(width() / ShellWidth, height() / ShellHeight);
        origin = {(width() - ShellWidth * scale) / 2, (height() - ShellHeight * scale) / 2};
        const int left = std::lround(origin.x() + ScreenArea.left() * scale);
        const int top = std::lround(origin.y() + ScreenArea.top() * scale);
        const int w = std::lround(ScreenArea.width() * scale);
        const int h = std::lround(ScreenArea.height() * scale);
        margins = {left, top, std::max(0, width() - left - w), std::max(0, height() - top - h)};

        AddPad(ControlKeys::CirclePad, {58, 356}, 24);
        AddPad(B::Up, {58, 460}, 24);
        face(582, 356);
        AddPad(ControlKeys::CStick, {582, 460}, 20);
        pill(B::L, 10, 278, 48, QStringLiteral("L"));
        pill(B::ZL, 62, 278, 40, QStringLiteral("ZL"));
        pill(B::ZR, 538, 278, 40, QStringLiteral("ZR"));
        pill(B::R, 582, 278, 48, QStringLiteral("R"));
        pill(B::Select, 212, 538, 66, QStringLiteral("SELECT"));
        pill(B::Home, 287, 538, 66, QStringLiteral("HOME"));
        pill(B::Start, 362, 538, 66, QStringLiteral("START"));
    } else if (show_keys) {
        scale = 1.0;
        origin = {(width() - StripWidth) / 2.0, static_cast<qreal>(height() - StripHeight)};
        margins.setBottom(StripHeight);

        AddPad(ControlKeys::CirclePad, {70, 106}, 28);
        AddPad(B::Up, {180, 106}, 28);
        AddPad(ControlKeys::CStick, {540, 106}, 28);
        face(650, 106);
        pill(B::L, 20, 10, 60, QStringLiteral("L"));
        pill(B::ZL, 90, 10, 60, QStringLiteral("ZL"));
        pill(B::ZR, 570, 10, 60, QStringLiteral("ZR"));
        pill(B::R, 640, 10, 60, QStringLiteral("R"));
        pill(B::Start, 322, 46, 76, QStringLiteral("START"));
        pill(B::Select, 322, 82, 76, QStringLiteral("SELECT"));
        pill(B::Home, 322, 118, 76, QStringLiteral("HOME"));
    }
    box->setContentsMargins(margins);
    updateGeometry();
    update();
}

void ConsoleView::paintEvent(QPaintEvent*) {
    if (!shell && !show_keys) {
        return;
    }
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.fillRect(rect(), shell ? QColor(0xCB, 0xD5, 0xDF) : QColor(0x1E, 0x2A, 0x36));
    p.translate(origin);
    p.scale(scale, scale);
    p.setPen(Qt::NoPen);

    if (shell) {
        // The bezels match the renderer's background so the screens look set into the body.
        const QColor bezel = QColor::fromRgbF(Settings::values.bg_red.GetValue(),
                                              Settings::values.bg_green.GetValue(),
                                              Settings::values.bg_blue.GetValue());
        const QColor body(0x1F, 0x7A, 0x8C);
        p.setBrush(body.darker(150));
        p.drawRect(QRectF(60, 250, 520, 30)); // Hinge
        p.setBrush(body);
        p.drawRoundedRect(QRectF(0, 0, ShellWidth, 262), 24, 24);
        p.drawRoundedRect(QRectF(0, 268, ShellWidth, ShellHeight - 268), 24, 24);
        p.setBrush(bezel);
        p.drawRoundedRect(QRectF(14, 12, ShellWidth - 28, 244), 16, 16);
        p.drawRoundedRect(QRectF(108, 270, 424, 250), 12, 12);
        p.drawRect(QRectF(120, 250, 400, 30));
        // Wells behind the two sticks
        p.setBrush(body.darker(135));
        p.drawEllipse(QPointF(58, 356), 42, 42);
        p.drawEllipse(QPointF(582, 460), 36, 36);
    }

    for (const Control& c : controls) {
        const int code = ControlKeys::KeyCode(c.id);
        const bool down = mouse_control == c.id || (code != 0 && pressed_keys.contains(code));
        p.setPen(Qt::NoPen);
        p.setBrush(down    ? QColor(0xFF, 0xD1, 0x66)
                   : shell ? QColor(0x2A, 0x31, 0x38)
                           : QColor(0x4A, 0x5B, 0x6B));
        p.drawRoundedRect(c.rect, c.radius, c.radius);
        p.setPen(down ? QColor(0x1E, 0x2A, 0x36) : Qt::white);

        QFont font = p.font();
        font.setBold(true);
        if (!show_keys) {
            font.setPixelSize(c.label.size() > 2 ? 10 : 13);
            p.setFont(font);
            p.drawText(c.rect, Qt::AlignCenter, c.label);
            continue;
        }
        const QString key = ControlKeys::KeyName(c.id);
        const QString text = c.rect.height() < 30 && !c.label.isEmpty()
                                 ? c.label + QStringLiteral("  ") + key
                                 : key;
        QRectF key_rect = c.rect;
        if (c.rect.height() >= 30 && !c.label.isEmpty()) {
            font.setPixelSize(8);
            p.setFont(font);
            p.drawText(c.rect.adjusted(0, 3, 0, 0), Qt::AlignHCenter | Qt::AlignTop, c.label);
            key_rect.adjust(0, 8, 0, 0);
        }
        int size = 13;
        do {
            font.setPixelSize(size);
        } while (QFontMetricsF(font).horizontalAdvance(text) > c.rect.width() - 2 && --size > 6);
        p.setFont(font);
        p.drawText(key_rect, Qt::AlignCenter, text);
    }
}

void ConsoleView::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    Relayout();
}

void ConsoleView::mousePressEvent(QMouseEvent* event) {
    if (event->button() != Qt::LeftButton) {
        return;
    }
    const QPointF pos = (event->position() - origin) / scale;
    for (const Control& c : controls) {
        if (c.rect.contains(pos)) {
            mouse_control = c.id;
            ControlKeys::Press(c.id, true);
            update();
            return;
        }
    }
}

void ConsoleView::mouseReleaseEvent(QMouseEvent*) {
    ReleaseMouse();
}

void ConsoleView::hideEvent(QHideEvent* event) {
    ReleaseMouse();
    pressed_keys.clear();
    QWidget::hideEvent(event);
}

void ConsoleView::ReleaseMouse() {
    if (mouse_control >= 0) {
        ControlKeys::Press(mouse_control, false);
        mouse_control = -1;
        update();
    }
}
