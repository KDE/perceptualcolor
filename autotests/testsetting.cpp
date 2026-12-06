// SPDX-FileCopyrightText: Lukas Sommer <sommerluk@gmail.com>
// SPDX-License-Identifier: BSD-2-Clause OR MIT

// First included header is the public header of the class we are testing;
// this forces the header to be self-contained.
#include "setting.h"

#include <limits>
#include <qdebug.h>
#include <qfile.h>
#include <qobject.h>
#include <qobjectdefs.h>
#include <qpointer.h>
#include <qsettings.h>
#include <qsignalspy.h>
#include <qstring.h>
#include <qstringliteral.h>
#include <qstringview.h>
#include <qswap.h>
#include <qtest.h>
#include <qtestcase.h>
#include <qtmetamacros.h>
#include <qtypeinfo.h>
#include <qvariant.h>
#include <type_traits>

#include "perceptualcolornamespace.h"
#include "settingbase.h"
#include "settings.h"

namespace PerceptualColor
{
class TestSetting : public QObject
{
    Q_OBJECT

public:
    explicit TestSetting(QObject *parent = nullptr)
        : QObject(parent)
    {
    }

    static constexpr int min = std::numeric_limits<int>::min();
    static constexpr int max = std::numeric_limits<int>::max();

    enum class MyEnum { //
        negative = min, //
        zero = 0, //
        middle = 5, //
        high = max //
    };
    Q_ENUM(MyEnum);

private:
    static inline constexpr QStringView organization{u"kde.org"};
    // Avoid side-effects on the actual configuration file of the actual
    // library: Use a value different application name:
    static inline constexpr QStringView application{u"libperceptualcolortestsettings"};

private Q_SLOTS:
    void initTestCase()
    {
        // Called before the first test function is executedQFile file(fileName);

        const QString fileName = QSettings(QSettings::IniFormat, //
                                           QSettings::UserScope, //
                                           organization.toString(), //
                                           application.toString())
                                     .fileName();
        QFile(fileName).remove();
    }

    void cleanupTestCase()
    {
        // Called after the last test function was executed

        const QString fileName = QSettings(QSettings::IniFormat, //
                                           QSettings::UserScope, //
                                           organization.toString(), //
                                           application.toString())
                                     .fileName();
        QFile(fileName).remove();
    }

    void init()
    {
        // Called before each test function is executed

        const QString fileName = QSettings(QSettings::IniFormat, //
                                           QSettings::UserScope, //
                                           organization.toString(), //
                                           application.toString())
                                     .fileName();
        QFile(fileName).remove();
    }

    void cleanup()
    {
        // Called after every test function

        const QString fileName = QSettings(QSettings::IniFormat, //
                                           QSettings::UserScope, //
                                           organization.toString(), //
                                           application.toString())
                                     .fileName();
        QFile(fileName).remove();
    }

#ifndef MSVC_DLL
    // The automatic export of otherwise private symbols on MSVC
    // shared libraries via CMake's WINDOWS_EXPORT_ALL_SYMBOLS property
    // does not work well for Qt meta objects, resulting in non-functional
    // signals. Since the following unit tests require signals, it cannot be
    // built for MSVC shared libraries.

    void testConstuctorDestructor()
    {
        Settings mySettings(QSettings::UserScope, //
                            organization.toString(), //
                            application.toString());
        {
            Setting<int> mySetting(QStringLiteral("group/key"), //
                                   &mySettings,
                                   nullptr);
        }
    }

    void testParent()
    {
        Settings mySettings(QSettings::UserScope, //
                            organization.toString(), //
                            application.toString());
        QPointer<Setting<int>> mySetting;
        {
            QObject myParent;
            mySetting = new Setting<int>( //
                QStringLiteral("group/key"), //
                &mySettings,
                &myParent);
            QCOMPARE(mySetting.data()->parent(), &myParent);
        }
        QVERIFY(mySetting.isNull());
    }

    void testGetSetSignal()
    {
        Settings mySettings(QSettings::UserScope, //
                            organization.toString(), //
                            application.toString());

        Setting<QString> tab(QStringLiteral("group/testsetting"), &mySettings);

        const QString newTab1 = QStringLiteral("testTab");
        tab.setValue(newTab1);
        QCOMPARE(tab.m_value, newTab1);
        QCOMPARE(tab.value(), newTab1);

        QSignalSpy spy(&tab, &PerceptualColor::SettingBase::valueChanged);

        const QString newTab2 = QStringLiteral("differentTestTab");
        tab.setValue(newTab2);
        tab.setValue(newTab2); // Intentional duplicate
        QCOMPARE(tab.m_value, newTab2);
        QCOMPARE(tab.value(), newTab2);
        QVERIFY(spy.isValid());
        // The second call to the setter with an identical value
        // should not trigger a signal.
        QCOMPARE(spy.size(), 1);
    }

    void testUpdateFromSettings()
    {
        Settings mySettings(QSettings::UserScope, //
                            organization.toString(), //
                            application.toString());

        const QString key = QStringLiteral("group/testupdatefromsetting");
        Setting<QString> tab(key, //
                             &mySettings);

        const QString newTab1 = QStringLiteral("testTab");
        tab.setValue(newTab1);
        QCOMPARE(tab.m_value, newTab1);
        QCOMPARE(tab.value(), newTab1);

        const QString newTab2 = QStringLiteral("differentTestTab");
        tab.underlyingQSettings()->setValue(key, newTab2);
        QCOMPARE(tab.m_value, newTab1);
        QCOMPARE(tab.value(), newTab1);

        tab.updateFromQSettings();
        QCOMPARE(tab.m_value, newTab2);
        QCOMPARE(tab.value(), newTab2);
    }

    void testUpdateFromSettingsWithEnum()
    {
        Settings mySettings(QSettings::UserScope, //
                            organization.toString(), //
                            application.toString());

        const QString key = QStringLiteral("group/testupdatefromenumsetting");
        Setting<MyEnum> someEnum(key, //
                                 &mySettings);

        someEnum.setValue(MyEnum::zero);
        QCOMPARE(someEnum.m_value, MyEnum::zero);
        QCOMPARE(someEnum.value(), MyEnum::zero);

        someEnum.underlyingQSettings()->setValue( //
            key, //
            QVariant::fromValue(MyEnum::middle));
        QCOMPARE(someEnum.m_value, MyEnum::zero);
        QCOMPARE(someEnum.value(), MyEnum::zero);
        someEnum.updateFromQSettings();
        QCOMPARE(someEnum.m_value, MyEnum::middle);
        QCOMPARE(someEnum.value(), MyEnum::middle);

        someEnum.underlyingQSettings()->setValue( //
            key, //
            QVariant::fromValue(MyEnum::high));
        QCOMPARE(someEnum.m_value, MyEnum::middle);
        QCOMPARE(someEnum.value(), MyEnum::middle);
        someEnum.updateFromQSettings();
        QCOMPARE(someEnum.m_value, MyEnum::high);
        QCOMPARE(someEnum.value(), MyEnum::high);

        someEnum.underlyingQSettings()->setValue( //
            key, //
            QVariant::fromValue(MyEnum::negative));
        QCOMPARE(someEnum.m_value, MyEnum::high);
        QCOMPARE(someEnum.value(), MyEnum::high);
        someEnum.updateFromQSettings();
        QCOMPARE(someEnum.m_value, MyEnum::negative);
        QCOMPARE(someEnum.value(), MyEnum::negative);
    }

    void testUpdateFromOtherSettingsWithEnum()
    {
        Settings mySettings(QSettings::UserScope, //
                            organization.toString(), //
                            application.toString());

        const QString key = QStringLiteral("group/testupdatefromotherenumsetting");
        Setting<ColorModel> someEnum(key, //
                                     &mySettings);

        someEnum.setValue(ColorModel::CielchD50);
        QCOMPARE(someEnum.m_value, ColorModel::CielchD50);
        QCOMPARE(someEnum.value(), ColorModel::CielchD50);

        someEnum.underlyingQSettings()->setValue( //
            key, //
            QVariant::fromValue(ColorModel::OklabD65));
        QCOMPARE(someEnum.m_value, ColorModel::CielchD50);
        QCOMPARE(someEnum.value(), ColorModel::CielchD50);
        someEnum.updateFromQSettings();
        QCOMPARE(someEnum.m_value, ColorModel::OklabD65);
        QCOMPARE(someEnum.value(), ColorModel::OklabD65);

        someEnum.underlyingQSettings()->setValue( //
            key, //
            QVariant::fromValue(ColorModel::SRgb_1));
        QCOMPARE(someEnum.m_value, ColorModel::OklabD65);
        QCOMPARE(someEnum.value(), ColorModel::OklabD65);
        someEnum.updateFromQSettings();
        QCOMPARE(someEnum.m_value, ColorModel::SRgb_1);
        QCOMPARE(someEnum.value(), ColorModel::SRgb_1);

        someEnum.underlyingQSettings()->setValue( //
            key, //
            QVariant::fromValue(ColorModel::XyzD65_1));
        QCOMPARE(someEnum.m_value, ColorModel::SRgb_1);
        QCOMPARE(someEnum.value(), ColorModel::SRgb_1);
        someEnum.updateFromQSettings();
        QCOMPARE(someEnum.m_value, ColorModel::XyzD65_1);
        QCOMPARE(someEnum.value(), ColorModel::XyzD65_1);
    }
#endif
};

} // namespace PerceptualColor

QTEST_MAIN(PerceptualColor::TestSetting)

// The following “include” is necessary because we do not use a header file:
#include "testsetting.moc"
