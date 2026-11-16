// SPDX-License-Identifier: LGPL-3.0-or-later
#include "density.h"
#include "system_text.h"
#include "theme.h"

#include <QFont>
#include <QGuiApplication>
#include <QScreen>
#include <QtTest>

#include <cmath>

using namespace QindaTK;

// D-364: the type ramp follows the application font. The suite forces the
// follow policy because ctest runs on the offscreen platform, where the
// default policy ignores the desktop (see policyDefaults below).
class TstSystemText final : public QObject {
    Q_OBJECT

    static void setApplicationPixelSize(int pixels, const QString &family = QStringLiteral("QindaTK Test Sans"))
    {
        QFont font(family);
        font.setPixelSize(pixels);
        QGuiApplication::setFont(font);
    }

private slots:
    void initTestCase()
    {
        // Before the first Theme use: the policy is read when SystemText attaches.
        qputenv("QINDATK_SYSTEM_TEXT", "1");
    }
    void init()
    {
        Density::instance()->setMode(Density::Compact);
        Density::instance()->setScaleFonts(false);
        Density::instance()->setTextScale(1.0);
        Density::instance()->setFollowSystemText(true);
        setApplicationPixelSize(12);
        Theme::instance()->applyPreset(QStringLiteral("sloom-dark"));
    }
    void policyDefaults()
    {
        using Policy = SystemText::Policy;
        QCOMPARE(SystemText::policyFor(QStringLiteral("wayland"), {}), Policy::Follow);
        QCOMPARE(SystemText::policyFor(QStringLiteral("xcb"), {}), Policy::Follow);
        QCOMPARE(SystemText::policyFor(QStringLiteral("offscreen"), {}), Policy::Ignore);
        QCOMPARE(SystemText::policyFor(QStringLiteral("minimal"), {}), Policy::Ignore);
        QCOMPARE(SystemText::policyFor(QStringLiteral("offscreen"), "1"), Policy::Follow);
        QCOMPARE(SystemText::policyFor(QStringLiteral("offscreen"), " On "), Policy::Follow);
        QCOMPARE(SystemText::policyFor(QStringLiteral("wayland"), "0"), Policy::Ignore);
        QCOMPARE(SystemText::policyFor(QStringLiteral("wayland"), "false"), Policy::Ignore);
        QCOMPARE(SystemText::policyFor(QStringLiteral("wayland"), "nonsense"), Policy::Follow);
    }
    void presetSizeIsUnchangedAtTheReferenceFont()
    {
        const ThemeFont *font = Theme::instance()->font();
        QCOMPARE(font->micro(), 9.0);
        QCOMPARE(font->caption(), 10.0);
        QCOMPARE(font->body(), 12.0);
        QCOMPARE(font->display(), 20.0);
        QCOMPARE(Theme::instance()->size()->metric(QStringLiteral("control")), 24.0);
    }
    void rampFollowsTheApplicationFontAndKeepsItsProportions()
    {
        Theme *theme = Theme::instance();
        QSignalSpy changed(theme, &Theme::changed);
        setApplicationPixelSize(18);
        QVERIFY(changed.count() >= 1);
        QCOMPARE(theme->font()->body(), 18.0);
        QCOMPARE(theme->font()->caption(), 15.0);
        QCOMPARE(theme->font()->small(), 17.0); // 11 x 1.5 = 16.5
        QCOMPARE(theme->font()->title(), 24.0);
        QCOMPARE(theme->font()->display(), 30.0);
        // Text-bearing rows grow with the text (finishUpdate minimums).
        QCOMPARE(theme->size()->metric(QStringLiteral("control")), 30.0);
        QCOMPARE(theme->size()->metric(QStringLiteral("row")), 28.0);
        QCOMPARE(theme->size()->metric(QStringLiteral("menuItem")), 28.0);
        setApplicationPixelSize(12);
        QCOMPARE(theme->font()->body(), 12.0);
        QCOMPARE(theme->size()->metric(QStringLiteral("control")), 24.0);
    }
    void pointSizesUseTheScreenResolution()
    {
        QFont font(QStringLiteral("QindaTK Test Sans"));
        font.setPointSizeF(13.0);
        QGuiApplication::setFont(font);
        const qreal dpi = QGuiApplication::primaryScreen()->logicalDotsPerInchY();
        QCOMPARE(Theme::instance()->font()->body(), std::round(13.0 * dpi / 72.0));
    }
    void userTextZoomMultipliesTheSystemSize()
    {
        setApplicationPixelSize(18);
        Density::instance()->setTextScale(1.5);
        QCOMPARE(Theme::instance()->font()->body(), 27.0);
    }
    void anApplicationCanOptOutAndBackIn()
    {
        Theme *theme = Theme::instance();
        const QString presetFamily = [theme] {
            Density::instance()->setFollowSystemText(false);
            return theme->font()->family();
        }();
        setApplicationPixelSize(18);
        QCOMPARE(theme->font()->body(), 12.0);
        QCOMPARE(theme->font()->family(), presetFamily);
        Density::instance()->setFollowSystemText(true);
        QCOMPARE(theme->font()->body(), 18.0);
        QCOMPARE(theme->font()->family(), QStringLiteral("QindaTK Test Sans"));
        Density::instance()->setFollowSystemText(false);
        QCOMPARE(theme->font()->family(), presetFamily);
    }
    void desktopTokensAreNotScaledTwice()
    {
        Theme *theme = Theme::instance();
        setApplicationPixelSize(18);
        const QVariantMap tokens{
            {QStringLiteral("bg"), QVariantMap{{QStringLiteral("base"), QColor("#101010")}}},
            {QStringLiteral("fg"), QVariantMap{{QStringLiteral("default"), QColor("#eeeeee")}}},
            {QStringLiteral("accent"), QVariantMap{{QStringLiteral("default"), QColor("#3399ff")},
                                                    {QStringLiteral("fg"), QColor("#000000")}}},
            {QStringLiteral("type"), QVariantMap{{QStringLiteral("fontFamily"), QStringLiteral("Token Sans")},
                                                  {QStringLiteral("caption"), 9.0},
                                                  {QStringLiteral("body"), 10.5}}},
        };
        QVERIFY(theme->applyQst(tokens));
        QCOMPARE(theme->font()->body(), 14.0);
        QCOMPARE(theme->font()->family(), QStringLiteral("Token Sans"));
        setApplicationPixelSize(24, QStringLiteral("Other Sans"));
        QCOMPARE(theme->font()->body(), 14.0);
        QCOMPARE(theme->font()->family(), QStringLiteral("Token Sans"));
        // A preset replaces the token ramp, so the desktop applies again.
        QVERIFY(theme->applyPreset(QStringLiteral("sloom-dark")));
        QCOMPARE(theme->font()->body(), 24.0);
        QCOMPARE(theme->font()->family(), QStringLiteral("Other Sans"));
    }
    void jsonRampKeepsItsProportionsAroundTheSystemBody()
    {
        Theme *theme = Theme::instance();
        setApplicationPixelSize(18);
        QVERIFY(theme->loadJson(QStringLiteral(
            R"({"colors":{"bg":"#101010"},"font":{"body":16,"caption":12}})")));
        QCOMPARE(theme->font()->body(), 18.0);
        QCOMPARE(theme->font()->caption(), 14.0); // 12 x 18 / 16 = 13.5
    }
    void authoredFamiliesWinUntilTheNextPreset()
    {
        Theme *theme = Theme::instance();
        QCOMPARE(theme->font()->family(), QStringLiteral("QindaTK Test Sans"));
        theme->setFontFamilies(QStringLiteral("Authored Sans"), QString());
        setApplicationPixelSize(18, QStringLiteral("Other Sans"));
        QCOMPARE(theme->font()->family(), QStringLiteral("Authored Sans"));
        QCOMPARE(theme->font()->body(), 18.0);
        QVERIFY(theme->loadJson(QStringLiteral(
            R"({"colors":{"bg":"#101010"},"font":{"family":"File Sans"}})")));
        setApplicationPixelSize(18, QStringLiteral("Third Sans"));
        QCOMPARE(theme->font()->family(), QStringLiteral("File Sans"));
        QVERIFY(theme->applyPreset(QStringLiteral("sloom-dark")));
        QCOMPARE(theme->font()->family(), QStringLiteral("Third Sans"));
    }
    void brokenFontSizesAreIgnored()
    {
        setApplicationPixelSize(18);
        setApplicationPixelSize(400);
        QCOMPARE(Theme::instance()->font()->body(), 12.0);
        QVERIFY(!SystemText::instance()->available());
    }
};

QTEST_MAIN(TstSystemText)
#include "tst_system_text.moc"
