// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once

#include <QObject>
#include <QString>

namespace QindaTK {

// AGENT-CONTRACT: the desktop's text preference as this process sees it: the
// application font the Qt platform theme supplies (family, fixed family and
// size) and every later change to it. Theme sizes its type ramp from here so
// an application needs no wiring to follow the desktop's font settings
// (D-364, docs/theming.md#system-text). Colours never come from here. Main
// thread only; owned by the library and never destroyed.
class SystemText final : public QObject {
    Q_OBJECT

public:
    enum class Policy { Follow, Ignore };

    [[nodiscard]] static SystemText *instance();

    // Follow unless `QINDATK_SYSTEM_TEXT` says otherwise ("0"/"off"/"false"
    // ignores, "1"/"on"/"true" follows). Unset, headless platforms
    // (`offscreen`, `minimal`) are ignored: they have no reader, and tests
    // and image grabs must not depend on the host's font settings.
    [[nodiscard]] static Policy policyFor(const QString &platformName, const QByteArray &environment);

    // False without a QGuiApplication, under an ignoring policy, or when the
    // application font has no usable size.
    [[nodiscard]] bool available() const;
    // Logical pixels of the application font; 0 when not available.
    [[nodiscard]] qreal pixelSize() const;
    [[nodiscard]] QString family() const;
    [[nodiscard]] QString fixedFamily() const;

signals:
    void changed();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    explicit SystemText(QObject *parent = nullptr);
    bool attach() const;
    void refresh();

    mutable bool m_attached = false;
    mutable Policy m_policy = Policy::Ignore;
    qreal m_pixelSize = 0.0;
    QString m_family;
    QString m_fixedFamily;
};

// Keeps a family the theme itself chose (a preset default, or the desktop
// family published earlier) in step with the desktop while leaving a family
// some author set (Theme.setFontFamilies, a JSON theme) alone.
struct FollowedFamily final {
    // `current` is the theme's family, `system` the desktop's or empty when
    // not followed. Returns the family to publish.
    [[nodiscard]] QString resolve(const QString &current, const QString &system);
    // Call after a preset chose `family` as its default.
    void presetApplied(const QString &family);
    // Call when an author named the family; it stays until the next preset.
    void authored();

private:
    QString m_presetDefault;
    bool m_authored = false;
};

} // namespace QindaTK
