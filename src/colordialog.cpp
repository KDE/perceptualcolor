// SPDX-FileCopyrightText: Lukas Sommer <sommerluk@gmail.com>
// SPDX-License-Identifier: BSD-2-Clause OR MIT

// Own headers
// First the interface, which forces the header to be self-contained.
#include "colordialog.h"
// Second, the private implementation.
#include "colordialog_p.h" // IWYU pragma: associated

#include "absolutecolor.h"
#include "chromahuediagram.h"
#include "colorpatch.h"
#include "completecolor.h"
#include "constpropagatingrawpointer.h"
#include "constpropagatinguniquepointer.h"
#include "customcolorpatch.h"
#include "genericcolor.h"
#include "gradientslider.h"
#include "helper.h"
#include "helperconstants.h"
#include "helperconversion.h"
#include "initializetranslation.h"
#include "lchvalues.h"
#include "logging.h"
#include "multispinbox.h"
#include "multispinboxsection.h"
#include "perceptualcolornamespace.h"
#include "perceptualsettings.h"
#include "portaleyedropper.h"
#include "rgbcolor.h"
#include "setting.h"
#include "swatchbook.h"
#include "wheelcolorpicker.h"
#include <algorithm>
#include <memory>
#include <optional>
#include <qaction.h>
#include <qapplication.h>
#include <qboxlayout.h>
#include <qbytearray.h>
#include <qchar.h>
#include <qcombobox.h>
#include <qcontainerfwd.h>
#include <qcoreapplication.h>
#include <qcoreevent.h>
#include <qdebug.h>
#include <qdialogbuttonbox.h>
#include <qevent.h>
#include <qflags.h>
#include <qformlayout.h>
#include <qgridlayout.h>
#include <qgroupbox.h>
#include <qguiapplication.h>
#include <qicon.h>
#include <qkeysequence.h>
#include <qlabel.h>
#include <qlineedit.h>
#include <qlist.h>
#include <qlogging.h>
#include <qloggingcategory.h>
#include <qminmax.h>
#include <qnumeric.h>
#include <qobject.h>
#include <qobjectdefs.h>
#include <qoverload.h>
#include <qpointer.h>
#include <qpushbutton.h>
#include <qregularexpression.h>
#include <qscreen.h>
#include <qshortcut.h>
#include <qsize.h>
#include <qsizepolicy.h>
#include <qspinbox.h>
#include <qstackedlayout.h>
#include <qstringbuilder.h>
#include <qstringliteral.h>
#include <qstyle.h>
#include <qstylehints.h>
#include <qswap.h>
#include <qtabwidget.h>
#include <qtoolbutton.h>
#include <qtypeinfo.h>
#include <qvalidator.h>
#include <qwidget.h>
#include <string.h>
#include <type_traits>
#include <utility>

namespace PerceptualColor
{

/*!
 * \brief Retranslate the UI with all user-visible strings.
 *
 * This function updates all user-visible strings by using
 * \c {Qt::tr()} to get up-to-date translations.
 *
 * This function is meant to be called at the end of the constructor and
 * additionally after each \c {QEvent::LanguageChange} event.
 *
 * \note This is the same concept as
 * \l {https://doc.qt.io/qt-5/designer-using-a-ui-file.html} {Qt Designer,
 * which also provides a function of the same name in
 * uic-generated code}.
 */
void ColorDialogPrivate::retranslateUi()
{
    // NOTE The default text format of QLabel and
    // similar components changes in Qt 6.13/6.14 per
    // https://www.qt.io/blog/psa-upcoming-changes-to-default-text-format-in-qt
    // For maximum compatibility, we always explicitly state /plain or /rich
    // in the semantic markup and on the code level, we use use
    // ::setTextFormat() explicitly whereever available.

    /*: @item/plain Percentage value in a spinbox. Range: 0%–100%. */
    const QString percentageInSpinbox = tr("%1%");

    /*: @item/plain Arc-degree value in a spinbox. Range: 0°–360°. */
    const QString arcDegreeInSpinbox = tr("%1°");

    m_cielchD50SpinBoxLabel->setTextFormat(Qt::PlainText);
    /*: @label:spinbox/plain Label for
    CIE’s CIELCH color model, based on Lightness,
    Chroma and Hue, and using the D50 illuminant as white point.*/
    m_cielchD50SpinBoxLabel->setText(tr("&CIELCH D50:"));

    m_oklchSpinBoxLabel->setTextFormat(Qt::PlainText);
    /*: @label:spinbox/plain Label for
    Oklch color model, based on Lightness, Chroma,
    Hue, and using the D65 illuminant as white point. */
    m_oklchSpinBoxLabel->setText(tr("O&klch:"));

    m_rgbSpinBoxLabel->setTextFormat(Qt::PlainText);
    /*: @label:spinbox/plain Label for
    RGB color model, based on Red, Green, Blue. */
    m_rgbSpinBoxLabel->setText(tr("&RGB:"));

    m_rgbLineEditLabel->setTextFormat(Qt::PlainText);
    /*: @label:textbox/plain Label for
     hexadecimal RGB representation *like #12ab45 */
    m_rgbLineEditLabel->setText(tr("He&x:"));

    const int swatchBookIndex = m_tabWidget->indexOf(m_swatchBookWrapperWidget);
    if (swatchBookIndex >= 0) {
        /*: @title:tab/rich
        The tab contains swatch books showing colors. */
        const auto mnemonic = tr("&Swatch book");
        m_tabWidget->setTabToolTip( //
            swatchBookIndex, //
            richTextMarker + fromPlainMnemonicToRichText(mnemonic));
        m_swatchBookTabShortcut->setKey(QKeySequence::mnemonic(mnemonic));
    }

    const int hueFirstIndex = m_tabWidget->indexOf(m_hueFirstWrapperWidget);
    if (hueFirstIndex >= 0) {
        /*: @title:tab/rich
        The tab contains a visual UI to choose first the hue, and in a
        second step chroma and lightness. */
        const auto mnemonic = tr("&Hue-based");
        m_tabWidget->setTabToolTip( //
            hueFirstIndex, //
            richTextMarker + fromPlainMnemonicToRichText(mnemonic));
        m_hueFirstTabShortcut->setKey(QKeySequence::mnemonic(mnemonic));
    }
    const int lightnessFirstIndex = //
        m_tabWidget->indexOf(m_lightnessFirstWrapperWidget);
    if (lightnessFirstIndex >= 0) {
        /*: @title:tab/rich
        The tab contains a visual UI to choose first the lightness, and in a
        second step chroma and hue.
        “Lightness” is different from “brightness”/“value”
        and should therefore get a different translation. */
        const auto mnemonic = tr("&Lightness-based");
        m_tabWidget->setTabToolTip( //
            lightnessFirstIndex, //
            richTextMarker + fromPlainMnemonicToRichText(mnemonic));
        m_lightnessFirstTabShortcut->setKey(QKeySequence::mnemonic(mnemonic));
    }
    const int numericIndex = //
        m_tabWidget->indexOf(m_numericalWidget);
    if (numericIndex >= 0) {
        /*: @title:tab/rich
        The tab contains a UI to describe the color with numbers: Spin boxes
        and line edits containing values like “#2A7845” or “RGB 85 45 12”. */
        const auto mnemonic = tr("&Numeric");
        m_tabWidget->setTabToolTip( //
            numericIndex, //
            richTextMarker + fromPlainMnemonicToRichText(mnemonic));
        m_numericalTabShortcut->setKey(QKeySequence::mnemonic(mnemonic));
    }

    m_hslSpinBoxLabel->setTextFormat(Qt::PlainText);
    /*: @label:spinbox/plain HSL (hue, saturation, lightness) */
    m_hslSpinBoxLabel->setText(tr("HS&L:"));

    m_hsvSpinBoxLabel->setTextFormat(Qt::PlainText);
    /*: @label:spinbox/plain HSV (hue, saturation, value) and HSB (hue, saturation,
    brightness) are two different names for the very same color model. */
    m_hsvSpinBoxLabel->setText(tr("HS&V/HSB:"));

    m_hwbSpinBoxLabel->setTextFormat(Qt::PlainText);
    /*: @label:spinbox/plain HWB (hue, whiteness, blackness) */
    m_hwbSpinBoxLabel->setText(tr("H&WB:"));

    /*: @action:button/plain */
    m_buttonOK->setText(tr("&OK"));

    /*: @action:button/plain */
    m_buttonCancel->setText(tr("&Cancel"));
    /*: @info:tooltip/rich Help text for RGB spinbox. */
    m_rgbSpinBox->setToolTip( //
        richTextMarker
        + tr("<p>Red: 0⁠–⁠255</p>"
             "<p>Green: 0⁠–⁠255</p>"
             "<p>Blue: 0⁠–⁠255</p>"));

    /*: @info:tooltip/rich Help text for hexadecimal code. */
    m_rgbLineEdit->setToolTip( //
        richTextMarker
        + tr("<p>Hexadecimal color code, as used in HTML: #RRGGBB</p>"
             "<p>RR: two-digit code for red: 00⁠–⁠FF</p>"
             "<p>GG: two-digit code for green: 00⁠–⁠FF</p>"
             "<p>BB: two-digit code for blue: 00⁠–⁠FF</p>"));

    /*: @info:tooltip/rich Help text for HSL (hue, saturation, lightness).
    Saturation: 0 means something on the grey axis; 255 means something
    between the grey axis and the most colorful color. This is different
    from “chroma” and should therefore get a different translation.
    Lightness: 0 means always black; 255 means always white. This is
    different from “brightness” and should therefore get a different
    translation. */
    m_hslSpinBox->setToolTip(richTextMarker
                             + tr("<p>Hue: 0°⁠–⁠360°</p>"
                                  "<p>HSL-Saturation: 0%⁠–⁠100%</p>"
                                  "<p>Lightness: 0%⁠–⁠100%</p>"));

    /*: @info:tooltip/rich Help text for HWB (hue, whiteness, blackness).
    The idea behind is that the hue defines the pure (maximum colorful) color.
    Than, white color can be added, creating a “tint”. Or black color
    can be added, creating a “shade”. Or both can be added, creating a “tone“.
    See https://en.wikipedia.org/wiki/Tint,_shade_and_tone for more
    information. 0% white + 0% black = pure color. 100% white
    + 0% black = white. 0% white + 100% black = black. 50% white + 50% black
    = gray. 50% white + 0% black = tint. 25% white + 25% black = tone.
    0% white + 50% black = shade. */
    m_hwbSpinBox->setToolTip(richTextMarker
                             + tr("<p>Hue: 0°⁠–⁠360°</p>"
                                  "<p>Whiteness: 0%⁠–⁠100%</p>"
                                  "<p>Blackness: 0%⁠–⁠100%</p>"));

    /*: @info:tooltip/rich Help text for HSV/HSB. HSV (hue, saturation, value)
    and HSB (hue, saturation, brightness) are two different names for the
    very same color model. Saturation: 0 means something between black and
    white; 255 means something between black and the most colorful color.
    This is different from “chroma” and should therefore get a different
    translation. Brightness/value: 0 means always black; 255 means something
    between white and the most colorful color. This is different from
    “lightness” and should therefore get a different translation. */
    m_hsvSpinBox->setToolTip(richTextMarker
                             + tr("<p>Hue: 0°⁠–⁠360°</p>"
                                  "<p>HSV/HSB-Saturation: 0%⁠–⁠100%</p>"
                                  "<p>Brightness/Value: 0%⁠–⁠100%</p>"));

    const auto myPercentagePrefixSuffix = getPrefixSuffix(percentageInSpinbox);
    m_alphaSpinBox->setPrefix(myPercentagePrefixSuffix.first);
    m_alphaSpinBox->setSuffix(myPercentagePrefixSuffix.second);

    /*: @label:slider/plain Accessible
    name for lightness slider. This is different
    from “brightness”/“value” and should therefore get a different
    translation. */
    m_lchLightnessSelector->setAccessibleName(tr("Lightness"));

    /*: @info:tooltip/rich Help text for CIELCH. “lightness” is different from
    “brightness”/“value” and should therefore get a different translation. */
    m_cielchD50SpinBox->setToolTip(richTextMarker
                                   + tr("<p>Lightness: 0%⁠–⁠100%</p>"
                                        "<p>Chroma: 0⁠–⁠%L1</p>"
                                        "<p>Hue: 0°⁠–⁠360°</p>")
                                         .arg(cielchD50Values.maximumChroma));

    constexpr double maxOklchChroma = oklchValues.maximumChroma;
    /*: @info:tooltip/rich Help text for Oklch. “lightness” is different from
    “brightness”/“value” and should therefore get a different translation. */
    m_oklchSpinBox->setToolTip(richTextMarker
                               + tr("<p>Lightness: %L1⁠–⁠%L2</p>"
                                    "<p>Chroma: %L3⁠–⁠%L4</p>"
                                    "<p>Hue: 0°⁠–⁠360°</p>"
                                    "<p>Whitepoint: D65</p>")
                                     .arg(0., 0, 'f', smallRangeDecimals())
                                     .arg(1., 0, 'f', smallRangeDecimals())
                                     .arg(0., 0, 'f', smallRangeDecimals())
                                     .arg(maxOklchChroma, 0, 'f', smallRangeDecimals()));

    m_alphaLabel->setTextFormat(Qt::PlainText);
    /*: @label:slider/plain An opacity of 0 means completely
    transparent. The higher the opacity value increases, the
    more opaque the colour becomes,  until it finally becomes
    completely opaque at the highest possible opacity value. */
    m_alphaLabel->setText(tr("Op&acity:"));

    /*: @label:slider/plain Accessible
    name for gradient slider. The higher the opacity value increases, the
    more opaque the colour becomes,  until it finally becomes
    completely opaque at the highest possible opacity value. */
    m_alphaGradientSlider->setAccessibleName(tr("Opacity"));

    // HSL spin box
    QList<MultiSpinBoxSection> hslSections = //
        m_hslSpinBox->format();
    if (hslSections.size() != 3) {
        qCWarning(logging) //
            << "Expected 3 sections in HSV MultiSpinBox, but got" //
            << hslSections.size() //
            << "instead. This is a bug in libperceptualcolor.";
    } else {
        hslSections[0].setFormatString(arcDegreeInSpinbox);
        hslSections[1].setFormatString( //
            m_multispinboxSectionSeparator + percentageInSpinbox);
        hslSections[2].setFormatString( //
            m_multispinboxSectionSeparator + percentageInSpinbox);
        m_hslSpinBox->setFormat(hslSections);
    }

    // HWB spin box
    QList<MultiSpinBoxSection> hwbSections = //
        m_hwbSpinBox->format();
    if (hwbSections.size() != 3) {
        qCWarning(logging) //
            << "Expected 3 sections in HSV MultiSpinBox, but got" //
            << hwbSections.size() //
            << "instead. This is a bug in libperceptualcolor.";
    } else {
        hwbSections[0].setFormatString(arcDegreeInSpinbox);
        hwbSections[1].setFormatString( //
            m_multispinboxSectionSeparator + percentageInSpinbox);
        hwbSections[2].setFormatString( //
            m_multispinboxSectionSeparator + percentageInSpinbox);
        m_hwbSpinBox->setFormat(hwbSections);
    }

    // HSV spin box
    QList<MultiSpinBoxSection> hsvSections = //
        m_hsvSpinBox->format();
    if (hsvSections.size() != 3) {
        qCWarning(logging) //
            << "Expected 3 sections in HSV MultiSpinBox, but got" //
            << hsvSections.size() //
            << "instead. This is a bug in libperceptualcolor.";
    } else {
        hsvSections[0].setFormatString(arcDegreeInSpinbox);
        hsvSections[1].setFormatString( //
            m_multispinboxSectionSeparator + percentageInSpinbox);
        hsvSections[2].setFormatString( //
            m_multispinboxSectionSeparator + percentageInSpinbox);
        m_hsvSpinBox->setFormat(hsvSections);
    }

    // CIELCH-D50 spin box
    QList<MultiSpinBoxSection> cielchD50Sections = //
        m_cielchD50SpinBox->format();
    if (cielchD50Sections.size() != 3) {
        qCWarning(logging) //
            << "Expected 3 sections in CIELCH-D50 MultiSpinBox, but got" //
            << cielchD50Sections.size() //
            << "instead. This is a bug in libperceptualcolor.";
    } else {
        cielchD50Sections[0].setFormatString( //
            percentageInSpinbox);
        cielchD50Sections[1].setFormatString( //
            m_multispinboxSectionSeparator + QStringLiteral("%1"));
        cielchD50Sections[2].setFormatString( //
            m_multispinboxSectionSeparator + arcDegreeInSpinbox);
        m_cielchD50SpinBox->setFormat(cielchD50Sections);
    }

    // Oklch spin box
    QList<MultiSpinBoxSection> oklchSections = //
        m_oklchSpinBox->format();
    if (oklchSections.size() != 3) {
        qCWarning(logging) //
            << "Expected 3 sections in Oklch MultiSpinBox, but got" //
            << oklchSections.size() //
            << "instead. This is a bug in libperceptualcolor.";
    } else {
        oklchSections[0].setFormatString(QStringLiteral("%1"));
        oklchSections[1].setFormatString( //
            m_multispinboxSectionSeparator + QStringLiteral("%1"));
        oklchSections[2].setFormatString( //
            m_multispinboxSectionSeparator + arcDegreeInSpinbox);
        m_oklchSpinBox->setFormat(oklchSections);
    }

    /*: @item/plain Name of the sRGB color space. */
    m_rgbGroupBox->setTitle(tr("sRGB"));

    if (m_eyedropperButton) {
        // Following KDE’s HIG, if the command requires additional user
        // interaction to complete, at the end of its label there should be an
        // elipsis (…)
        /*: @action:button/rich (eye dropper/pipette).
        A click on the button transforms the mouse cursor to a cross and lets
        the user choose a color from the screen by doing a left-click.
        Same text as in QColorDialog */
        const auto mnemonic = tr("&Pick screen color…");
        m_eyedropperButton->setToolTip( //
            richTextMarker + fromPlainMnemonicToRichText(mnemonic));
        m_eyedropperButton->setShortcut( //
            QKeySequence::mnemonic(mnemonic));
    }

    /*: @info:tooltip/rich Tooltip for the gamut-correction action.
    The icon for this action is only visible in the UI while the
    color value within the corresponding spinbox is an out-of-gamut
    value. A click on the icon will change the spinbox’s values to
    the nearest in-gamut color (and make the icon disappear). */
    const auto gamutMnemonic = //
        tr("Click to snap to nearest in-&gamut color");
    const QString gamutTooltip = //
        richTextMarker + fromPlainMnemonicToRichText(gamutMnemonic);
    const auto gamutShortcut = QKeySequence::mnemonic(gamutMnemonic);
    m_cielchD50SpinBoxGamutAction->setToolTip(gamutTooltip);
    m_cielchD50SpinBoxGamutAction->setShortcut(gamutShortcut);
    m_oklchSpinBoxGamutAction->setToolTip(gamutTooltip);
    m_oklchSpinBoxGamutAction->setShortcut(gamutShortcut);

    /*: @item:inlistbox/plain
    The swatch grid showing the basic colors like yellow,
    orange, red… Same text as in QColorDialog */
    m_swatchBookSelector->setItemText(0, tr("Basic colors"));

    /*: @item:inlistbox/plain
    The swatch grid showing the history of
    previously selected colors. */
    m_swatchBookSelector->setItemText(1, tr("History"));

    /*: @item:inlistbox/plain
    The swatch grid showing custom colors, allowing users to add or remove
    colors as desired. */
    m_swatchBookSelector->setItemText(2, tr("Custom Colors"));

    // NOTE No need to call
    //
    // q_pointer->adjustSize();
    //
    // because our layout adopts automatically to the
    // new size of the strings. Indeed, calling
    //
    // q_pointer->adjustSize();
    //
    // would change the height (!) of the widget: While it might seem
    // reasonable that the width changes when the strings change, the
    // height should not. We didn’t find the reason and didn’t manage
    // to reproduce this behaviour within the unit tests. But anyway
    // the call is not necessary, as mentioned earlier.
}

/*!
 * \brief Gamut icon for a given color scheme.
 */
QIcon ColorDialogPrivate::getGamutIcon()
{
    static const QStringList gamutIconNames //
        {
            QStringLiteral("data-warning"),
            QStringLiteral("dialog-warning-symbolic"),
        };
    return qIconFromTheme(QIcon::ThemeIcon::DialogWarning,
                          gamutIconNames, //
                          QStringLiteral("eye-exclamation"));
}

/*!
 * \brief Reloads all icons, adapting to the current color schema and
 * widget style. */
void ColorDialogPrivate::reloadIcons()
{
    static const QStringList swatchBookIcons //
        {QStringLiteral("paint-swatch"),
         // For “symbolic” (monochromatic) vs “full-color” icons, see
         // https://pointieststick.com/2023/08/12/how-all-this-icon-stuff-is-going-to-work-in-plasma-6/
         QStringLiteral("palette"),
         QStringLiteral("palette-symbolic")};
    const int swatchBookIndex = //
        m_tabWidget->indexOf(m_swatchBookWrapperWidget);
    if (swatchBookIndex >= 0) {
        m_tabWidget->setTabIcon(swatchBookIndex, //
                                qIconFromTheme(swatchBookIcons, //
                                               QStringLiteral("color-swatch")));
    }

    static const QStringList hueFirstIcons //
        {
            QStringLiteral("color-mode-hue-shift-positive"),
        };
    const int hueFirstIndex = //
        m_tabWidget->indexOf(m_hueFirstWrapperWidget);
    if (hueFirstIndex >= 0) {
        m_tabWidget->setTabIcon( //
            hueFirstIndex, //
            qIconFromTheme(hueFirstIcons, QStringLiteral("steering-wheel")));
    }

    static const QStringList lightnessFirstIcons //
        {
            QStringLiteral("brightness-high"),
        };
    const int lightnessFirstIndex = //
        m_tabWidget->indexOf(m_lightnessFirstWrapperWidget);
    if (lightnessFirstIndex >= 0) {
        m_tabWidget->setTabIcon( //
            lightnessFirstIndex, //
            qIconFromTheme(lightnessFirstIcons, QStringLiteral("brightness-2")));
    }

    static const QStringList numericIcons //
        {
            QStringLiteral("black_sum"),
        };
    const int numericIndex = //
        m_tabWidget->indexOf(m_numericalWidget);
    if (numericIndex >= 0) {
        m_tabWidget->setTabIcon( //
            numericIndex, //
            qIconFromTheme(numericIcons, QStringLiteral("123")));
    }

    // Gamut button for some spin boxes
    const QIcon gamutIcon = getGamutIcon();
    m_cielchD50SpinBoxGamutAction->setIcon(gamutIcon);
    m_oklchSpinBoxGamutAction->setIcon(gamutIcon);

    static const QStringList candidates //
        {
            QStringLiteral("color-picker"), //
            QStringLiteral("gtk-color-picker"), //
            QStringLiteral("tool_color_picker"), //
        };
    if (!m_eyedropperButton.isNull()) {
        m_eyedropperButton->setIcon( //
            qIconFromTheme(candidates, QStringLiteral("color-picker")));
    }

    const int iconSize = //
        m_tabWidget->style()->pixelMetric(QStyle::PM_LargeIconSize);
    // Alternative:
    // const auto &style = m_tabWidget->style();
    // const int iconSize = std::max({
    //     style->pixelMetric(QStyle::PM_ToolBarIconSize),
    //     style->pixelMetric(QStyle::PM_SmallIconSize),
    //     style->pixelMetric(QStyle::PM_TabBarIconSize),
    //     style->pixelMetric(QStyle::PM_ButtonIconSize)});
    m_tabWidget->setIconSize(QSize(iconSize, iconSize));
}

/*!
 * \brief Basic initialization.
 *
 * Code that is shared between the various overloaded constructors.
 */
void ColorDialogPrivate::initialize()
{
    // Do not show the “?” button in the window title. This button is displayed
    // by default on widgets that inherit from QDialog. But we do not want the
    // button because we do not provide What’s-This-help anyway, so having
    // the button would be confusing.
    q_pointer->setWindowFlag(Qt::WindowContextHelpButtonHint, false);

    // initialize colors
    m_wcsBasicColors = wcsBasicColors();
    m_wcsBasicDefaultColor = m_wcsBasicColors.value(4, 2);

    // create the graphical selectors
    m_swatchBookBasicColors = new SwatchBook(m_wcsBasicColors, //
                                             Qt::Orientation::Horizontal);
    auto swatchBookBasicColorsLayout = new QGridLayout();
    auto swatchBookBasicColorsLayoutWidget = new QWidget();
    swatchBookBasicColorsLayoutWidget->setLayout(swatchBookBasicColorsLayout);
    swatchBookBasicColorsLayoutWidget->setContentsMargins(0, 0, 0, 0);
    swatchBookBasicColorsLayout->setContentsMargins(0, 0, 0, 0);
    swatchBookBasicColorsLayout->addWidget(m_swatchBookBasicColors);
    swatchBookBasicColorsLayout->setRowStretch(1, 1);
    swatchBookBasicColorsLayout->setColumnStretch(1, 1);
    m_swatchBookHistory = new SwatchBook(QColorArray2D(), //
                                         Qt::Orientation::Vertical);
    auto swatchBookHistoryLayout = new QGridLayout();
    auto swatchBookHistoryLayoutWidget = new QWidget();
    swatchBookHistoryLayoutWidget->setLayout(swatchBookHistoryLayout);
    swatchBookHistoryLayoutWidget->setContentsMargins(0, 0, 0, 0);
    swatchBookHistoryLayout->setContentsMargins(0, 0, 0, 0);
    swatchBookHistoryLayout->addWidget(m_swatchBookHistory);
    swatchBookHistoryLayout->setRowStretch(1, 1);
    swatchBookHistoryLayout->setColumnStretch(1, 1);
    loadHistoryFromSettingsToSwatchBook();
    m_swatchBookCustomColors = new SwatchBook( //
        QColorArray2D(), //
        Qt::Orientation::Horizontal | Qt::Orientation::Vertical);
    m_swatchBookCustomColors->setEditable(true);
    auto swatchBookCustomColorsLayout = new QGridLayout();
    auto swatchBookCustomColorsLayoutWidget = new QWidget();
    swatchBookCustomColorsLayoutWidget->setLayout(swatchBookCustomColorsLayout);
    swatchBookCustomColorsLayoutWidget->setContentsMargins(0, 0, 0, 0);
    swatchBookCustomColorsLayout->setContentsMargins(0, 0, 0, 0);
    swatchBookCustomColorsLayout->addWidget(m_swatchBookCustomColors);
    swatchBookCustomColorsLayout->setRowStretch(1, 1);
    swatchBookCustomColorsLayout->setColumnStretch(1, 1);
    loadCustomColorsFromSettingsToSwatchBook();
    connect(m_swatchBookCustomColors, // sender
            &SwatchBook::swatchGridChanged, // signal
            this, // receiver
            [this](const QColorArray2D &newSwatches) {
                m_settings->customColors.setValue(newSwatches.toQList());
            });
    m_swatchBookStack = new QStackedLayout();
    m_swatchBookStack->addWidget(swatchBookBasicColorsLayoutWidget);
    m_swatchBookStack->addWidget(swatchBookHistoryLayoutWidget);
    m_swatchBookStack->addWidget(swatchBookCustomColorsLayoutWidget);
    QHBoxLayout *swatchBookInnerLayout = new QHBoxLayout();
    swatchBookInnerLayout->addLayout(m_swatchBookStack);
    swatchBookInnerLayout->addStretch();
    QVBoxLayout *swatchBookOuterLayout = new QVBoxLayout();
    m_swatchBookSelector = new QComboBox();
    m_swatchBookSelector->addItem(QString());
    m_swatchBookSelector->addItem(QString());
    m_swatchBookSelector->addItem(QString());
    connect(m_swatchBookSelector, //
            &QComboBox::currentIndexChanged,
            this,
            [this](int i) {
                switch (i) {
                case 0:
                    m_swatchBookStack->setCurrentIndex(0);
                    m_settings->swatchBookPage.setValue( //
                        PerceptualSettings::SwatchBookPage::BasicColors);
                    break;
                case 1:
                    m_swatchBookStack->setCurrentIndex(1);
                    m_settings->swatchBookPage.setValue( //
                        PerceptualSettings::SwatchBookPage::History);
                    break;
                case 2:
                    m_swatchBookStack->setCurrentIndex(2);
                    m_settings->swatchBookPage.setValue( //
                        PerceptualSettings::SwatchBookPage::CustomColors);
                    break;
                default:
                    break;
                };
            });
    swatchBookOuterLayout->addWidget(m_swatchBookSelector);
    swatchBookOuterLayout->addLayout(swatchBookInnerLayout);
    swatchBookOuterLayout->addStretch();
    m_swatchBookWrapperWidget = new QWidget();
    m_swatchBookWrapperWidget->setLayout(swatchBookOuterLayout);
    connect(&m_settings->history, //
            &Setting<PerceptualSettings::ColorList>::valueChanged,
            this,
            &ColorDialogPrivate::loadHistoryFromSettingsToSwatchBook);
    connect(&m_settings->customColors, //
            &Setting<PerceptualSettings::ColorList>::valueChanged,
            this,
            &ColorDialogPrivate::loadCustomColorsFromSettingsToSwatchBook);
    m_wheelColorPicker = new WheelColorPicker(m_projectionSpace);
    m_hueFirstWrapperWidget = new QWidget;
    QHBoxLayout *tempHueFirstLayout = new QHBoxLayout;
    tempHueFirstLayout->addWidget(m_wheelColorPicker);
    m_hueFirstWrapperWidget->setLayout(tempHueFirstLayout);

    m_lchLightnessSelector = new GradientSlider(m_projectionSpace);
    GenericColor blackLch;
    blackLch.first = 0;
    blackLch.second = 0;
    blackLch.third = 0;
    GenericColor whiteLch;
    whiteLch.first = m_lchValues.maximumLightness;
    whiteLch.second = 0;
    whiteLch.third = 0;
    m_lchLightnessSelector->setColors(blackLch, 1, whiteLch, 1);
    m_chromaHueDiagram = new ChromaHueDiagram(m_projectionSpace);
    QHBoxLayout *tempLightnesFirstLayout = new QHBoxLayout();
    tempLightnesFirstLayout->addWidget(m_lchLightnessSelector);
    tempLightnesFirstLayout->addWidget(m_chromaHueDiagram);
    m_lightnessFirstWrapperWidget = new QWidget();
    m_lightnessFirstWrapperWidget->setLayout(tempLightnesFirstLayout);

    initializePortalEyedropper();

    m_tabWidget = new QTabWidget;
    m_tabWidget->addTab(m_swatchBookWrapperWidget, QString());
    m_swatchBookTabShortcut = new QShortcut(q_pointer);
    connect(m_swatchBookTabShortcut, //
            &QShortcut::activated,
            this,
            [this]() {
                m_tabWidget->setCurrentIndex( //
                    m_tabWidget->indexOf(m_swatchBookWrapperWidget));
            });
    connect(m_swatchBookTabShortcut, //
            &QShortcut::activatedAmbiguously,
            this,
            [this]() {
                m_tabWidget->setCurrentIndex( //
                    m_tabWidget->indexOf(m_swatchBookWrapperWidget));
            });

    m_tabWidget->addTab(m_hueFirstWrapperWidget, QString());
    m_hueFirstTabShortcut = new QShortcut(q_pointer);
    connect(m_hueFirstTabShortcut, //
            &QShortcut::activated,
            this,
            [this]() {
                m_tabWidget->setCurrentIndex( //
                    m_tabWidget->indexOf(m_hueFirstWrapperWidget));
            });
    connect(m_hueFirstTabShortcut, //
            &QShortcut::activatedAmbiguously,
            this,
            [this]() {
                m_tabWidget->setCurrentIndex( //
                    m_tabWidget->indexOf(m_hueFirstWrapperWidget));
            });

    m_tabWidget->addTab(m_lightnessFirstWrapperWidget, QString());
    m_lightnessFirstTabShortcut = new QShortcut(q_pointer);
    connect(m_lightnessFirstTabShortcut, //
            &QShortcut::activated,
            this,
            [this]() {
                m_tabWidget->setCurrentIndex( //
                    m_tabWidget->indexOf(m_lightnessFirstWrapperWidget));
            });
    connect(m_lightnessFirstTabShortcut, //
            &QShortcut::activatedAmbiguously,
            this,
            [this]() {
                m_tabWidget->setCurrentIndex( //
                    m_tabWidget->indexOf(m_lightnessFirstWrapperWidget));
            });

    m_tabTable.insert(&m_swatchBookWrapperWidget, //
                      QStringLiteral("swatch"));
    m_tabTable.insert(&m_hueFirstWrapperWidget, //
                      QStringLiteral("hue-based"));
    m_tabTable.insert(&m_lightnessFirstWrapperWidget, //
                      QStringLiteral("lightness-based"));
    m_tabTable.insert(&m_numericalWidget, //
                      QStringLiteral("numerical"));
    connect(m_tabWidget, //
            &QTabWidget::currentChanged, //
            this, //
            &ColorDialogPrivate::saveCurrentTab);

    // Create the ColorPatch
    m_colorPatch = new CustomColorPatch();
    m_colorPatch->setExtraPrecision(m_extraPrecision);
    m_colorPatch->setMinimumSize(m_colorPatch->minimumSizeHint() * 1.5);
    QHBoxLayout *headerLayout = new QHBoxLayout();
    headerLayout->addWidget(m_colorPatch, 1);
    if (m_eyedropperButton) {
        m_eyedropperButton->setSizePolicy( //
            QSizePolicy::Minimum, // horizontal
            QSizePolicy::Minimum); // vertical
        headerLayout->addWidget(m_eyedropperButton,
                                // Do not grow the cell in the direction
                                // of the QBoxLayout:
                                0,
                                // No alignment: Fill the entire cell.
                                Qt::Alignment());
    }

    // Create widget for the numerical values
    m_numericalWidget = initializeNumericPage();
    m_numericalTabShortcut = new QShortcut(q_pointer);
    connect(m_numericalTabShortcut, //
            &QShortcut::activated,
            this,
            [this]() {
                m_tabWidget->setCurrentIndex( //
                    m_tabWidget->indexOf(m_numericalWidget));
            });
    connect(m_numericalTabShortcut, //
            &QShortcut::activatedAmbiguously,
            this,
            [this]() {
                m_tabWidget->setCurrentIndex( //
                    m_tabWidget->indexOf(m_numericalWidget));
            });

    // Create layout for graphical and numerical widgets
    m_selectorLayout = new QHBoxLayout();
    m_selectorLayout->addWidget(m_tabWidget);
    m_selectorLayout->addWidget(m_numericalWidget);

    // Create widgets for alpha value
    QHBoxLayout *m_alphaLayout = new QHBoxLayout();
    m_alphaGradientSlider = new GradientSlider(m_projectionSpace, Qt::Orientation::Horizontal);
    m_alphaGradientSlider->setSingleStep(singleStepAlpha);
    m_alphaGradientSlider->setPageStep(singleStepAlpha * pageStepFactor);
    m_alphaSpinBox = new QDoubleSpinBox();
    m_alphaSpinBox->setAlignment(Qt::AlignmentFlag::AlignRight);
    m_alphaSpinBox->setRange(0, 100);
    // The suffix is set in retranslateUi.
    m_alphaSpinBox->setDecimals(m_extraPrecision);
    m_alphaSpinBox->setSingleStep(singleStepAlpha * 100);
    // m_alphaSpinBox is of type QDoubleSpinBox which does not allow to
    // configure the pageStep.
    m_alphaLabel = new QLabel();
    m_alphaLabel->setBuddy(m_alphaSpinBox);
    m_alphaLayout->addWidget(m_alphaLabel);
    m_alphaLayout->addWidget(m_alphaGradientSlider);
    m_alphaLayout->addWidget(m_alphaSpinBox);

    // Create the default buttons
    // We use standard buttons, because these standard buttons are
    // created by Qt and have automatically the correct icons and so on
    // (as designated in the current platform and widget style).
    // Though we use standard buttons, (later) we set the text manually to
    // get full control over the translation. Otherwise, loading a
    // different translation files than the user’s QLocale::system()
    // default locale would not update the standard button texts.
    m_buttonBox = new QDialogButtonBox();
    // NOTE We start with the OK button, and not with the Cancel button.
    // This is because apparently, the first button becomes the default
    // one (though Qt documentation says differently). If Cancel would
    // be the first, it would become the default button, which is not
    // what we want. (Even QPushButton::setDefault() will not change this
    // afterwards.)
    m_buttonOK = m_buttonBox->addButton(QDialogButtonBox::Ok);
    m_buttonCancel = m_buttonBox->addButton(QDialogButtonBox::Cancel);
    // The Qt documentation at
    // https://doc.qt.io/qt-5/qcoreapplication.html#installTranslator
    // says that Qt::LanguageChange events are only send to top-level
    // widgets. However, our experience is that also the QDialogButtonBox
    // receives Qt::LanguageChange events and reacts on it by updating
    // the user-visible string of all standard buttons. We do not want
    // to use custom buttons because of the advantages of standard
    // buttons that are described above. Therefore, we use the standard
    // buttons, but with a custom translation to make sure the translation
    // is always synchronized with the other UI elements (see above).
    // So we do not want want Qt to change our custom translation
    // on these standard buttons, therefore we install an event filter
    // that will simply discard all language change events.
    m_buttonBox->installEventFilter(&m_languageChangeEventFilter);
    m_buttonOK->installEventFilter(&m_languageChangeEventFilter);
    m_buttonCancel->installEventFilter(&m_languageChangeEventFilter);
    connect(m_buttonBox, // sender
            &QDialogButtonBox::accepted, // signal
            q_pointer, // receiver
            &PerceptualColor::ColorDialog::accept); // slot
    connect(m_buttonBox, // sender
            &QDialogButtonBox::rejected, // signal
            q_pointer, // receiver
            &PerceptualColor::ColorDialog::reject); // slot

    // Create the main layout
    QVBoxLayout *tempMainLayout = new QVBoxLayout();
    tempMainLayout->addLayout(headerLayout);
    tempMainLayout->addLayout(m_selectorLayout);
    tempMainLayout->addLayout(m_alphaLayout);
    tempMainLayout->addWidget(m_buttonBox);
    q_pointer->setLayout(tempMainLayout);

    // initialize signal-slot-connections
    connect(m_colorPatch, // sender
            &ColorPatch::colorChanged, // signal
            this, // receiver
            &ColorDialogPrivate::readColorPatchValue // slot
    );
    connect(m_swatchBookBasicColors, // sender
            &SwatchBook::currentColorChanged, // signal
            this, // receiver
            &ColorDialogPrivate::readSwatchBookBasicColorsValue // slot
    );
    connect(m_swatchBookHistory, // sender
            &SwatchBook::currentColorChanged, // signal
            this, // receiver
            &ColorDialogPrivate::readSwatchBookHistoryValue // slot
    );
    connect(m_swatchBookCustomColors, // sender
            &SwatchBook::currentColorChanged, // signal
            this, // receiver
            &ColorDialogPrivate::readSwatchBookCustomColorsValue // slot
    );
    connect(m_rgbSpinBox, // sender
            &MultiSpinBox::valuesChanged, // signal
            this, // receiver
            &ColorDialogPrivate::readRgbNumericValues // slot
    );
    connect(m_rgbLineEdit, // sender
            &QLineEdit::textChanged, // signal
            this, // receiver
            &ColorDialogPrivate::readRgbHexValues // slot
    );
    connect(m_rgbLineEdit, // sender
            &QLineEdit::editingFinished, // signal
            this, // receiver
            [this]() {
                // After editing is finished, ensure that any three-digit value
                // entered by the user is replaced with the corresponding
                // six-digit substitute, and any ill-formed value replaced by
                // the last well-formed one.
                // However, ignore the editingFinished signal if it was
                // triggered solely by opening the context menu. In such cases,
                // editing hasn't truly concluded, so no correction should be
                // applied.
                QList<QWidget *> childWidgets = //
                    m_rgbLineEdit->findChildren<QWidget *>();
                if (!childWidgets.contains(QApplication::activePopupWidget())) {
                    updateRgbHexButBlockSignals();
                }
            } // slot
    );
    connect(m_hslSpinBox, // sender
            &MultiSpinBox::valuesChanged, // signal
            this, // receiver
            &ColorDialogPrivate::readHslNumericValues // slot
    );
    connect(m_hwbSpinBox, // sender
            &MultiSpinBox::valuesChanged, // signal
            this, // receiver
            &ColorDialogPrivate::readHwbNumericValues // slot
    );
    connect(m_hsvSpinBox, // sender
            &MultiSpinBox::valuesChanged, // signal
            this, // receiver
            &ColorDialogPrivate::readHsvNumericValues // slot
    );
    connect(m_cielchD50SpinBox, // sender
            &MultiSpinBox::valuesChanged, // signal
            this, // receiver
            &ColorDialogPrivate::readLchNumericValues // slot
    );
    connect(m_cielchD50SpinBox, // sender
            &MultiSpinBox::editingFinished, // signal
            this, // receiver
            [this]() {
                // After editing is finished, ensure that any out-of-gamut
                // value entered by the user is replaced with the corresponding
                // in-gamut substitute.
                // However, ignore the editingFinished signal if it was
                // triggered solely by opening the context menu. In such cases,
                // editing hasn't truly concluded, so no correction should be
                // applied.
                QList<QWidget *> childWidgets = //
                    m_cielchD50SpinBox->findChildren<QWidget *>();
                if (!childWidgets.contains(QApplication::activePopupWidget())) {
                    updateCielchD50ButBlockSignals();
                }
            } // slot
    );
    connect(m_oklchSpinBox, // sender
            &MultiSpinBox::valuesChanged, // signal
            this, // receiver
            &ColorDialogPrivate::readOklchNumericValues // slot
    );
    connect(m_oklchSpinBox, // sender
            &MultiSpinBox::editingFinished, // signal
            this, // receiver
            [this]() {
                // After editing is finished, ensure that any out-of-gamut
                // value entered by the user is replaced with the corresponding
                // in-gamut substitute.
                // However, ignore the editingFinished signal if it was
                // triggered solely by opening the context menu. In such cases,
                // editing hasn't truly concluded, so no correction should be
                // applied.
                QList<QWidget *> childWidgets = //
                    m_oklchSpinBox->findChildren<QWidget *>();
                if (!childWidgets.contains(QApplication::activePopupWidget())) {
                    updateOklchButBlockSignals();
                }
            } // slot
    );
    connect(m_lchLightnessSelector, // sender
            &GradientSlider::valueChanged, // signal
            this, // receiver
            &ColorDialogPrivate::readLightnessValue // slot
    );
    connect(m_wheelColorPicker, // sender
            &WheelColorPicker::currentColorLchChanged, // signal
            this, // receiver
            &ColorDialogPrivate::readWheelColorPickerValues // slot
    );
    connect(m_chromaHueDiagram, // sender
            &ChromaHueDiagram::currentColorLchChanged, // signal
            this, // receiver
            &ColorDialogPrivate::readChromaHueDiagramValue // slot
    );
    connect(m_alphaGradientSlider, // sender
            &GradientSlider::valueChanged, // signal
            this, // receiver
            &ColorDialogPrivate::updateColorPatch // slot
    );
    connect(m_alphaGradientSlider, // sender
            &GradientSlider::valueChanged, // signal
            this, // receiver
            [this](const qreal newFraction) { // lambda
                const QSignalBlocker blocker(m_alphaSpinBox);
                m_alphaSpinBox->setValue(newFraction * 100.);
            });
    connect(m_alphaSpinBox, // sender
            QOverload<double>::of(&QDoubleSpinBox::valueChanged), // signal
            this, // receiver
            [this](const double newValue) { // lambda
                // m_alphaGradientSlider has range [0, 1], while the signal
                // has range [0, 100]. This has to be adapted:
                m_alphaGradientSlider->setValue(newValue / 100.);
            });

    // Initialize the options.
    // QFlags defaults to no flags set. Passing a non-empty flag ensures
    // the value differs from the default m_options, forcing setOptions()
    // to execute the update instead of returning early due to no-op equality.
    q_pointer->setOptions(QColorDialog::ColorDialogOption::DontUseNativeDialog);

    // We are setting the translated default window title here instead
    // of setting it within retranslateUi(). This is because also QColorDialog
    // does not update the window title on LanguageChange events (probably
    // to avoid confusion, because it’s difficult to tell exactly if the
    // library user did or did not explicitly change the window title.
    /*: @title:window/plain Default window title. Same
    text as in QColorDialog */
    q_pointer->setWindowTitle(tr("Select color"));

    // Enable size grip
    // As this dialog can indeed be resized, the size grip should
    // be enabled. So, users can see the little triangle at the
    // right bottom of the dialog (or the left bottom on a
    // right-to-left layout). So, the user will be aware
    // that he can indeed resize this dialog, which is
    // important as the users are used to the default
    // platform dialog, which often do not allow resizing. Therefore,
    // by default, QDialog::isSizeGripEnabled() should be true.
    // NOTE Some widget styles like Oxygen or Breeze leave the size grip
    // widget invisible; nevertheless it reacts on mouse events. Other
    // widget styles indeed show the size grip widget, like Fusion or
    // QtCurve.
    q_pointer->setSizeGripEnabled(true);

    // The q_pointer’s object is still not fully initialized at this point,
    // but it’s base class constructor has fully run; this should be enough
    // to use functionality based on QWidget, so we can use it as parent.

    m_cielchD50SpinBoxGamutAction = new QAction(q_pointer);
    new QShortcut(QKeySequence(Qt::Key_F5), //
                  m_cielchD50SpinBox, // parent
                  m_cielchD50SpinBoxGamutAction.data(), // receiver
                  &QAction::trigger, // slot
                  &QAction::trigger, // slot
                  Qt::WidgetWithChildrenShortcut);
    new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_R), //
                  m_cielchD50SpinBox, // parent
                  m_cielchD50SpinBoxGamutAction.data(), // receiver
                  &QAction::trigger, // slot
                  &QAction::trigger, // slot
                  Qt::WidgetWithChildrenShortcut);
    new QShortcut(QKeySequence::Refresh, //
                  m_cielchD50SpinBox, // parent
                  m_cielchD50SpinBoxGamutAction.data(), // receiver
                  &QAction::trigger, // slot
                  &QAction::trigger, // slot
                  Qt::WidgetWithChildrenShortcut);
    connect(m_cielchD50SpinBoxGamutAction, // sender
            &QAction::triggered, // signal
            this, // receiver
            &ColorDialogPrivate::updateCielchD50ButBlockSignals // slot
    );
    m_cielchD50SpinBoxGamutAction->setVisible(false);
    m_cielchD50SpinBoxGamutAction->setEnabled(false);
    m_cielchD50SpinBox->addActionButton( //
        m_cielchD50SpinBoxGamutAction, //
        QLineEdit::ActionPosition::TrailingPosition);

    m_oklchSpinBoxGamutAction = new QAction(q_pointer);
    new QShortcut(QKeySequence(Qt::Key_F5), //
                  m_oklchSpinBox, // parent
                  m_oklchSpinBoxGamutAction.data(), // receiver
                  &QAction::trigger, // slot
                  &QAction::trigger, // slot
                  Qt::WidgetWithChildrenShortcut);
    new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_R), //
                  m_oklchSpinBox, // parent
                  m_oklchSpinBoxGamutAction.data(), // receiver
                  &QAction::trigger, // slot
                  &QAction::trigger, // slot
                  Qt::WidgetWithChildrenShortcut);
    new QShortcut(QKeySequence::Refresh, //
                  m_oklchSpinBox, // parent
                  m_oklchSpinBoxGamutAction.data(), // receiver
                  &QAction::trigger, // slot
                  &QAction::trigger, // slot
                  Qt::WidgetWithChildrenShortcut);
    connect(m_oklchSpinBoxGamutAction, // sender
            &QAction::triggered, // signal
            this, // receiver
            &ColorDialogPrivate::updateOklchButBlockSignals // slot
    );
    m_oklchSpinBoxGamutAction->setVisible(false);
    m_oklchSpinBoxGamutAction->setEnabled(false);
    m_oklchSpinBox->addActionButton( //
        m_oklchSpinBoxGamutAction, //
        QLineEdit::ActionPosition::TrailingPosition);

    initializeTranslation(QCoreApplication::instance(),
                          // An empty std::optional means: If an initialization
                          // had been done yet, repeat this initialization.
                          // If not, do a new initialization now with default
                          // values.
                          std::optional<QStringList>());
    retranslateUi();

    reloadIcons();
    connect(qGuiApp->styleHints(), // sender
            &QStyleHints::colorSchemeChanged, // signal
            this, // receiver
            &ColorDialogPrivate::reloadIcons);
}

/*!
 * \brief Constructor
 *
 *  \a parent pointer to the parent widget, if any
 *
 *  The \l currentColor property is set to a default value. */
ColorDialog::ColorDialog(QWidget *parent)
    : QDialog(parent)
    , d_pointer(new ColorDialogPrivate(this, ColorDialogPrivate::builtinsrgbIdentifier.toString()))
{
    d_pointer->initialize();
    setCurrentColor(d_pointer->defaultColor());
}

/*!
 * \brief Constructor
 *
 *  \a initial the initially chosen color of the dialog
 *
 *  \a parent pointer to the parent widget, if any
 *
 *  The object is constructed and \l setCurrentColor() is called
 *  with \e {initial}. See \l setCurrentColor() for the modifications
 *  that will be applied before setting the current color. Especially, as
 *  this dialog is constructed by default without alpha support, the
 *  alpha channel of \e {initial} is ignored and a fully opaque color is
 *  used.
 */
ColorDialog::ColorDialog(const QColor &initial, QWidget *parent)
    : QDialog(parent)
    , d_pointer(new ColorDialogPrivate(this, ColorDialogPrivate::builtinsrgbIdentifier.toString()))
{
    d_pointer->initialize();
    // Calling setCurrentColor() guaranties to update all widgets
    // because it always sets a valid color, even when the color
    // parameter was invalid. As m_currentOpaqueColor is invalid
    // be default, and therefor different, setCurrentColor()
    // guaranties to update all widgets.
    setCurrentColor(initial);
}

/*!
 * \brief Constructor
 *
 *  \a identifier Optional identifier used to save the settings for
 *                   this \l ColorDialog. For each identifier, the
 *                   \l ColorDialog saves its own, independent set of
 *                   settings. Must contain only the lowercase letters a-z.
 *
 *  \a parent pointer to the parent widget, if any
 *
 *  The \l currentColor property is set to a default value.
 *
 * \note This constructor es useful in unit tests to not interfer with
 * existing setting files on the system.
 */
ColorDialog::ColorDialog(const QString &identifier, QWidget *parent)
    : QDialog(parent)
    , d_pointer(new ColorDialogPrivate(this, ColorDialogPrivate::customIdentifierPrefix + ColorDialogPrivate::fixedIdentifierWithoutHyphenMinus(identifier)))
{
    d_pointer->initialize();
    setCurrentColor(d_pointer->defaultColor());
}

/*!
 * \brief Returns the default value for \l ColorDialog::currentColor.
 *
 * Comes from
 * the history (if any), or otherwise from \l m_wcsBasicDefaultColor.
 */
QColor ColorDialogPrivate::defaultColor() const
{
    const auto lastColor = m_settings->lastColor.value();
    if (lastColor.isValid()) {
        return lastColor;
    }
    return m_wcsBasicDefaultColor;
}

/*!
 * \brief Constructor
 *
 *  \a identifier Optional identifier used to save the settings for
 *                   this \l ColorDialog. For each identifier, the
 *                   \l ColorDialog saves its own, independent set of
 *                   settings. Must contain only the lowercase letters a-z.
 *
 *  \a initial the initially chosen color of the dialog
 *
 *  \a parent pointer to the parent widget, if any
 *
 *  The object is constructed and \l setCurrentColor() is called
 *  with \e {initial}. See \l setCurrentColor() for the modifications
 *  that will be applied before setting the current color. Especially, as
 *  this dialog is constructed by default without alpha support, the
 *  alpha channel of \e {initial} is ignored and a fully opaque color is
 *  used.
 *
 * \note This constructor es useful in unit tests to not interfer with
 * existing setting files on the system.
 */
ColorDialog::ColorDialog(const QString &identifier, const QColor &initial, QWidget *parent)
    : QDialog(parent)
    , d_pointer(new ColorDialogPrivate(this, ColorDialogPrivate::customIdentifierPrefix + ColorDialogPrivate::fixedIdentifierWithoutHyphenMinus(identifier)))
{
    d_pointer->initialize();
    // Calling setCurrentColor() guaranties to update all widgets
    // because it always sets a valid color, even when the color
    // parameter was invalid. As m_currentOpaqueColor is invalid
    // be default, and therefor different, setCurrentColor()
    // guaranties to update all widgets.
    setCurrentColor(initial);
}

/*!
 * \brief Destructor */
ColorDialog::~ColorDialog() noexcept
{
    // All the layouts and widgets used here are automatically child widgets
    // of this dialog widget. Therefor they are deleted automatically.
}

/*!
 * \brief Constructor
 *
 * \a backLink Pointer to the object from which \e {this} object
 * is the private implementation.
 *
 * \a identifier Identifier for \l PerceptualSettings. Must comply
 * with the conditions documented in \l PerceptualSettings.
 */
ColorDialogPrivate::ColorDialogPrivate(ColorDialog *backLink, const QString &identifier)
    : m_settings(&PerceptualSettings::getInstance(identifier))
    , q_pointer(backLink)
{
    m_lchValues = makeLchValues(m_projectionSpace);
}

/*!
 * \brief Default destructor
 */
ColorDialogPrivate::~ColorDialogPrivate() noexcept = default;

// No documentation here (documentation of properties
// and its getters are in the header)
QColor ColorDialog::currentColor() const
{
    QColor temp = d_pointer->m_currentOpaqueColorRgb.rgb_QColor;
    temp.setAlphaF( //
        static_cast<float>( //
            d_pointer->m_alphaGradientSlider->value()));
    return temp;
}

/*!
 * \brief Setter for \l currentColor property.
 *
 * \a color the new color
 *
 * The property \l currentColor is adapted as follows:
 * \list
 * \li If \e {color} is not valid, \c {Qt::black} is used instead.
 * \li If \e {color}’s \c {QColor::Spec} is \e {not}
 *   \c {QColor::Spec::Rgb} then it will be converted silently
 *   to \c {QColor::Spec::Rgb}
 * \li The RGB part of \l currentColor will be the RGB part of \c {color}.
 * \li The alpha channel of \l currentColor will be the alpha channel
 *   of \c {color} if at the moment of the function call
 *   the \c {QColorDialog::ColorDialogOption::ShowAlphaChannel} option is
 *   set. It will be fully opaque otherwise.
 * \endlist
 */
void ColorDialog::setCurrentColor(const QColor &color)
{
    QColor temp;
    if (color.isValid()) {
        // Make sure that the QColor::spec() is QColor::Spec::Rgb.
        temp = toRgbExact(color);
    } else {
        // For invalid colors same behavior as QColorDialog
        temp = QColor(Qt::black);
    }
    if (testOption(QColorDialog::ColorDialogOption::ShowAlphaChannel)) {
        d_pointer->m_alphaGradientSlider->setValue( //
            static_cast<double>(temp.alphaF()));
    } else {
        d_pointer->m_alphaGradientSlider->setValue(1);
    }
    // No need to update m_alphaSpinBox as this is done
    // automatically by signals emitted by m_alphaGradientSlider.
    const RgbColor myRgbColor = RgbColor::fromRgb_QColor(temp);
    d_pointer->setCurrentOpaqueColor(myRgbColor, nullptr);
}

/*!
 * \brief Opens the dialog and connects its colorSelected() signal to
 * the slot specified by receiver and member.
 *
 * The signal will be disconnected from the slot when the dialog is closed.
 *
 * Example:
 *
 * \snippet testcolordialog.cpp ColorDialog Open
 *
 * \a receiver the object that will receive the colorSelected() signal
 *
 * \a member the slot that will receive the colorSelected() signal
 */
void ColorDialog::open(QObject *receiver, const char *member)
{
    connect(this, // sender
            SIGNAL(colorSelected(QColor)), // signal
            receiver, // receiver
            member); // slot
    d_pointer->m_receiverToBeDisconnected = receiver;
    d_pointer->m_memberToBeDisconnected = member;
    QDialog::open();
}

/*!
 * \brief Updates the color patch widget
 *
 * The color patch widget will show the color
 * of \l m_currentOpaqueColorRgb and the alpha
 * value of \l m_alphaGradientSlider. */
void ColorDialogPrivate::updateColorPatch()
{
    CompleteColor temp;
    temp.opaqueColorAbs = m_currentOpaqueColorAbs;
    temp.opaqueColorSRgb = m_currentOpaqueColorRgb;
    temp.alpha = m_alphaGradientSlider->value();
    m_colorPatch->setColorData(temp);
}

/*!
 * \brief Overloaded function.
 *
 * \a abs The new color in absolute color models
 *
 * \a ignoreWidget A widget that should not be
 * updated. Or \c {nullptr} to update all widgets.
 */
void ColorDialogPrivate::setCurrentOpaqueColor(const QHash<PerceptualColor::ColorModel, PerceptualColor::GenericColor> &abs, const QWidget *ignoreWidget)
{
    setCurrentOpaqueColor(abs, //
                          RgbColor::fromRgb_1(abs.value(ColorModel::SRgb_1)), //
                          ignoreWidget);
}

/*!
 * \brief Overloaded function.
 *
 * \a rgb The new color in RGB and RGB-derived models (profile-dependant)
 *
 * \a ignoreWidget A widget that should not be
 * updated. Or \c {nullptr} to update all widgets.
 */
void ColorDialogPrivate::setCurrentOpaqueColor(const PerceptualColor::RgbColor &rgb, const QWidget *ignoreWidget)
{
    setCurrentOpaqueColor( //
        AbsoluteColor::allConversions(ColorModel::SRgb_1, rgb.rgb_1),
        rgb,
        ignoreWidget);
}

/*!
 * \brief Updates \l m_currentOpaqueColorAbs, \l m_currentOpaqueColorRgb
 * and affected widgets.
 *
 * \a abs The new color in absolute color models
 *
 * \a rgb The new color in RGB and RGB-derived models (profile-dependant)
 *
 * \a ignoreWidget A widget that should not be
 * updated. Or \c {nullptr} to update all widgets.
 *
 * If this function is called recursively, nothing happens. Else
 * the color is moved into the gamut, then \l m_currentOpaqueColorAbs and
 * \l m_currentOpaqueColorRgb are updated, and the corresponding widgets
 * are updated (except the widget specified to be ignored – if any).
 *
 * \note Recursive functions calls are ignored. This is useful, because you
 * can connect signals from various widgets to this slot without having to
 * worry about infinite recursions. */
void ColorDialogPrivate::setCurrentOpaqueColor(const QHash<PerceptualColor::ColorModel, PerceptualColor::GenericColor> &abs,
                                               const PerceptualColor::RgbColor &rgb,
                                               const QWidget *ignoreWidget)
{
    const bool isIdentical = //
        (abs == m_currentOpaqueColorAbs) && (rgb == m_currentOpaqueColorRgb);
    if (m_isColorChangeInProgress || isIdentical) {
        // Nothing to do!
        return;
    }

    // If we have really some work to do, block recursive calls
    // of this function
    m_isColorChangeInProgress = true;

    // Save currentColor() for later comparison
    // Using currentColor() makes sure correct alpha treatment!
    QColor oldQColor = q_pointer->currentColor();

    // Update m_currentOpaqueColor
    m_currentOpaqueColorAbs = abs;
    m_currentOpaqueColorRgb = rgb;

    // Update basic colors swatch book
    if (m_swatchBookBasicColors != ignoreWidget) {
        m_swatchBookBasicColors->setCurrentColor( //
            m_currentOpaqueColorRgb.rgb_QColor);
    }

    // Update history swatch book
    if (m_swatchBookHistory != ignoreWidget) {
        m_swatchBookHistory->setCurrentColor(m_currentOpaqueColorRgb.rgb_QColor);
    }

    // Update custom colors swatch book
    if (m_swatchBookCustomColors != ignoreWidget) {
        m_swatchBookCustomColors->setCurrentColor(m_currentOpaqueColorRgb.rgb_QColor);
    }

    // Update RGB widget
    if (m_rgbSpinBox != ignoreWidget) {
        m_rgbSpinBox->setValues( //
            m_currentOpaqueColorRgb.rgb_255.toQList3());
    }

    // Update HSL widget
    if (m_hslSpinBox != ignoreWidget) {
        m_hslSpinBox->setValues( //
            m_currentOpaqueColorRgb.hsl_360_100_100.toQList3());
    }

    // Update HWB widget
    if (m_hwbSpinBox != ignoreWidget) {
        m_hwbSpinBox->setValues( //
            m_currentOpaqueColorRgb.hwb_360_100_100.toQList3());
    }

    // Update HSV widget
    if (m_hsvSpinBox != ignoreWidget) {
        m_hsvSpinBox->setValues( //
            m_currentOpaqueColorRgb.hsv_360_100_100.toQList3());
    }

    // Update CIELCH-D50 widget
    const GenericColor cielchD50 = m_currentOpaqueColorAbs.value(ColorModel::CielchD50);
    if (m_cielchD50SpinBox != ignoreWidget) {
        m_cielchD50SpinBox->setValues(cielchD50.toQList3());
    }

    // Update Oklch widget
    const auto oklch = m_currentOpaqueColorAbs.value(ColorModel::OklchD65);
    if (m_oklchSpinBox != ignoreWidget) {
        m_oklchSpinBox->setValues(oklch.toQList3());
    }

    // Update RGB hex widget
    if (m_rgbLineEdit != ignoreWidget) {
        m_rgbLineEdit->setText(m_currentOpaqueColorRgb.rgb_hex6);
    }

    const GenericColor projectionSpaceLch = //
        (m_projectionSpace == LchSpace::CielchD50) //
        ? cielchD50 //
        : oklch;

    // Update lightness selector
    if (m_lchLightnessSelector != ignoreWidget) {
        m_lchLightnessSelector->setValue( //
            projectionSpaceLch.first / m_lchValues.maximumLightness);
    }

    // Update chroma-hue diagram
    if (m_chromaHueDiagram != ignoreWidget) {
        m_chromaHueDiagram->setCurrentColorLch(projectionSpaceLch);
    }

    // Update wheel color picker
    if (m_wheelColorPicker != ignoreWidget) {
        m_wheelColorPicker->setCurrentColorLch(projectionSpaceLch);
    }

    // Update alpha gradient slider
    if (m_alphaGradientSlider != ignoreWidget) {
        GenericColor tempColor;
        tempColor.first = projectionSpaceLch.first;
        tempColor.second = projectionSpaceLch.second;
        tempColor.third = projectionSpaceLch.third;
        m_alphaGradientSlider->setFirstColorLchA(tempColor, 0);
        m_alphaGradientSlider->setSecondColorLchA(tempColor, 1);
    }

    // Update widgets that take alpha information
    if (m_colorPatch != ignoreWidget) {
        updateColorPatch();
    }

    // Emit signal currentColorChanged() only if necessary
    if (q_pointer->currentColor() != oldQColor) {
        Q_EMIT q_pointer->currentColorChanged(q_pointer->currentColor());
    }

    // End of this function. Unblock recursive
    // function calls before returning.
    m_isColorChangeInProgress = false;
}

/*!
 * \brief Reads the value from the lightness selector in the dialog and
 * updates the dialog accordingly. */
void ColorDialogPrivate::readLightnessValue()
{
    if (m_isColorChangeInProgress) {
        // Nothing to do!
        return;
    }
    if (m_projectionSpace == LchSpace::CielchD50) {
        auto cielchD50 = m_currentOpaqueColorAbs.value(ColorModel::CielchD50);
        cielchD50.first = //
            m_lchLightnessSelector->value() * m_lchValues.maximumLightness;
        cielchD50 = GenericColor( //
            AbsoluteColor::reduceChromaToFitIntoGamut(cielchD50, //
                                                      LchSpace::CielchD50));
        setCurrentOpaqueColor( //
            AbsoluteColor::allConversions(ColorModel::CielchD50, cielchD50), //
            m_lchLightnessSelector);

    } else {
        auto oklch = m_currentOpaqueColorAbs.value(ColorModel::OklchD65);
        oklch.first = //
            m_lchLightnessSelector->value() * m_lchValues.maximumLightness;
        oklch = GenericColor( //
            AbsoluteColor::reduceChromaToFitIntoGamut(oklch, LchSpace::Oklch));
        setCurrentOpaqueColor( //
            AbsoluteColor::allConversions(ColorModel::OklchD65, oklch), //
            m_lchLightnessSelector);
    }
}

/*!
 * \brief Reads the HSL numbers in the dialog and
 * updates the dialog accordingly. */
void ColorDialogPrivate::readHslNumericValues()
{
    if (m_isColorChangeInProgress) {
        // Nothing to do!
        return;
    }
    const auto temp = RgbColor::fromHsl_360_100_100( //
        GenericColor(m_hslSpinBox->values()));
    setCurrentOpaqueColor(temp, m_hslSpinBox);
}

/*!
 * \brief Reads the HWB numbers in the dialog and
 * updates the dialog accordingly. */
void ColorDialogPrivate::readHwbNumericValues()
{
    if (m_isColorChangeInProgress) {
        // Nothing to do!
        return;
    }
    const auto temp = RgbColor::fromHwb_360_100_100( //
        GenericColor(m_hwbSpinBox->values()));
    setCurrentOpaqueColor(temp, m_hwbSpinBox);
}

/*!
 * \brief Reads the HSV numbers in the dialog and
 * updates the dialog accordingly. */
void ColorDialogPrivate::readHsvNumericValues()
{
    if (m_isColorChangeInProgress) {
        // Nothing to do!
        return;
    }
    const auto temp = RgbColor::fromHsv_360_100_100( //
        GenericColor(m_hsvSpinBox->values()));
    setCurrentOpaqueColor(temp, m_hsvSpinBox);
}

/*!
 * \brief Reads the decimal RGB numbers in the dialog and
 * updates the dialog accordingly. */
void ColorDialogPrivate::readRgbNumericValues()
{
    if (m_isColorChangeInProgress) {
        // Nothing to do!
        return;
    }
    const auto temp = RgbColor::fromRgb_255( //
        GenericColor(m_rgbSpinBox->values()));
    setCurrentOpaqueColor(temp, m_rgbSpinBox);
}

/*!
 * \brief Reads the color of the color patch, and
 * updates the dialog accordingly. */
void ColorDialogPrivate::readColorPatchValue()
{
    if (m_isColorChangeInProgress) {
        // Nothing to do!
        return;
    }
    const CompleteColor temp = m_colorPatch->colorData();
    if (!temp.isValid) {
        // No color is currently selected!
        return;
    }

    // First, make sure that the opaque color is correct.
    setCurrentOpaqueColor(temp.opaqueColorAbs, //
                          temp.opaqueColorSRgb, //
                          m_colorPatch);

    // Second, set the correct alpha value (which triggers again an
    // udate to the color patch, and updateColorPatch() uses the
    // current opaque color),
    const bool showAlphaChannel = q_pointer->testOption( //
        QColorDialog::ColorDialogOption::ShowAlphaChannel);
    if (showAlphaChannel) {
        m_alphaGradientSlider->setValue(temp.alpha);
    } else {
        m_alphaGradientSlider->setValue(1);
    }
    // No need to update m_alphaSpinBox as this is done
    // automatically by signals emitted by m_alphaGradientSlider.
}

/*!
 * \brief Reads the color of the basic colors widget, and (if any)
 * updates the dialog accordingly. */
void ColorDialogPrivate::readSwatchBookBasicColorsValue()
{
    if (m_isColorChangeInProgress) {
        // Nothing to do!
        return;
    }
    const QColor temp = m_swatchBookBasicColors->currentColor();
    if (!temp.isValid()) {
        // No color is currently selected!
        return;
    }
    const auto myRgbColor = RgbColor::fromRgb_QColor(temp);
    setCurrentOpaqueColor(myRgbColor, m_swatchBookBasicColors);
}

/*!
 * \brief Reads the color of the history widget, and (if any)
 * updates the dialog accordingly. */
void ColorDialogPrivate::readSwatchBookHistoryValue()
{
    if (m_isColorChangeInProgress) {
        // Nothing to do!
        return;
    }
    const QColor temp = m_swatchBookHistory->currentColor();
    if (!temp.isValid()) {
        // No color is currently selected!
        return;
    }
    const auto myRgbColor = RgbColor::fromRgb_QColor(temp);
    setCurrentOpaqueColor(myRgbColor, m_swatchBookHistory);
}

/*!
 * \brief Reads the color of the custom colors widget, and (if any)
 * updates the dialog accordingly.
 */
void ColorDialogPrivate::readSwatchBookCustomColorsValue()
{
    if (m_isColorChangeInProgress) {
        // Nothing to do!
        return;
    }
    const QColor temp = m_swatchBookCustomColors->currentColor();
    if (!temp.isValid()) {
        // No color is currently selected!
        return;
    }
    const auto myRgbColor = RgbColor::fromRgb_QColor(temp);
    setCurrentOpaqueColor(myRgbColor, m_swatchBookCustomColors);
}

/*!
 * \brief Reads the color of the \l WheelColorPicker in the dialog and
 * updates the dialog accordingly. */
void ColorDialogPrivate::readWheelColorPickerValues()
{
    if (m_isColorChangeInProgress) {
        // Nothing to do!
        return;
    }
    const auto lch = GenericColor(m_wheelColorPicker->currentColorLch());
    setCurrentOpaqueColor( //
        AbsoluteColor::allConversions(m_projectionSpaceModel, lch),
        m_wheelColorPicker);
}

/*!
 * \brief Reads the color of the \l ChromaHueDiagram in the dialog and
 * updates the dialog accordingly. */
void ColorDialogPrivate::readChromaHueDiagramValue()
{
    if (m_isColorChangeInProgress) {
        // Nothing to do!
        return;
    }
    const auto lch = GenericColor(m_chromaHueDiagram->currentColorLch());
    setCurrentOpaqueColor( //
        AbsoluteColor::allConversions(m_projectionSpaceModel, lch),
        m_chromaHueDiagram);
}

/*!
 * \brief Reads the hexadecimal RGB numbers in the dialog and
 * updates the dialog accordingly. */
void ColorDialogPrivate::readRgbHexValues()
{
    if (m_isColorChangeInProgress) {
        // Nothing to do!
        return;
    }
    QString temp = m_rgbLineEdit->text();
    if (!temp.startsWith(QStringLiteral(u"#"))) {
        temp = QStringLiteral(u"#") + temp;
    }
    const QColor rgb = QColor::fromString(temp);
    if (rgb.isValid()) {
        const auto myRgbColor = RgbColor::fromRgb_QColor(rgb);
        setCurrentOpaqueColor(myRgbColor, m_rgbLineEdit);
    }
}

/*!
 * \brief Updates the RGB Hex widget to \l m_currentOpaqueColorRgb.
 *
 * The \l m_rgbLineEdit gets the value of \l m_currentOpaqueColorRgb.
 * During this operation, all signals of \l m_rgbLineEdit are blocked. */
void ColorDialogPrivate::updateRgbHexButBlockSignals()
{
    QSignalBlocker mySignalBlocker(m_rgbLineEdit);

    m_rgbLineEdit->setText(m_currentOpaqueColorRgb.rgb_hex6);
}

/*!
 * \brief Updates the LCH spin box to \l m_currentOpaqueColorAbs.
 *
 * The \l m_cielchD50SpinBox gets the value of
 * \l m_currentOpaqueColorAbs. During this operation, all signals of
 * \l m_cielchD50SpinBox are blocked. */
void ColorDialogPrivate::updateCielchD50ButBlockSignals()
{
    QSignalBlocker mySignalBlocker(m_cielchD50SpinBox);
    const auto cielchD50 = m_currentOpaqueColorAbs.value(ColorModel::CielchD50);
    m_cielchD50SpinBox->setValues(cielchD50.toQList3());
    m_cielchD50SpinBoxGamutAction->setVisible(false);
    m_cielchD50SpinBoxGamutAction->setEnabled(false);
}

/*!
 * \brief Updates the Oklch spin box to \l m_currentOpaqueColorAbs.
 *
 * The \l m_oklchSpinBox gets the value
 * of \l m_currentOpaqueColorAbs. During this operation,
 * all signals of \l m_oklchSpinBox are blocked. */
void ColorDialogPrivate::updateOklchButBlockSignals()
{
    QSignalBlocker mySignalBlocker(m_oklchSpinBox);
    const auto oklch = m_currentOpaqueColorAbs.value(ColorModel::OklchD65);
    m_oklchSpinBox->setValues(oklch.toQList3());
    m_oklchSpinBoxGamutAction->setVisible(false);
    m_oklchSpinBoxGamutAction->setEnabled(false);
}

/*!
 * \brief If no \l m_isColorChangeInProgress, reads the LCH numbers
 * in the dialog and updates the dialog accordingly. */
void ColorDialogPrivate::readLchNumericValues()
{
    if (m_isColorChangeInProgress) {
        // Nothing to do!
        return;
    }
    const GenericColor lchValues = GenericColor(m_cielchD50SpinBox->values());
    if (AbsoluteColor::isLchInSRgbGamut(lchValues, LchSpace::CielchD50)) {
        m_cielchD50SpinBoxGamutAction->setVisible(false);
        m_cielchD50SpinBoxGamutAction->setEnabled(false);
    } else {
        m_cielchD50SpinBoxGamutAction->setVisible(true);
        m_cielchD50SpinBoxGamutAction->setEnabled(true);
    }
    const auto myColor = GenericColor( //
        AbsoluteColor::reduceChromaToFitIntoGamut(lchValues, LchSpace::CielchD50));
    setCurrentOpaqueColor( //
        AbsoluteColor::allConversions(ColorModel::CielchD50, myColor),
        // widget that will ignored during updating:
        m_cielchD50SpinBox);
}

/*!
 * \brief If no \l m_isColorChangeInProgress, reads the Oklch numbers
 * in the dialog and updates the dialog accordingly. */
void ColorDialogPrivate::readOklchNumericValues()
{
    if (m_isColorChangeInProgress) {
        // Nothing to do!
        return;
    }
    // Get final color (if necessary moving the original color into gamut).
    GenericColor originalOklch;
    originalOklch.first = m_oklchSpinBox->values().value(0);
    originalOklch.second = m_oklchSpinBox->values().value(1);
    originalOklch.third = m_oklchSpinBox->values().value(2);
    if (AbsoluteColor::isLchInSRgbGamut(originalOklch, LchSpace::Oklch)) {
        m_oklchSpinBoxGamutAction->setVisible(false);
        m_oklchSpinBoxGamutAction->setEnabled(false);
    } else {
        m_oklchSpinBoxGamutAction->setVisible(true);
        m_oklchSpinBoxGamutAction->setEnabled(true);
    }
    const auto inGamutOklch = GenericColor( //
        AbsoluteColor::reduceChromaToFitIntoGamut(originalOklch, //
                                                  LchSpace::Oklch));
    const auto inGamutColor = //
        AbsoluteColor::allConversions(ColorModel::OklchD65, inGamutOklch);
    setCurrentOpaqueColor(inGamutColor,
                          // widget that will ignored during updating:
                          m_oklchSpinBox);
}

/*!
 * \brief Try to initialize the screen color picker feature.
 *
 * If supported, \l m_eyedropperButton
 * is created. Otherwise, it stays \c {nullptr}.
 */
void ColorDialogPrivate::initializePortalEyedropper()
{
    auto &screenPicker = PortalEyedropper::getInstance();
    m_eyedropperButton = new QToolButton;
    connect(m_eyedropperButton, //
            &QPushButton::clicked, //
            &screenPicker, //
            [&screenPicker, this]() {
                screenPicker.startPicking(q_pointer);
            });
    connect(&screenPicker, //
            &PortalEyedropper::newColor, //
            q_pointer, //
            [this](const double red, const double green, const double blue) {
                const GenericColor rgb255 //
                    {qBound<double>(0, red * 255, 255), //
                     qBound<double>(0, green * 255, 255),
                     qBound<double>(0, blue * 255, 255)};
                setCurrentOpaqueColor(RgbColor::fromRgb_255(rgb255), nullptr);
            });
    connect(&screenPicker, //
            &PortalEyedropper::isAvailableChanged, //
            this, //
            &ColorDialogPrivate::updateEyedropperButtonVisibility);
    updateEyedropperButtonVisibility();
}

/*!
 * \brief Updates the visibility of \l m_eyedropperButton.
 *
 * Considers \l PortalEyedropper::isAvailable() and
 * the \c {NoEyeDropperButton} flag from \l m_options.
 */
void ColorDialogPrivate::updateEyedropperButtonVisibility()
{
    std::optional<bool> newVisibility = //
        PortalEyedropper::getInstance().isAvailable();
    if (m_options.testFlag(QColorDialog::NoEyeDropperButton)) {
        newVisibility = false;
    };
    m_eyedropperButton->setVisible(newVisibility.value_or(false));
}

/*!
 * \brief Initialize the numeric input widgets of this dialog.
 *
 * Returns a pointer to a new widget that has the other, numeric input
 * widgets as child widgets. */
QWidget *ColorDialogPrivate::initializeNumericPage()
{
    // Create RGB MultiSpinBox
    {
        m_rgbSpinBox = new MultiSpinBox();
        QList<MultiSpinBoxSection> rgbSections;
        MultiSpinBoxSection mySection;
        mySection.setDecimals(m_extraPrecision);
        mySection.setRange(0, 255);
        // R
        mySection.setFormatString(QStringLiteral("%1"));
        rgbSections.append(mySection);
        // G
        mySection.setFormatString( //
            m_multispinboxSectionSeparator + QStringLiteral("%1"));
        rgbSections.append(mySection);
        // B
        mySection.setFormatString( //
            m_multispinboxSectionSeparator + QStringLiteral("%1"));
        rgbSections.append(mySection);
        // Not setting prefix/suffix here. This will be done in retranslateUi()…
        m_rgbSpinBox->setFormat(rgbSections);
    }

    // Create widget for the hex style color representation
    {
        m_rgbLineEdit = new QLineEdit();
        m_rgbLineEdit->setMaxLength(7);
        QRegularExpression tempRegularExpression( //
            QStringLiteral(u"#?[0-9A-Fa-f]{0,6}"));
        QRegularExpressionValidator *validator = //
            new QRegularExpressionValidator(tempRegularExpression, q_pointer);
        m_rgbLineEdit->setValidator(validator);
    }

    // Create HSL spin box
    {
        m_hslSpinBox = new MultiSpinBox();
        QList<MultiSpinBoxSection> hslSections;
        MultiSpinBoxSection mySection;
        mySection.setDecimals(m_extraPrecision);
        // H
        mySection.setRange(0, 360);
        mySection.setWrapping(true);
        hslSections.append(mySection);
        // S
        mySection.setRange(0, 100);
        mySection.setWrapping(false);
        hslSections.append(mySection);
        // L
        mySection.setRange(0, 100);
        mySection.setWrapping(false);
        hslSections.append(mySection);
        // Not setting prefix/suffix here. This will be done in retranslateUi()…
        m_hslSpinBox->setFormat(hslSections);
    }

    // Create HWB spin box
    {
        m_hwbSpinBox = new MultiSpinBox();
        QList<MultiSpinBoxSection> hwbSections;
        MultiSpinBoxSection mySection;
        mySection.setDecimals(m_extraPrecision);
        // H
        mySection.setRange(0, 360);
        mySection.setWrapping(true);
        hwbSections.append(mySection);
        // W
        mySection.setRange(0, 100);
        mySection.setWrapping(false);
        hwbSections.append(mySection);
        // B
        mySection.setRange(0, 100);
        mySection.setWrapping(false);
        hwbSections.append(mySection);
        // Not setting prefix/suffix here. This will be done in retranslateUi()…
        m_hwbSpinBox->setFormat(hwbSections);
    }

    // Create HSV spin box
    {
        m_hsvSpinBox = new MultiSpinBox();
        QList<MultiSpinBoxSection> hsvSections;
        MultiSpinBoxSection mySection;
        mySection.setDecimals(m_extraPrecision);
        // H
        mySection.setRange(0, 360);
        mySection.setWrapping(true);
        hsvSections.append(mySection);
        // S
        mySection.setRange(0, 100);
        mySection.setWrapping(false);
        hsvSections.append(mySection);
        // V
        mySection.setRange(0, 100);
        mySection.setWrapping(false);
        hsvSections.append(mySection);
        // Not setting prefix/suffix here. This will be done in retranslateUi()…
        m_hsvSpinBox->setFormat(hsvSections);
    }

    // Create RGB layout
    {
        QFormLayout *tempRgbFormLayout = new QFormLayout();
        m_rgbSpinBoxLabel = new QLabel();
        m_rgbSpinBoxLabel->setBuddy(m_rgbSpinBox);
        tempRgbFormLayout->addRow(m_rgbSpinBoxLabel, m_rgbSpinBox);
        m_rgbLineEditLabel = new QLabel();
        m_rgbLineEditLabel->setBuddy(m_rgbLineEdit);
        tempRgbFormLayout->addRow(m_rgbLineEditLabel, m_rgbLineEdit);
        m_hslSpinBoxLabel = new QLabel();
        m_hslSpinBoxLabel->setBuddy(m_hslSpinBox);
        tempRgbFormLayout->addRow(m_hslSpinBoxLabel, m_hslSpinBox);
        m_hwbSpinBoxLabel = new QLabel();
        m_hwbSpinBoxLabel->setBuddy(m_hwbSpinBox);
        tempRgbFormLayout->addRow(m_hwbSpinBoxLabel, m_hwbSpinBox);
        m_hsvSpinBoxLabel = new QLabel();
        m_hsvSpinBoxLabel->setBuddy(m_hsvSpinBox);
        tempRgbFormLayout->addRow(m_hsvSpinBoxLabel, m_hsvSpinBox);
        m_rgbGroupBox = new QGroupBox();
        m_rgbGroupBox->setLayout(tempRgbFormLayout);
    }

    // Create widget for the CIELCH-D50 color representation
    {
        QList<MultiSpinBoxSection> cielchD50Sections;
        m_cielchD50SpinBox = new MultiSpinBox;
        MultiSpinBoxSection mySection;
        mySection.setDecimals(m_extraPrecision);
        // L
        mySection.setRange(0, 100);
        mySection.setSingleStep(cielchD50Values.singleStepLabc);
        mySection.setWrapping(false);
        cielchD50Sections.append(mySection);
        // C
        mySection.setRange(0, cielchD50Values.maximumChroma);
        mySection.setSingleStep(cielchD50Values.singleStepLabc);
        mySection.setWrapping(false);
        cielchD50Sections.append(mySection);
        // H
        mySection.setRange(0, 360);
        mySection.setSingleStep(1);
        mySection.setWrapping(true);
        cielchD50Sections.append(mySection);
        // Not setting prefix/suffix here. This will be done in retranslateUi()…
        m_cielchD50SpinBox->setFormat(cielchD50Sections);
    }

    // Create widget for the Oklch color representation
    {
        QList<MultiSpinBoxSection> oklchSections;
        MultiSpinBoxSection mySection;
        m_oklchSpinBox = new MultiSpinBox;
        // L
        mySection.setRange(0, 1);
        mySection.setSingleStep(oklchValues.singleStepLabc);
        mySection.setWrapping(false);
        mySection.setDecimals(smallRangeDecimals());
        oklchSections.append(mySection);
        // C
        mySection.setRange(0, oklchValues.maximumChroma);
        mySection.setSingleStep(oklchValues.singleStepLabc);
        mySection.setWrapping(false);
        mySection.setDecimals(smallRangeDecimals());
        oklchSections.append(mySection);
        // H
        mySection.setRange(0, 360);
        mySection.setSingleStep(1);
        mySection.setWrapping(true);
        mySection.setDecimals(m_extraPrecision);
        oklchSections.append(mySection);
        // Not setting the suffix here. This will be done in retranslateUi()…
        m_oklchSpinBox->setFormat(oklchSections);
    }

    // Create a global widget
    QWidget *tempWidget = new QWidget;
    QVBoxLayout *tempMainLayout = new QVBoxLayout;
    tempWidget->setLayout(tempMainLayout);
    tempWidget->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Maximum);
    QFormLayout *cielabFormLayout = new QFormLayout;
    m_oklchSpinBoxLabel = new QLabel();
    m_oklchSpinBoxLabel->setBuddy(m_oklchSpinBox);
    cielabFormLayout->addRow(m_oklchSpinBoxLabel, m_oklchSpinBox);
    m_cielchD50SpinBoxLabel = new QLabel();
    m_cielchD50SpinBoxLabel->setBuddy(m_cielchD50SpinBox);
    cielabFormLayout->addRow(m_cielchD50SpinBoxLabel, m_cielchD50SpinBox);
    tempMainLayout->addLayout(cielabFormLayout);
    tempMainLayout->addWidget(m_rgbGroupBox);
    tempMainLayout->addStretch();

    // Return
    return tempWidget;
}

// No documentation here (documentation of properties
// and its getters are in the header)
QColorDialog::ColorDialogOptions ColorDialog::options() const
{
    return d_pointer->m_options;
}

/*!
 * \brief Setter for \l options.
 *
 * Sets a value for just one single option within \l options.
 *
 * \a option the option to set
 *
 * \a on the new value of the option
 */
void ColorDialog::setOption(QColorDialog::ColorDialogOption option, bool on)
{
    QColorDialog::ColorDialogOptions temp = d_pointer->m_options;
    temp.setFlag(option, on);
    setOptions(temp);
}

/*!
 * \brief Setter for \l options
 *
 * \a newOptions the new \l options
 *
 * All \l options of the widget have the same state
 * (enabled/disabled) as in the given parameter. */
void ColorDialog::setOptions(QColorDialog::ColorDialogOptions newOptions)
{
    if (newOptions == d_pointer->m_options) {
        return;
    }

    // Save the new options
    d_pointer->m_options = newOptions;
    // Correct QColorDialog::ColorDialogOption::DontUseNativeDialog
    // which must be always on
    d_pointer->m_options.setFlag( //
        QColorDialog::ColorDialogOption::DontUseNativeDialog,
        true);

    // Apply the new options (alpha value)
    const bool alphaVisibility = d_pointer->m_options.testFlag( //
        QColorDialog::ColorDialogOption::ShowAlphaChannel);
    d_pointer->m_alphaLabel->setVisible(alphaVisibility);
    d_pointer->m_alphaGradientSlider->setVisible(alphaVisibility);
    d_pointer->m_alphaSpinBox->setVisible(alphaVisibility);
    d_pointer->m_colorPatch->setTransparencyAllowed(alphaVisibility);

    // Apply the new options (buttons)
    d_pointer->m_buttonBox->setVisible(!d_pointer->m_options.testFlag( //
        QColorDialog::ColorDialogOption::NoButtons));

    d_pointer->updateEyedropperButtonVisibility();

    // Notify
    Q_EMIT optionsChanged(d_pointer->m_options);
}

/*!
 * \brief Getter for \l options
 *
 * Gets the value of just one single option within \l options.
 *
 * \a option the requested option
 *
 * Returns the value of the requested option.
 */
bool ColorDialog::testOption(QColorDialog::ColorDialogOption option) const
{
    return d_pointer->m_options.testFlag(option);
}

/*!
 * \brief Pops up a modal color dialog, lets the user choose a color, and
 *  returns that color.
 *
 * \a initial        initial value for \l currentColor()
 *
 * \a parent         parent widget of the dialog (or nullptr for no parent)
 *
 * \a title          window title (or an empty string for the default window
 *                   title)
 *
 * \a options        \l ColorDialog::options() for customizing the look and
 *                   feel of the dialog
 *
 * Returns \l ColorDialog::selectedColor(): The color the user has
 *                   selected; or an invalid color if the user has canceled the
 *                   dialog.
 */
QColor ColorDialog::getColor(const QColor &initial, QWidget *parent, const QString &title, QColorDialog::ColorDialogOptions options)
{
    return ColorDialogPrivate::getColorCommon(std::nullopt, initial, parent, title, options);
}

/*!
 * \brief Internal helper function for \l ColorDialog::getColor()
 *
 * If one of the \c {std::optional} parameters does not have a value,
 * all of them are ignored and instead, the constructor is used that does
 * not specify them.
 *
 * \a gamutIdentifier Optional identifier used to save the settings for
 *                   this \l ColorDialog. For each identifier, the
 *                   \l ColorDialog saves its own, independent set of
 *                   settings. Must contain only the lowercase letters a-z.
 *
 * \a initial    initial value for \l ColorDialog::currentColor()
 *
 * \a parent     parent widget of the dialog (or nullptr for no parent)
 *
 * \a title      window title (or an empty string for the default window
 *                   title)
 *
 * \a options    \l ColorDialog::options() for customizing the look and
 *                   feel of the dialog
 *
 * Returns \l ColorDialog::selectedColor(): The color the user has
 *                   selected; or an invalid color if the user has canceled the
 *                   dialog.
 */
QColor ColorDialogPrivate::getColorCommon(std::optional<const QString> gamutIdentifier,
                                          const QColor &initial,
                                          QWidget *parent,
                                          const QString &title,
                                          QColorDialog::ColorDialogOptions options)
{
    std::unique_ptr<ColorDialog> tempDialog;
    if (gamutIdentifier.has_value()) {
        tempDialog = std::make_unique<ColorDialog>(gamutIdentifier.value(), //
                                                   parent);
    } else {
        tempDialog = std::make_unique<ColorDialog>(parent);
    }

    if (!title.isEmpty()) {
        tempDialog->setWindowTitle(title);
    }
    tempDialog->setOptions(options);
    // setCurrentColor() must be after setOptions()
    // to allow alpha channel support
    tempDialog->setCurrentColor(initial);

    tempDialog->exec();

    return tempDialog->selectedColor();
}

/*!
 * \brief The color that was actually selected by the user.
 *
 * At difference to the \l currentColor property, this function provides
 * the color that was actually selected by the user by clicking the OK button
 * or pressing the return key or another equivalent action.
 *
 * This function is most useful to get the actually selected color after
 * that the dialog has been closed.
 *
 * When a dialog that had been closed or hidden is shown again,
 * this function returns to an invalid QColor().
 *
 * Return value: Just after showing the dialog,
 * the value is an invalid QColor. If
 * the user selects a color by clicking the OK button or another equivalent
 * action, the value is the selected color. If the user cancels the dialog
 * (Cancel button, or by pressing the Escape key), the value remains an
 * invalid QColor. */
QColor ColorDialog::selectedColor() const
{
    return d_pointer->m_selectedColor;
}

/*!
 * \brief Setter for property \c QWidget::visible
 *
 * Reimplemented from base class.
 *
 * When a dialog, that wasn't formerly visible, gets visible,
 * it’s \l selectedColor value is cleared.
 *
 * \a visible holds whether or not the dialog should be visible
 */
void ColorDialog::setVisible(bool visible)
{
    if (visible && (!isVisible())) {
        // Only delete the selected color if the dialog wasn’t visible before
        // and will be made visible now.
        d_pointer->m_selectedColor = QColor();
        d_pointer->applyLayoutDimensions();
    }
    QDialog::setVisible(visible);
    // HACK If there is a QColorDialog as helper widget for the
    // screen color picker feature, QDialog::setVisible() sometimes
    // changes which is default button; however, this has only been
    // observed running the unit tests on KDE’s CI system running, but
    // not when running the unit tests locally. Force correct default button:
    d_pointer->m_buttonOK->setDefault(true);
}

/*!
 * \brief Various updates when closing the dialog.
 *
 * Reimplemented from base class.
 *
 * \a result The result with which the dialog has been closed
 */
void ColorDialog::done(int result)
{
    if (result == QDialog::DialogCode::Accepted) {
        // Update internal storage
        d_pointer->m_selectedColor = currentColor();

        // Update settings: lastColor
        d_pointer->m_settings->lastColor.setValue(d_pointer->m_selectedColor);

        // Update settings: history
        const auto newHistoryColor = toOpaque(d_pointer->m_selectedColor);
        auto history = d_pointer->m_settings->history.value();
        const qsizetype maxHistoryLenght = std::max<qsizetype>( //
            d_pointer->historySwatchCount, //
            history.size());
        // Remove duplicates of the new value that might exist yet in the list.
        history.removeAll(newHistoryColor);
        // Add the new value at the very beginning.
        history.prepend(newHistoryColor);
        // Adapt list length.
        while (history.size() > maxHistoryLenght) {
            history.removeLast();
        }
        d_pointer->m_settings->history.setValue(history);

        // Emit signal
        Q_EMIT colorSelected(d_pointer->m_selectedColor);
    } else {
        d_pointer->m_selectedColor = QColor();
    }
    QDialog::done(result);
    if (d_pointer->m_receiverToBeDisconnected) {
        // This “disconnect” uses the old-style syntax, which does not
        // detect errors on compile time. However, we do not see a
        // possibility how to substitute it with the better new-style
        // syntax, given that d_pointer->m_memberToBeDisconnected
        // can contain different classes, which would be difficult
        // it typing the class name directly in the new syntax.
        disconnect(this, // sender
                   SIGNAL(colorSelected(QColor)), // signal
                   d_pointer->m_receiverToBeDisconnected, // receiver
                   d_pointer->m_memberToBeDisconnected.constData() // slot
        );
        d_pointer->m_receiverToBeDisconnected = nullptr;
    }
}

// No documentation here (documentation of properties
// and its getters are in the header)
ColorDialog::DialogLayoutDimensions ColorDialog::layoutDimensions() const
{
    return d_pointer->m_layoutDimensions;
}

/*!
 * \brief Setter for property \l layoutDimensions
 *
 * \a newLayoutDimensions the new layout dimensions
 */
void ColorDialog::setLayoutDimensions(const ColorDialog::DialogLayoutDimensions newLayoutDimensions)
{
    if (newLayoutDimensions == d_pointer->m_layoutDimensions) {
        return;
    }
    d_pointer->m_layoutDimensions = newLayoutDimensions;
    d_pointer->applyLayoutDimensions();
    Q_EMIT layoutDimensionsChanged(d_pointer->m_layoutDimensions);
}

/*!
 * \brief Arranges the layout conforming to \l ColorDialog::layoutDimensions
 *
 * If \l ColorDialog::layoutDimensions
 * is \l ColorDialog::DialogLayoutDimensions::ScreenSizeDependent
 * than it is first evaluated again if for the current display the collapsed
 * or the expanded layout is used. */
void ColorDialogPrivate::applyLayoutDimensions()
{
    constexpr auto collapsed = ColorDialog::DialogLayoutDimensions::Collapsed;
    constexpr auto expanded = ColorDialog::DialogLayoutDimensions::Expanded;
    // cppcheck-suppress unreadVariable // false positive
    constexpr auto screenSizeDependent = //
        ColorDialog::DialogLayoutDimensions::ScreenSizeDependent;
    int effectivelyAvailableScreenWidth;
    int widthThreeshold;
    switch (m_layoutDimensions) {
    case collapsed:
        m_layoutDimensionsEffective = collapsed;
        break;
    case expanded:
        m_layoutDimensionsEffective = expanded;
        break;
    case screenSizeDependent:
        // NOTE The following code works correctly on scaled
        // devices (high-DPI…).

        // We should not use more than 70% of the screen for a dialog.
        // That’s roughly the same as the default maximum sizes for
        // a QDialog.
        effectivelyAvailableScreenWidth = qRound( //
            QGuiApplication::primaryScreen()->availableSize().width() * 0.7);

        // Now we calculate the space we need for displaying the
        // graphical selectors and the numerical selector at their
        // preferred size in an expanded layout.
        // Start with the size of the graphical selectors.
        widthThreeshold = qMax( //
            m_wheelColorPicker->sizeHint().width(), //
            m_lightnessFirstWrapperWidget->sizeHint().width());
        // Add the size of the numerical selector.
        widthThreeshold += m_numericalWidget->sizeHint().width();
        // Add some space for margins.
        widthThreeshold = qRound(widthThreeshold * 1.2);

        // Now decide between collapsed layout and expanded layout
        if (effectivelyAvailableScreenWidth < widthThreeshold) {
            m_layoutDimensionsEffective = collapsed;
        } else {
            m_layoutDimensionsEffective = expanded;
        }
        break;
    default:
        return;
    }

    if (m_layoutDimensionsEffective == collapsed) {
        if (m_selectorLayout->indexOf(m_numericalWidget) >= 0) {
            // Indeed we have expanded layout and have to switch to
            // collapsed layout…
            const bool oldUpdatesEnabled = m_tabWidget->updatesEnabled();
            m_tabWidget->setUpdatesEnabled(false);
            // According to the documentation of QTabWidget::addTab it is
            // recommended to disable visual updates during adding new
            // tabs. This should avoid flickering.
            m_tabWidget->addTab(m_numericalWidget, QString());
            m_tabWidget->setUpdatesEnabled(oldUpdatesEnabled);
            retranslateUi(); // Will put a label for the recently inserted tab.
            reloadIcons(); // Will put an icon for the recently inserted tab.
            // We don’t call m_numericalWidget->show(); because this
            // is controlled by the QTabWidget.
            // Adopt size of dialog to new layout’s size hint:
            q_pointer->adjustSize();
        }
    } else {
        if (m_selectorLayout->indexOf(m_numericalWidget) < 0) {
            // Indeed we have collapsed layout and have to switch to
            // expanded layout…
            m_selectorLayout->addWidget(m_numericalWidget);
            // We call show because the widget is hidden by removing it
            // from its old parent, and needs to be shown explicitly.
            m_numericalWidget->show();
            // Adopt size of dialog to new layout’s size hint:
            q_pointer->adjustSize();
        }
    }
}

/*!
 * \brief Handle state changes.
 *
 * Implements reaction on \c {QEvent::LanguageChange}.
 *
 * Reimplemented from base class.
 *
 * \a eventParameter The event.
 */
void ColorDialog::changeEvent(QEvent *eventParameter)
{
    const auto type = eventParameter->type();

    if (type == QEvent::LanguageChange) {
        // From QCoreApplication documentation:
        //     “Installing or removing a QTranslator, or changing an installed
        //      QTranslator generates a LanguageChange event for the
        //      QCoreApplication instance. A QApplication instance will
        //      propagate the event to all toplevel widgets […].
        // Retranslate this widget itself:
        d_pointer->retranslateUi();
        // Retranslate all child widgets that actually need to be retranslated:
        {
            QEvent eventForSwatchBookBasicColors(QEvent::LanguageChange);
            QApplication::sendEvent(d_pointer->m_swatchBookBasicColors, //
                                    &eventForSwatchBookBasicColors);
        }
        {
            QEvent eventForSwatchBookHistory(QEvent::LanguageChange);
            QApplication::sendEvent(d_pointer->m_swatchBookHistory, //
                                    &eventForSwatchBookHistory);
        }
        {
            QEvent eventForSwatchBookCustomColors(QEvent::LanguageChange);
            QApplication::sendEvent(d_pointer->m_swatchBookCustomColors, //
                                    &eventForSwatchBookCustomColors);
        }
        {
            QEvent eventForButtonOk(QEvent::LanguageChange);
            QApplication::sendEvent(d_pointer->m_buttonOK, //
                                    &eventForButtonOk);
        }
        {
            QEvent eventForButtonCancel(QEvent::LanguageChange);
            QApplication::sendEvent(d_pointer->m_buttonOK, //
                                    &eventForButtonCancel);
        }
        {
            QEvent eventForWheelColorPicker(QEvent::LanguageChange);
            QApplication::sendEvent(d_pointer->m_wheelColorPicker, //
                                    &eventForWheelColorPicker);
        }
    }

    if (isThemeChange(type)) {
        d_pointer->reloadIcons();
        update();
    }

    QDialog::changeEvent(eventParameter);
}

/*!
 * \brief Handle show events.
 *
 * Reimplemented from base class.
 *
 * \a eventParameter The event.
 *
 * On the first show event, make \l ColorDialogPrivate::m_tabWidget use
 * the current tab corresponding to \l ColorDialogPrivate::m_settings. */
void ColorDialog::showEvent(QShowEvent *eventParameter)
{
    if (!d_pointer->m_everShown) {
        constexpr auto expValue = ColorDialog::DialogLayoutDimensions::Expanded;
        const bool exp = d_pointer->m_layoutDimensionsEffective == expValue;
        const auto tabString = exp //
            ? d_pointer->m_settings->tabExpanded.value() //
            : d_pointer->m_settings->tab.value();
        const auto key = d_pointer->m_tabTable.key(tabString, nullptr);
        if (key != nullptr) {
            d_pointer->m_tabWidget->setCurrentWidget(*key);
        }
        // Save the new tab explicitly. If setCurrentWidget() is not
        // different from the default value, it does not trigger the
        // QTabWidget::currentChanged() signal, resulting in the tab
        // not being saved. However, we want to ensure that the tab
        // is saved whenever the user has first seen it.
        d_pointer->saveCurrentTab();

        switch (d_pointer->m_settings->swatchBookPage.value()) {
        case PerceptualSettings::SwatchBookPage::BasicColors:
        default:
            d_pointer->m_settings->swatchBookPage.setValue( //
                PerceptualSettings::SwatchBookPage::BasicColors);
            d_pointer->m_swatchBookSelector->setCurrentIndex(0);
            d_pointer->m_swatchBookStack->setCurrentIndex(0);
            break;
        case PerceptualSettings::SwatchBookPage::History:
            d_pointer->m_settings->swatchBookPage.setValue( //
                PerceptualSettings::SwatchBookPage::History);
            d_pointer->m_swatchBookSelector->setCurrentIndex(1);
            d_pointer->m_swatchBookStack->setCurrentIndex(1);
            break;
        case PerceptualSettings::SwatchBookPage::CustomColors:
            d_pointer->m_settings->swatchBookPage.setValue( //
                PerceptualSettings::SwatchBookPage::CustomColors);
            d_pointer->m_swatchBookSelector->setCurrentIndex(2);
            d_pointer->m_swatchBookStack->setCurrentIndex(2);
            break;
        }

        d_pointer->m_everShown = true;
    }
    QDialog::showEvent(eventParameter);
}

/*!
 * \brief Saves the current tab of \l m_tabWidget to \l m_settings. */
void ColorDialogPrivate::saveCurrentTab()
{
    const auto currentIndex = m_tabWidget->currentIndex();
    QWidget const *const widget = m_tabWidget->widget(currentIndex);
    const auto keyList = m_tabTable.keys();
    auto it = std::find_if( //
        keyList.begin(),
        keyList.end(),
        [widget](const auto &key) {
            return ((*key) == widget);
        } //
    );
    if (it != keyList.end()) {
        const auto tabString = m_tabTable.value(*it);
        constexpr auto expValue = ColorDialog::DialogLayoutDimensions::Expanded;
        if (m_layoutDimensionsEffective == expValue) {
            m_settings->tabExpanded.setValue(tabString);
        } else {
            m_settings->tab.setValue(tabString);
        }
    }
}

/*!
 * \brief Loads \l PerceptualSettings::history into
 * \l m_swatchBookHistory. */
void ColorDialogPrivate::loadHistoryFromSettingsToSwatchBook()
{
    const QColorArray2D historyArray(historyHSwatchCount, //
                                     historyVSwatchCount, //
                                     m_settings->history.value());
    m_swatchBookHistory->setSwatchGrid(historyArray);
}

/*!
 * \brief Loads \l PerceptualSettings::customColors into
 * \l m_swatchBookCustomColors. */
void ColorDialogPrivate::loadCustomColorsFromSettingsToSwatchBook()
{
    const QColorArray2D customColorsArray(customColorsHSwatchCount, //
                                          customColorsVSwatchCount, //
                                          m_settings->customColors.value());
    m_swatchBookCustomColors->setSwatchGrid(toOpaque(customColorsArray));
}

/*!
 * \brief Filters a QString to retain only lowercase letters a–z.
 *
 * This function scans the input string and constructs a new string containing
 * only characters in the range 'a' to 'z'. Uppercase letters A-Z are
 * converted to lowercase letters. Other characters are removed.
 * If any change is made, a warning is issued.
 *
 * \a input The original string to be filtered.
 *
 * Returns a QString containing only lowercase letters a–z.
 */
QString ColorDialogPrivate::fixedIdentifierWithoutHyphenMinus(const QString &input)
{
    QString result;
    const QString lowercase = input.toLower();
    for (const QChar &ch : std::as_const(lowercase)) {
        // NOTE Fast comparision with char literal works only for up to
        // codepoint 127 (because of UTF-8 encoding)!
        if ((ch.unicode() >= 'a') && (ch.unicode() <= 'z')) {
            result.append(ch);
        }
    }
    if (result != input) {
        qCWarning(logging) //
            << "Gamut identifier contains invalid characters:" //
            << input;
        qCWarning(logging) //
            << "Gamut identifier has been substituted by:" //
            << result;
    }
    return result;
}

/*!
 * \brief This function handles keyboard input.
 *
 * Reimplemented from base class.
 *
 * \a eventParameter The key press event
 */
void ColorDialog::keyPressEvent(QKeyEvent *eventParameter)
{
    // QTabWidget natively supports Ctrl+Tab and Ctrl+Shift+Tab navigation,
    // but only when the keyboard focus is on one of its child widgets.
    // In this dialog, we also intercept these events when the focus lies
    // on other controls. This ensures consistent tab switching behavior,
    // which is reasonable given that the QTabWidget occupies a central
    // position within the dialog.
    std::optional<int> shift;
    if (eventParameter->key() == Qt::Key_Tab && eventParameter->modifiers() == Qt::ControlModifier) {
        shift = 1;
    }
    if (eventParameter->key() == Qt::Key_Backtab && eventParameter->modifiers() == (Qt::ControlModifier | Qt::ShiftModifier)) {
        shift = -1;
    }
    if (shift.has_value()) {
        const auto oldIndex = d_pointer->m_tabWidget->currentIndex();
        const auto count = d_pointer->m_tabWidget->count();
        const int newIndex = (oldIndex + shift.value_or(0) + count) % count;
        d_pointer->m_tabWidget->setCurrentIndex(newIndex);
        eventParameter->accept();
        return;
    }

    QDialog::keyPressEvent(eventParameter);
}

/*!
 * \brief Main event handler.
 *
 * Reimplemented from base class.
 *
 * \a eventParameter The event to be processed.
 *
 * Returns true if the event was recognized, otherwise
 * it returns false.
 *
 * \note This is a dummy reimplementation, provided to ensure future
 * extensibility while preserving binary compatibility, as
 * \l {https://community.kde.org/Policies/Binary_Compatibility_Issues_With_C%2B%2B#You_should...}
 * {recommended by the KDE binary compatibility policy}.
 * The policy states that
 * \l {https://community.kde.org/Policies/Binary_Compatibility_Issues_With_C%2B%2B#Adding_a_reimplemented_virtual_function}
 * {“you can safely reimplement a virtual function defined in one of the base
 * classes only if it is safe that the programs linked with the prior version
 * call the implementation in the base class rather than the derived one.”}.
 * Consistent behavior across versions would be difficult to guarantee.
 * By reimplementing the main event handler now,
 * we retain the option to extend it later to process new event types
 * without introducing binary compatibility issues. Since this is the
 * central event dispatcher, it can eventually handle all event types,
 * eliminating the need for dummy overrides of each specialized handler.
 */
bool ColorDialog::event(QEvent *eventParameter)
{
    return QDialog::event(eventParameter);
}

/*!
 * \brief Returns the number of decimal places used for
 * values in the ranges \c [0..1] and \c [0..2].
 *
 * Applies for example to Oklab/Oklch
 * components \c L, \c C, \c a and \c b.
 * The hue component (\c h) is excluded because it has the range \c [0..1] and
 * uses the regular precision returned by \l m_extraPrecision.
 *
 * The returned value includes \l m_extraPrecision.
 *
 * \sa m_extraPrecision
 */
int ColorDialogPrivate::smallRangeDecimals() const
{
    return m_extraPrecision + 2;
}

} // namespace PerceptualColor
