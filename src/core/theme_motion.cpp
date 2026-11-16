// SPDX-License-Identifier: LGPL-3.0-or-later
#include "theme_presets.h"

#include "theme.h"

// Split from theme_presets.cpp, which holds the colour derivation and theme
// adoption, to keep both files within the repository's size rule.
namespace QindaTK {

void ThemePresets::applyMotion(Theme &theme, bool reduced)
{
    ThemeMetrics *motion = theme.motion();
    motion->rescale(1.0);
    if (reduced) {
        for (const QString &name : motion->names()) {
            // Dwell times (reading time) and gestureIdle (wheel steps grouped
            // into one edit) are not animation; reduced motion keeps them.
            if (name != QStringLiteral("tooltipTimeout")
                && name != QStringLiteral("toastTimeout")
                && name != QStringLiteral("gestureIdle")) {
                motion->insert(name, 0.0);
            }
        }
    }
}

} // namespace QindaTK
