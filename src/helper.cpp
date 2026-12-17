// SPDX-FileCopyrightText: Lukas Sommer <sommerluk@gmail.com>
// SPDX-License-Identifier: BSD-2-Clause OR MIT

// Own header
#include "helper.h"

#include "absolutecolor.h"
#include "genericcolor.h"
#include "initializelibraryresources.h"
#include "perceptualcolornamespace.h"
#include <array>
#include <optional>
#include <qchar.h>
#include <qcolor.h>
#include <qevent.h>
#include <qfile.h>
#include <qflags.h>
#include <qkeysequence.h>
#include <qlist.h>
#include <qmargins.h>
#include <qmath.h>
#include <qpainter.h>
#include <qpalette.h>
#include <qpixmap.h>
#include <qpoint.h>
#include <qrect.h>
#include <qsize.h>
#include <qstringbuilder.h>
#include <qstringliteral.h>
#include <qstyle.h>
#include <qstyleoption.h>
#include <qtypeinfo.h>
#include <qwidget.h>
#include <utility>

namespace PerceptualColor
{
/*!
 *
 *
 * \brief Number of vertical \e {standard} wheel steps done by a
 *  wheel event
 *
 * As the QWheelEvent documentation explains, there is a common physical
 * standard wheel step size for mouse wheels: 15°. But there are some
 * mouse models which use non-standard physical wheel step sizes for
 * their mouse wheel, for example because they have a higher wheel
 * resolution.
 *
 * This function converts the values in a QMouseEvent to the
 * \e {standard} wheel step count.
 *
 * \a event the QWheelEvent
 *
 * Returns the count of vertical \e {standard} wheel steps done
 * within this mouse event. The value is positive for up-steps and
 * negative for down-steps. On a standard mouse wheel, moving the wheel
 * one physical step up will return the value 1. On a non-standard,
 * higher resolution mouse wheel, moving the wheel one physical step up
 * will return a smaller value, for example 0.7 */
qreal standardWheelStepCount(QWheelEvent *event)
{
    // QWheelEvent::angleDelta() returns 8 units for each degree.
    // The standard wheel step is 15°. So on a standard
    // mouse, one wheel step results in (8 × 15) units.
    return event->angleDelta().y() / static_cast<qreal>(8 * 15);
}

/*!
 *
 *
 * \brief Background for semi-transparent colors.
 *
 * When showing a semi-transparent color, there has to be a background
 * on which it is shown. This function provides a suitable background
 * for showcasing a color.
 *
 * \a physicalImageSize The size of the requested image, measured in
 * physical pixels.
 *
 * \a devicePixelRatioF The desired device-pixel ratio.
 *
 * Returns an image of neutral gray rectangles of different
 * lightness. You can use this as tiles to paint a background, starting from
 * the top-left corner. This image is made for LTR layouts. If you have an
 * RTL layout, you should horizontally mirror your paint buffer after painting
 * the tiles. The image has its device pixel ratio set to the value that was
 * given in the parameter.
 */
QImage transparencyBackground(QSize physicalImageSize, qreal devicePixelRatioF)
{
    // The valid lightness range is [0, 255]. The median is 127/128.
    // We use two colors with equal distance to this median to get a
    // neutral gray.
    constexpr int lightnessDistance = 15;
    constexpr int lightnessOne = 127 - lightnessDistance;
    constexpr int lightnessTwo = 128 + lightnessDistance;
    constexpr int squareSizeLogical = 8; // Must be a multiple of 8 to
    // ensure integer physical pixel values at common fractional DPI scaling
    // factors (e.g., 125% = 10px, 137.5% = 11px).
    const double squareSizePhysical = squareSizeLogical * devicePixelRatioF;

    QImage temp(physicalImageSize, QImage::Format_ARGB32_Premultiplied);
    if (physicalImageSize.isEmpty()) {
        temp.setDevicePixelRatio(devicePixelRatioF);
        return temp;
    }
    temp.fill(QColor(lightnessOne, lightnessOne, lightnessOne));

    QPainter painter(&temp);
    const QColor foregroundColor(lightnessTwo, lightnessTwo, lightnessTwo);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setPen(Qt::NoPen);
    painter.setBrush(foregroundColor);

    const qreal imgWidth = temp.width();
    const qreal imgHeight = temp.height();

    if (squareSizePhysical <= 0.0) {
        temp.setDevicePixelRatio(devicePixelRatioF);
        return temp;
    }
    const int numCols = qCeil(imgWidth / squareSizePhysical);
    const int numRows = qCeil(imgHeight / squareSizePhysical);

    for (int row = 0; row < numRows; ++row) {
        for (int col = 0; col < numCols; ++col) {
            // Chequerboard: Only paint every 2nd square.
            if ((row + col) % 2 != 0) {
                continue;
            }
            const qreal x = col * squareSizePhysical;
            const qreal y = row * squareSizePhysical;
            QRectF rect(x, y, squareSizePhysical, squareSizePhysical);
            painter.drawRect(rect);
        }
    }

    temp.setDevicePixelRatio(devicePixelRatioF);
    return temp;
}

/*!
 *
 *
 * \brief Provides prefix and suffix of a value from a given format string.
 *
 * A typical use case: You want to put a percent value into a spinbox. The
 * simple approach would be:
 *
 * \snippet testhelper.cpp percentTraditional
 *
 * It could be improved like this:
 *
 * \snippet testhelper.cpp percentImproved
 *
 * However, in some languages, the position of the prefix and suffix may be
 * reversed compared to English. Example: In English, you write 50%, but in
 * Turkish, you write %50. Qt does not offer an out-of-the-box solution for
 * this. This helper now provides complete internationalization for prefixes
 * and suffixes of spin boxes, allowing to do this easily in a fail-safe way:
 *
 * \snippet testhelper.cpp percentFullyInternationalized
 *
 * \a formatString A translated string in the format "prefix%1suffix". It
 * should contain exactly \e {one} place marker as described in
 * \c {QString::arg()} like \c {%1} or \c {%L2}. This place
 * marker represents the value. Example: “Prefix%1Suffix”. Prefix and suffix
 * may be empty.
 *
 * If the \c {formatString} parameter has the correct format,
 * the prefix will be returned at \c {QPair::first} and the suffix will
 * be returned at \c {QPair::second}. Otherwise, both return values will be an
 * empty string.
 *
 * \note The functionality implemented here served as the inspiration for
 * \l {https://api.kde.org/frameworks/ki18n/html/namespaceKLocalization.html}
 * {KLocalization::setupSpinBoxFormatString()}. However, there are key
 * differences.
 * \l {https://api.kde.org/frameworks/ki18n/html/namespaceKLocalization.html}
 * {KLocalization::setupSpinBoxFormatString()} extends this approach to
 * include support for plural handling, specifically for integers (but not
 * floating-point numbers). It uses %v as a placeholder instead of %1.
 * Because %v is not compatible with the translation system, this design allows
 * the string to be translated while enabling the selection of the appropriate
 * plural form by passing the relevant integer – without actually replacing the
 * placeholder with an actual value. Despite its broader functionality, it is
 * limited to handling QSpinBox and QDoubleSpinBox. Since this project does
 * not link to KLocalization, and our implementation already meets our specific
 * requirements, we continue to use our own approach.
 */
[[nodiscard]] QPair<QString, QString> getPrefixSuffix(const QString &formatString)
{
    // QString::arg() support for %L2, %5 etc which translators might expect:
    const auto list = formatString //
                          .arg(QStringLiteral("%1")) //
                          .split(QStringLiteral("%1"));
    if (list.size() == 2) {
        return QPair<QString, QString>(list.at(0), list.at(1));
    }
    return QPair<QString, QString>(QString(), QString());
}

/*!
 *
 *
 * \brief Icon from theme.
 *
 * \a names List of names, preferred names first. The system’s icon
 *        themes are searched for this. These themes are commonly available
 *        on Linux, but typically absent on other platforms.
 *
 * \a fallback A fallback icon from the built-in resources, used if no
 *        native or theme icon is found. Automatically selects light or dark
 *        variant according to the current color scheme.
 *
 * Returns an icon from one of the available sources, or an empty icon if none
 * are found.
 */
QIcon qIconFromTheme(const QStringList &names, const QString &fallback)
{
    if (!isQSvgIconEnginePluginAvailable()) {
        qCWarning(logging) //
            << "PerceptualColor: QSvgIconEnginePlugin is a mandatory " //
               "runtime dependency, but it is not available.";
    }

    // Try to find icon in system themes
    for (auto const &name : std::as_const(names)) {
        const QIcon myIcon = QIcon::fromTheme(name);
        if (!myIcon.isNull()) {
            return myIcon;
        }
    }

    // Return fallback icon
    initializeLibraryResources();
    const QString pattern = //
        (isDarkColorScheme()) //
        ? QStringLiteral(":/PerceptualColor/icons/darktheme/%1.svg") //
        : QStringLiteral(":/PerceptualColor/icons/lighttheme/%1.svg");
    const QString path = pattern.arg(fallback);
    if (QFile::exists(path)) {
        // Trying to construct a QIcon from a missing resource file would make
        // Qt print debug messages. Therefore we check for existance first.
        return QIcon(path);
    }

    // Even fallback icon is not available
    return QIcon();
}

/*!
 *
 *
 * \brief Icon from theme.
 *
 * \a nativeIcon An icon from the system's native icon
 *        library. Supports Windows, macOS, iOS, and Android and
 *        was \l {https://doc.qt.io/qt-6/whatsnew67.html#qt-gui-module}
 *        {introduced only in Qt 6.7} via
 *        a \l {https://doc.qt.io/qt-6/qicon.html#ThemeIcon-enum} {new
 *        enum} and by \l {https://www.qt.io/blog/qt-6.7-released}
 *        {mapping XDG icon names to platform-native symbols}.
 *
 * \a names List of names, preferred names first. The system’s icon themes
 *        are searched for this. These themes are commonly available on Linux,
 *        but typically absent on other platforms.
 *
 * \a fallback A fallback icon from the built-in resources, used if no
 *        native or theme icon is found. Automatically selects light or dark
 *        variant according to the current color scheme.
 *
 * Returns an icon from one of the available sources, or an empty icon if none
 * are found.
 */
QIcon qIconFromTheme(const QIcon::ThemeIcon nativeIcon, const QStringList &names, const QString &fallback)
{
    if (!isQSvgIconEnginePluginAvailable()) {
        qCWarning(logging) //
            << "PerceptualColor: QSvgIconEnginePlugin is a mandatory " //
               "runtime dependency, but it is not available.";
    }

    const QIcon myIcon = QIcon::fromTheme(nativeIcon);
    if (!myIcon.isNull()) {
        return myIcon;
    }
    return qIconFromTheme(names, fallback);
}

/*!
 * \brief Converts plain text containing mnemonics into rich text that
 * underlines the resolved mnemonic character.
 *
 * Some Qt APIs interpret mnemonics (for example,
 * \c {QPushButton::setText("T&est")} displays \e Test without \c {'&'} and
 * underlines \c {'e'} when the current Qt platform theme and the current
 * \c {QStyle} support it), while treating the input as plain text so any
 * rich-text tags would appear literally. Other APIs expect rich text and
 * interpret HTML tags without resolving mnemonics (for example,
 * \c {QWidget::setToolTip("T<u>e</u>st")}).
 *
 * This helper function returns an HTML-escaped rich-text string where
 * \c {"&&"} becomes \c {"&amp;"}, stray \c {'&'} characters are omitted, and
 * the character matching the shortcut key resolved by
 * \c {QKeySequence::mnemonic()} is wrapped in \c {<u>…</u>} independently of
 * \c {QStyle} support. Note that \c {QKeySequence::mnemonic()} returns an
 * empty \c {QKeySequence} on Qt platform themes that do not support
 * mnemonics (e.g. macOS), so on these themes nothing will be underlined.
 *
 * \a mnemonicText Plain text that may contain mnemonic markers
 * (\c {'&'}). Any existing markup (such as \c {'<'} or \c {'>'}) is treated
 * as plain text and HTML-escaped rather than parsed as rich text.
 *
 * \note This differs from Qt’s widget mnemonic rendering: it evaluates
 * \c {QKeySequence::mnemonic()} and only underlines the \c {'&'}-prefixed
 * character matching that key (case-insensitively), rather than every
 * \c {'&'}-prefixed character. Underlining is always emitted, independently
 * of \c {QStyle::SH_UnderlineShortcut}.
 */
QString fromPlainMnemonicToRichText(const QString &mnemonicText)
{
    const auto shortcutSequence = QKeySequence::mnemonic(mnemonicText);
    std::optional<QChar> mnemonicKey;
    if (shortcutSequence.count() == 1) {
        // Get a single key without modifier keys
        const auto temp = QKeySequence(shortcutSequence[0].key()).toString();
        if (temp.length() == 1) {
            const auto mnemonicKeyCandidate = temp[0];
            if (!mnemonicKeyCandidate.isNull()) {
                mnemonicKey = mnemonicKeyCandidate;
            }
        }
    }

    QString result;
    result.reserve(mnemonicText.size());
    for (qsizetype i = 0; i < mnemonicText.size(); ++i) {
        const QChar ch = mnemonicText.at(i);

        if (ch != QChar(u'&')) {
            result.append(QString(ch).toHtmlEscaped());
            continue;
        }

        if (i + 1 >= mnemonicText.size()) {
            break; // Trailing '&' ignorieren
        }

        const QChar next = mnemonicText.at(i + 1);
        ++i; // Consume the next character

        if (next == QChar(u'&')) {
            result.append(QStringLiteral("&amp;"));
            continue;
        }

        if (mnemonicKey.has_value()) {
            const auto mnemonicKeyValue = mnemonicKey.value_or(QChar());
            if (next.toLower() == mnemonicKeyValue.toLower()) {
                result.append(QStringLiteral("<u>") //
                              + QString(next).toHtmlEscaped() //
                              + QStringLiteral("</u>"));
                continue;
            }
        }

        // Otherwise, we have a '&' before some character that is neither
        // another '&' nor an upper case or lower case variant of the
        // mnemonic key. This '&' will simply be ignored.
        result.append(QString(next).toHtmlEscaped());
    }

    return result;
}

/*!
 *
 *
 * \brief Returns whether the current widget style uses a dark color scheme.
 *
 * This function determines the effective color scheme from the palette
 * provided by the current widget style. The returned value therefore reflects
 * the appearance actually used for rendering widgets.
 * Note that this may differ from the color scheme configured in the operating
 * system. Some styles, such as Vista, Adwaita, or Kvantum, may ignore the
 * system color scheme and provide their own palette instead.
 *
 * Returns \c {true} if the current widget style uses a dark color
 * scheme; \c {false} otherwise.
 *
 * If your code needs to react to color-scheme changes, consider
 * reimplementing \c {QWidget::changeEvent()}:
 *
 * \snippet testhelper.cpp reactChangeEvent
 */
bool isDarkColorScheme()
{
    // See also:
    // https://www.qt.io/blog/dark-mode-on-windows-11-with-qt-6.5
    // https://stackoverflow.com/questions/75457687
    //
    // Since Qt 6.5, QStyleHints::colorScheme() provides access to the
    // operating system's preferred color scheme:
    //
    //     const auto scheme = QGuiApplication::styleHints()->colorScheme();
    //     return (scheme == Qt::ColorScheme::Dark);
    //
    // This is what KDE recommends since Qt 6.10.
    //
    // However, colorScheme() reports the color scheme configured in the
    // operating system rather than the one effectively used by the current
    // widget style. Some styles, including Vista, Adwaita, and Kvantum,
    // may ignore the system color scheme and use their own palette.
    // To determine the visual appearance actually used for rendering,
    // we derive the color scheme from the style’s default palette.

    const QPalette defaultPalette;
    const auto textColor = defaultPalette.color(QPalette::WindowText);
    const auto windowColor = defaultPalette.color(QPalette::Window);
    return textColor.lightness() > windowColor.lightness();
}

/*!
 *
 *
 * \brief Swatch grid derived from the basic colors as by WCS (World color
 * survey).
 *
 * The swatch grid contains various tints and shades of the
 * basic colors. The choice of the basic colors is based on the
 * \l {https://en.wikipedia.org/wiki/Basic_Color_Terms:_Their_Universality_and_Evolution}
 * {study by Brent Berlin and Paul Kay}, who suggest that the
 * basic color terms in almost all languages on earth follow a universal
 * pattern. They propose that there are eleven basic color terms that appear
 * in this order during the evolution of a language:
 *
 * 1. black, white
 * 2. red
 * 3. green, yellow
 * 4. blue
 * 5. brown
 * 6. purple, pink, orange, gray
 *
 * Additionally, people worldwide seem to agree quite well on the typical
 * values of each of these color terms. This theory is a fascinating one
 * and forms a good basis for choosing basic colors for a swatch grid.
 *
 * This widget's colors have been arranged largely according to the color
 * wheel of the perceptually uniform color space. We start with the saturated
 * basic colors: red, orange, yellow, green, blue, and purple in order of
 * their hue angles. Next, we have pink and brown, which have roughly the
 * same hue as red or orange but are less saturated. These are simply the
 * less chromatic parts of this hue but are nevertheless perceived by humans as
 * independent colors. For each of these basic colors, there are five variants
 * in the order of \l {https://en.wikipedia.org/wiki/Tints_and_shades}
 * {tint, pure color, and shade}. Following the saturated colors and
 * eventually the less saturated ones, the gray axis comes in last place.
 *
 * What exact colors are used? What exactly is a typical “red” or a
 * “green”? Doesn’t every human have a slightly different
 * feeling what a “typical” red or a “typical” blue is? We
 * need a \e {focal color}, which is, according to
 * \l {https://www.oxfordreference.com/display/10.1093/oi/authority.20110803095825870}
 * {Oxford Reference}:
 *
 * \quotation
 *     A colour that is a prototypical instance of a particular colour name,
 *     such as a shade of red that a majority of viewers consider to be the
 *     best example of a red colour.
 * \endquotation
 *
 * The \l {https://www1.icsi.berkeley.edu/wcs/} {World Color Survey}
 * (WCS) is a significant study about focal colors of speakers of different
 * languages across the world. The data from this survey is available online,
 * and while it does not provide direct values for focal colors, various
 * studies have used this data to determine focal colors for some
 * \e {basic color terms} and a naming centroid for others.
 *
 * The table below shows the WCS grid coordinates for the basic color terms
 * along with the corresponding Cielab values for the focal color (where
 * available) or the naming centroid (where focal color data is unavailable).
 *
 * \table
 *     \header
 *         \li Basic color term
 *         \li WCS grid coordinates
 *         \li Cielab³ L
 *         \li Cielab³ a
 *         \li Cielab³ b
 *     \row \li white¹  \li            A0 \li 96.00 \li   -0.06 \li    0.06
 *     \row \li black¹  \li            J0 \li 15.60 \li   -0.02 \li    0.02
 *     \row \li red¹    \li            G1 \li 41.22 \li   61.40 \li   17.92
 *     \row \li yellow¹ \li            C9 \li 81.35 \li    7.28 \li  109.12
 *     \row \li green¹  \li           F17 \li 51.57 \li  -63.28 \li   28.95
 *     \row \li blue¹   \li           F29 \li 51.57 \li   -3.41 \li  -48.08
 *     \row \li brown³  \li            G7 \li 41.22 \li   17.04 \li   45.95
 *     \row \li purple³ \li           G34 \li 41.22 \li   33.08 \li  -30.50
 *     \row \li pink³   \li            E1 \li 61.70 \li   49.42 \li   18.23
 *     \row \li orange³ \li            E6 \li 61.70 \li   29.38 \li   64.40
 *     \row \li gray    \li           N/A \li   N/A \li     N/A \li     N/A
 * \endtable
 *
 * ¹ Focal color as proposed by
 *   \l {https://www.pnas.org/doi/10.1073/pnas.0503281102} {Focal colors
 *   are universal after all}.
 *
 * ² Raw estimation of the naming centroid based on Fig. 4 of
 *   \l {https://sites.socsci.uci.edu/~kjameson/ECST/Kay_Cook_WorldColorSurvey.pdf}
 *   {this document}. (Fig. 5 would be the better choice, as it gives the
 *   focal color instead of the naming centroid, but unfortunately contains
 *   only red, yellow, green and blue, for which we have yet direct data.)
 *
 * ³ \l {https://www1.icsi.berkeley.edu/wcs/data/cnum-maps/cnum-vhcm-lab-new.txt}
 *   {Lookup table providing Lab values for WCS grid coordinates} and the
 *   \l {https://www1.icsi.berkeley.edu/wcs/data/cnum-maps/cnum-vhcm-lab-new-README.txt}
 *   {corresponding explanation}.
 *
 * From this data, the colors in our swatch grid have been derived as follows:
 * \list
 * \li The gray axis has been defined manually, ignoring the WCS data. Chroma
 *   is 0. The lightness is 100% for white, 0% for black, and 75%, 50%,
 *   and 25% for the intermediate grays.
 * \li The other columns for chromatic colors use the WCS data for the swatch in
 *   the middle. Tints and shades are calculated by adding or reducing chroma
 *   and lightness within the Oklab color space. If the resulting color falls
 *   outside the gamut, a nearby in-gamut color is chosen instead.
 * \endlist
 *
 * Returns a swatch grid derived from the basic colors. Provides as a list of
 * basic colors (in this order: red, orange, yellow, green, blue, purple, pink,
 * brown, gray axis). Each basic color is a list of 5 swatches (starting with
 * the lightest and finishing with the darkest: 2 tints, the tone itself,
 * 2 shades). The colors are sRGB colors.
 *
 * \note RGB values are rounded to integers in the range [0, 255].
 *       When converting these rounded RGB values back to Oklch,
 *       you would naturally expect all tints and shades of the same color
 *       to retain the same hue. However, slight differences may appear
 *       due to rounding.
 */
QColorArray2D wcsBasicColors()
{
    constexpr GenericColor red{41.22, 61.40, 17.92};
    constexpr GenericColor orange{61.70, 29.38, 64.40};
    constexpr GenericColor yellow{81.35, 07.28, 109.12};
    constexpr GenericColor green{51.57, -63.28, 28.95};
    constexpr GenericColor blue{51.57, -03.41, -48.08};
    constexpr GenericColor purple{41.22, 33.08, -30.50};
    constexpr GenericColor pink{61.70, 49.42, 18.23};
    constexpr GenericColor brown{41.22, 17.04, 45.95};
    constexpr quint8 arraySize = 8;
    constexpr quint8 columnCount = arraySize + 1; // + 1 for gray axis
    constexpr std::array<GenericColor, arraySize> chromaticCielabColors //
        {{red, orange, yellow, green, blue, purple, pink, brown}};

    constexpr quint8 rowCount = 5;

    QColorArray2D wcsSwatches{columnCount, rowCount};

    // Chromatic colors
    constexpr double strongTint = 0.46;
    constexpr double weakTint = 0.23;
    constexpr double weakShade = 0.18;
    constexpr double strongShade = 0.36;
    std::array<GenericColor, rowCount> tintsAndShades;
    for (quint8 i = 0; i < chromaticCielabColors.size(); ++i) { //
        const auto oklch = AbsoluteColor::convert( //
                               ColorModel::CielabD50, //
                               chromaticCielabColors.at(i),
                               ColorModel::OklchD65 //
                               )
                               .value_or(GenericColor());
        tintsAndShades[0] = GenericColor //
            {oklch.first + (1 - oklch.first) * strongTint, //
             oklch.second * (1 - strongTint), //
             oklch.third};
        tintsAndShades[1] = GenericColor //
            {oklch.first + (1 - oklch.first) * weakTint, //
             oklch.second * (1 - weakTint), //
             oklch.third};
        tintsAndShades[2] = oklch;
        tintsAndShades[3] = GenericColor //
            {oklch.first * (1 - weakShade), //
             oklch.second * (1 - weakShade), //
             oklch.third};
        tintsAndShades[4] = GenericColor //
            {oklch.first * (1 - strongShade), //
             oklch.second * (1 - strongShade), //
             oklch.third};
        for (quint8 j = 0; j < rowCount; ++j) {
            const auto variationCielchD50 = AbsoluteColor::convert( //
                                                ColorModel::OklchD65, //
                                                tintsAndShades.at(j), //
                                                ColorModel::CielchD50 //
                                                )
                                                .value_or(GenericColor());
            const auto variationRgb = AbsoluteColor::fastFromCielchD50ToSRgbClamped( //
                variationCielchD50);
            wcsSwatches.setValue(i, //
                                 j,
                                 variationRgb);
        }
    }

    // Gray axis
    QList<double> lightnesses{1, 0.75, 0.5, 0.25, 0};
    for (int j = 0; j < lightnesses.size(); ++j) {
        const GenericColor myOklab{lightnesses.at(j), 0, 0};
        const auto rgb = AbsoluteColor::fastFromOklchToSRgbClamped(myOklab);
        wcsSwatches.setValue(columnCount - 1, j, rgb);
    }

    return wcsSwatches;
}

/*!
 *
 *
 * \brief Sets the opacity of a color to fully opaque.
 *
 * \a color The input color.
 *
 * Returns the same color with its alpha channel set to maximum opacity.
 */
QColor toOpaque(const QColor &color)
{
    auto temp = color;
    if (temp.alphaF() != 1) {
        temp.setAlphaF(1);
    }
    return temp;
}

/*!
 *
 *
 * \brief Makes all colors in the array fully opaque.
 *
 * \a array The input array of colors.
 *
 * Returns the same array with the alpha channel of each valid color set to
 * full opacity.
 */
QColorArray2D toOpaque(const QColorArray2D &array)
{
    auto result = array;
    for (qsizetype i = 0; i < result.iCount(); ++i) {
        for (qsizetype j = 0; j < result.iCount(); ++j) {
            const auto temp = result.value(i, j);
            result.setValue(i, j, toOpaque(temp));
        }
    }
    return result;
}

/*!
 *
 *
 * \brief Splits a number of elements into segments with a tapered
 * distribution.
 *
 * Divides a total of \c {elementCount} elements (indexed from 0
 * to elementCount - 1) into \c {segmentCount} contiguous segments. The
 * distribution produces larger segments near the beginning and end of the
 * range, and smaller segments near the center, based on a piecewise linear
 * weighting function.
 *
 * Segment sizes are determined proportionally to a linear slope that decreases
 * toward \c {peak} from both ends. The center point of this tapering
 * effect is defined by \c {peak}. All segment start indices are aligned to
 * multiples of \c {alignment}, and all elements are covered without gaps
 * or overlap.
 *
 * This method is fast, deterministic, and suitable for scenarios where a
 * non-uniform but predictable distribution is desired.
 *
 * \a elementCount Total number of elements to divide. Must be ≥ 0.
 *
 * \a segmentCount Number of segments to produce. Must be ≥ 1.
 *
 * \a alignment Alignment step for the start index of each segment. Each
 *        segment starts at a multiple of this value. Must be ≥ 1.
 *
 * \a peak Normalized center point of the distribution (0 < peak < 1),
 *        where segment size reaches its minimum. Use 0.5 for a symmetric
 *        tapering. Values closer to 0 or 1 shift the smallest segments
 *        accordingly.
 *
 * Returns a list of segment ranges, where each pair represents the
 *         [start, end] index (inclusive) of a segment. The ranges are
 *         disjoint, aligned, and collectively span the full element range.
 */
QList<QPair<int, int>> splitElementsTapered(int elementCount, int segmentCount, int alignment, double peak)
{
    QList<QPair<int, int>> result;

    // Enforce preconditions
    if (elementCount < 1) {
        return result;
    }
    if (segmentCount < 1) {
        segmentCount = 1;
    }
    if (alignment < 1) {
        alignment = 1;
    }
    if ((peak <= 0) || (peak >= 1)) {
        peak = 0.5;
    }

    const double firstFactor = -1 / peak;
    constexpr double firstOffset = 1;
    const double secondFactor = 1 / (1 - peak);
    const double secondOffset = secondFactor * peak * (-1);

    QList<double> relativeSegmentSize;
    relativeSegmentSize.reserve(segmentCount);
    for (int i = 0; i < segmentCount; ++i) {
        const double x = (i + 0.5) / segmentCount;
        if (x < peak) {
            relativeSegmentSize.append(x * firstFactor + firstOffset);
        } else if (x > peak) {
            relativeSegmentSize.append(x * secondFactor + secondOffset);
        } else {
            relativeSegmentSize.append(0);
        }
    }
    double total = 0;
    for (const auto value : std::as_const(relativeSegmentSize)) {
        // cppcheck-suppress useStlAlgorithm
        total += value;
    }
    // NOTE “total” might be 0 if we have only 1 element which takes ist value
    // exactly from the peak, which has value 0 (or maybe if the
    // floating point precision is not enough to distinguish the value from 0).

    const double factor = (total > 0.0000001) ? elementCount / total : 1;

    int nextFirstElement = 0;
    for (int i = 0; i < segmentCount; ++i) {
        const int firstElement = nextFirstElement;
        nextFirstElement = roundToNearestMultiple( //
            firstElement + relativeSegmentSize[i] * factor,
            alignment);
        if (nextFirstElement <= firstElement) {
            // Make sure to not have an empty segment.
            nextFirstElement = firstElement + alignment;
        }
        const int lastElement = qMin(nextFirstElement - 1, elementCount - 1);
        if (lastElement < firstElement) {
            break;
        }
        result.append(QPair<int, int>(firstElement, lastElement));
    }
    if (result.last().second < elementCount - 1) {
        // Might happen is “total” was 0.
        result.last().second = elementCount - 1;
    }

    return result;
}

/*!
 *
 *
 * \brief Returns whether a change event is theme related (color palette,
 * widget style, font policy etc).
 *
 * \a eventType The event type to check.
 */
bool isThemeChange(const QEvent::Type eventType)
{
    return (eventType == QEvent::PaletteChange) //
        || (eventType == QEvent::ApplicationPaletteChange) //
        || (eventType == QEvent::FontChange) //
        // || (eventType == QEvent::ThemeChange) // value defined but undocumented
        || (eventType == QEvent::StyleChange);
}

/*!
 * \brief Returns whether the QSvgIconEnginePlugin is currently available.
 */
bool isQSvgIconEnginePluginAvailable()
{
    initializeLibraryResources();
    static const QString svgFile = //
        QStringLiteral(":/PerceptualColor/icons/lighttheme/color-swatch.svg");
    // Assert that the test file is actually available.
    if (!QFile::exists(svgFile)) {
        qCFatal(logging) //
            << "isQSvgIconEnginePluginAvailable(): test resource is missing.";
    }

    // Using QPixmap requires a QGuiApplication.
    const auto guiApplication = //
        qobject_cast<QGuiApplication *>(QCoreApplication::instance());
    if (guiApplication == nullptr) {
        return false;
    }

    const QIcon icon(svgFile);
    return !icon.pixmap(16, 16).isNull();
}

/*!
 * \brief Initializes style options in a QLineEdit-like fashion.
 *
 * \a option The option to initialize.
 *
 * \a widget The widget for which the options should be initialized.
 *
 * \sa drawQLineEditPanel
 */
void initQLineEditStyleOption(QStyleOptionFrame *option, const QWidget *widget)
{
    if (option == nullptr) {
        return;
    }
    if (widget == nullptr) {
        return;
    }
    option->initFrom(widget);

    option->rect = widget->contentsRect();
    option->lineWidth = widget->style()->pixelMetric( //
        QStyle::PM_DefaultFrameWidth,
        option,
        widget);
    option->midLineWidth = 0;
    option->state |= QStyle::State_Sunken;
    // The following option is not set because current read-only mode is
    // currently not supported:
    // option->state |= QStyle::State_ReadOnly;
    option->features = QStyleOptionFrame::None;
}

/*!
 * \brief Draws a panel in a QLineEdit-like fashion.
 *
 * \a widget The widget to draw the panel on.
 *
 * \a widgetPainter A widget painter for this widget.
 *
 * \a option The style option used for painting.
 *
 * \sa initQLineEditStyleOption
 */
void drawQLineEditPanel(QWidget *widget, QPainter *widgetPainter, const QStyleOptionFrame &option)
{
    if (widgetPainter == nullptr) {
        return;
    }
    if (widget == nullptr) {
        return;
    }
    // We draw the frame slightly shrunk on windowsvista style. Otherwise,
    // when the windowsvista style is used on 125% scale factor and with
    // a multi-monitor setup, the frame would sometimes not render on some
    // of the borders on some of the screens.
    const bool vistaStyle = QString::compare( //
                                widget->style()->objectName(),
                                QStringLiteral("windowsvista"),
                                Qt::CaseInsensitive)
        == 0;
    const int shrink = vistaStyle ? 1 : 0;
    const QMargins margins(shrink, shrink, shrink, shrink);
    auto shrunkFrameStyleOption = option;
    shrunkFrameStyleOption.rect = option.rect - margins;
    // The Kvantum QStyle requires PE_PanelLineEdit to draw the correctly
    // the focus indicator, while Breeze QStyle requires PE_FrameLineEdit
    // to do so. Oxygen, Fusion, Windows and Adwaita work with both.
    // QStyle::PE_PanelLineEdit seems semantically correct, so defaulting
    // to this value, while retaining an exception for Breeze style.
    const bool breezeStyle = QString::compare( //
                                 widget->style()->objectName(),
                                 QStringLiteral("breeze"),
                                 Qt::CaseInsensitive)
        == 0;
    const QStyle::PrimitiveElement element = //
        (breezeStyle) //
        ? QStyle::PE_FrameLineEdit //
        : QStyle::PE_PanelLineEdit;
    widgetPainter->save();
    widget->style()->drawPrimitive(element, //
                                   &shrunkFrameStyleOption,
                                   widgetPainter,
                                   widget);
    widgetPainter->restore();
}

} // namespace PerceptualColor
