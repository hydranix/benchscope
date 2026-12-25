// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#include "camera/DeviceInfo.h"

#include <QStringList>
#include <linux/videodev2.h>

namespace benchscope {

QString PixelFormat::fourccString() const
{
    QString text;
    for (int shift = 0; shift < 32; shift += 8) {
        text.append(QChar::fromLatin1(static_cast<char>((fourcc >> shift) & 0xff)));
    }
    return text;
}

bool DeviceInfo::isCaptureDevice() const
{
    constexpr quint32 memoryToMemory = V4L2_CAP_VIDEO_M2M | V4L2_CAP_VIDEO_M2M_MPLANE;
    return (capabilities & (V4L2_CAP_VIDEO_CAPTURE | V4L2_CAP_VIDEO_CAPTURE_MPLANE)) != 0
        && (capabilities & memoryToMemory) == 0 && (capabilities & V4L2_CAP_STREAMING) != 0;
}

QString DeviceInfo::displayName() const
{
    // UVC devices report "product: function", often with a meaningless product.
    const qsizetype separator = cardName.lastIndexOf(QLatin1String(": "));
    QString name = separator < 0 ? cardName : cardName.sliced(separator + 2);
    if (name.trimmed().isEmpty()) {
        return cardName;
    }
    // The kernel cuts the name after 31 bytes, in the middle of the word that matters here.
    constexpr qsizetype kernelLimit = 31;
    const QString word = QStringLiteral("Microscope");
    const qsizetype start = name.lastIndexOf(QLatin1Char(' ')) + 1;
    const QString last = name.sliced(start);
    if (cardName.toUtf8().size() == kernelLimit && last.size() >= 4
        && word.startsWith(last, Qt::CaseInsensitive)) {
        name = name.first(start) + word;
    }
    return name;
}

QString DeviceInfo::vidPid() const
{
    if (vendorId.isEmpty() || productId.isEmpty()) {
        return { };
    }
    return vendorId + QLatin1Char(':') + productId;
}

QString DeviceInfo::identity() const
{
    QString text = QStringList { vidPid(), serial, cardName }.join(QLatin1Char('|'));
    // Keeps the text usable as a settings group name.
    return text.replace(QLatin1Char('/'), QLatin1Char('_'));
}

QString DeviceInfo::formatSummary() const
{
    QStringList names;
    for (const PixelFormat &format : formats) {
        names.append(format.fourccString());
    }
    return names.join(QStringLiteral(", "));
}

bool devicePathLess(const QString &a, const QString &b)
{
    qsizetype i = 0;
    qsizetype j = 0;
    while (i < a.size() && j < b.size()) {
        if (a.at(i).isDigit() && b.at(j).isDigit()) {
            const qsizetype startA = i;
            const qsizetype startB = j;
            while (i < a.size() && a.at(i).isDigit()) {
                ++i;
            }
            while (j < b.size() && b.at(j).isDigit()) {
                ++j;
            }
            const qulonglong numberA = QStringView(a).sliced(startA, i - startA).toULongLong();
            const qulonglong numberB = QStringView(b).sliced(startB, j - startB).toULongLong();
            if (numberA != numberB) {
                return numberA < numberB;
            }
            continue;
        }
        if (a.at(i) != b.at(j)) {
            return a.at(i) < b.at(j);
        }
        ++i;
        ++j;
    }
    return a.size() - i < b.size() - j;
}

} // namespace benchscope
