// SPDX-License-Identifier: LGPL-3.0-or-later
#include "system_text.h"

#include <QEvent>
#include <QFont>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QScreen>

#include <cmath>

namespace QindaTK {

namespace {

// Sizes outside this range are a broken font description, not a preference.
constexpr qreal MinimumPixelSize = 6.0;
constexpr qreal MaximumPixelSize = 96.0;

qreal logicalPixelSize(const QFont &font)
{
    if (font.pixelSize() > 0) {
        return font.pixelSize();
    }
    const QScreen *screen = QGuiApplication::primaryScreen();
    const qreal dpi = screen != nullptr ? screen->logicalDotsPerInchY() : 96.0;
    return font.pointSizeF() * dpi / 72.0;
}

} // namespace

SystemText::SystemText(QObject *parent)
    : QObject(parent)
{
    attach();
}

SystemText *SystemText::instance()
{
    static SystemText *systemText = new SystemText();
    return systemText;
}

SystemText::Policy SystemText::policyFor(const QString &platformName, const QByteArray &environment)
{
    const QByteArray choice = environment.trimmed().toLower();
    if (choice == "0" || choice == "off" || choice == "false") {
        return Policy::Ignore;
    }
    if (choice == "1" || choice == "on" || choice == "true") {
        return Policy::Follow;
    }
    return platformName == QLatin1String("offscreen") || platformName == QLatin1String("minimal")
        ? Policy::Ignore : Policy::Follow;
}

// AGENT-GUARD: Theme can be created before the QGuiApplication exists (a
// static use in a host's main). Attach lazily on a later query instead of
// concluding once that there is no desktop.
bool SystemText::attach() const
{
    if (m_attached) {
        return true;
    }
    if (qGuiApp == nullptr) {
        return false;
    }
    auto *self = const_cast<SystemText *>(this);
    m_attached = true;
    m_policy = policyFor(QGuiApplication::platformName(), qgetenv("QINDATK_SYSTEM_TEXT"));
    if (m_policy == Policy::Follow) {
        // AGENT-NOTE: a platform theme change re-initialises the application
        // font without any application-level signal: Qt only sends
        // QEvent::ThemeChange to each window. An application-wide filter is
        // the one place both that and an explicit setFont() are visible.
        qGuiApp->installEventFilter(self);
        connect(qGuiApp, &QGuiApplication::primaryScreenChanged, self, &SystemText::refresh);
        self->refresh();
    }
    return true;
}

bool SystemText::available() const
{
    return attach() && m_policy == Policy::Follow && m_pixelSize > 0.0;
}

qreal SystemText::pixelSize() const
{
    return available() ? m_pixelSize : 0.0;
}

QString SystemText::family() const
{
    return available() ? m_family : QString();
}

QString SystemText::fixedFamily() const
{
    return available() ? m_fixedFamily : QString();
}

bool SystemText::eventFilter(QObject *, QEvent *event)
{
    switch (event->type()) {
    case QEvent::ApplicationFontChange:
    case QEvent::ApplicationPaletteChange:
    case QEvent::ThemeChange:
    // AGENT-GUARD: ThemeChange only reaches windows that exist. A platform
    // theme that loads its settings asynchronously can replace the font
    // before the first window is created; re-reading when a window gets its
    // native surface closes that gap. refresh() is a comparison when nothing
    // changed.
    case QEvent::PlatformSurface:
        refresh();
        break;
    default:
        break;
    }
    return false;
}

void SystemText::refresh()
{
    const QFont font = QGuiApplication::font();
    qreal pixelSize = logicalPixelSize(font);
    if (!std::isfinite(pixelSize) || pixelSize < MinimumPixelSize || pixelSize > MaximumPixelSize) {
        pixelSize = 0.0;
    }
    const QString family = font.family();
    const QString fixedFamily = QFontDatabase::systemFont(QFontDatabase::FixedFont).family();
    if (pixelSize == m_pixelSize && family == m_family && fixedFamily == m_fixedFamily) {
        return;
    }
    m_pixelSize = pixelSize;
    m_family = family;
    m_fixedFamily = fixedFamily;
    emit changed();
}

QString FollowedFamily::resolve(const QString &current, const QString &system)
{
    if (m_authored) {
        return current;
    }
    return system.isEmpty() ? m_presetDefault : system;
}

void FollowedFamily::presetApplied(const QString &family)
{
    m_presetDefault = family;
    m_authored = false;
}

void FollowedFamily::authored()
{
    m_authored = true;
}

} // namespace QindaTK
