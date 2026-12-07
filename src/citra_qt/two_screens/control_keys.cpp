// Copyright 2026 Citra Emulator Project / Azahar Emulator Project
// Licensed under GPLv2 or any later version
// Refer to the misc/licenses/gplv2.txt file included.

#include <array>
#include <QKeySequence>
#include <QObject>
#include "citra_qt/two_screens/control_keys.h"
#include "common/param_package.h"
#include "common/settings.h"
#include "input_common/keyboard.h"
#include "input_common/main.h"

namespace ControlKeys {

int KeyCode(int id) {
    const auto& profile = Settings::values.current_input_profile;
    Common::ParamPackage param;
    if (id >= 0 && id < Settings::NativeButton::NumButtons) {
        param = Common::ParamPackage(profile.buttons[id]);
    } else {
        static constexpr std::array dirs{"up", "down", "left", "right"};
        const int base = id >= CStick ? CStick : CirclePad;
        const int dir = id - base;
        if (dir < 0 || dir >= static_cast<int>(dirs.size())) {
            return 0;
        }
        const auto stick = base == CStick ? Settings::NativeAnalog::CStick
                                          : Settings::NativeAnalog::CirclePad;
        const Common::ParamPackage analog(profile.analogs[stick]);
        if (analog.Get("engine", "") != "analog_from_button") {
            return 0;
        }
        param = Common::ParamPackage(analog.Get(dirs[dir], ""));
    }
    return param.Get("engine", "") == "keyboard" ? param.Get("code", 0) : 0;
}

QString KeyName(int id) {
    switch (const int code = KeyCode(id)) {
    case 0:
        return QStringLiteral("-");
    case Qt::Key_Up:
        return QStringLiteral("↑");
    case Qt::Key_Down:
        return QStringLiteral("↓");
    case Qt::Key_Left:
        return QStringLiteral("←");
    case Qt::Key_Right:
        return QStringLiteral("→");
    case Qt::Key_Shift:
        return QObject::tr("Shift");
    case Qt::Key_Control:
        return QObject::tr("Ctrl");
    case Qt::Key_Alt:
        return QObject::tr("Alt");
    default:
        return QKeySequence(code).toString();
    }
}

void Press(int id, bool pressed) {
    const int code = KeyCode(id);
    auto* keyboard = InputCommon::GetKeyboard();
    if (code == 0 || !keyboard) {
        return;
    }
    if (pressed) {
        keyboard->PressKey(code);
    } else {
        keyboard->ReleaseKey(code);
    }
}

} // namespace ControlKeys
