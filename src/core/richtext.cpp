// SPDX-License-Identifier: GPL-3.0-or-later
#include "richtext.h"

#include <QRegularExpression>
#include <QStringList>

namespace {
QString escaped(const QString &s)
{
    QString out = s;
    out.replace(QLatin1Char('&'), QStringLiteral("&amp;"));
    out.replace(QLatin1Char('<'), QStringLiteral("&lt;"));
    out.replace(QLatin1Char('>'), QStringLiteral("&gt;"));
    out.replace(QLatin1Char('"'), QStringLiteral("&quot;"));
    return out;
}

QString inlineMarkup(QString s)
{
    static const QRegularExpression image(QStringLiteral("!\\[([^\\]]*)\\]\\((https?://[^)\\s]+)[^)]*\\)"));
    static const QRegularExpression link(QStringLiteral("\\[([^\\]]+)\\]\\((https?://[^)\\s]+)[^)]*\\)"));
    static const QRegularExpression bareUrl(QStringLiteral("(^|[\\s(])(https?://[^\\s<)]*[^\\s<).,;:!?'])"));
    static const QRegularExpression bold(QStringLiteral("(\\*\\*|__)(?=\\S)(.+?)(?<=\\S)\\1"));
    static const QRegularExpression italic(QStringLiteral("(^|[^*\\w])\\*(?=\\S)([^*]+?)(?<=\\S)\\*(?!\\*)"));
    static const QRegularExpression code(QStringLiteral("`([^`]+)`"));

    s.replace(code, QStringLiteral("\\1"));
    s.replace(image, QStringLiteral("<a href=\"\\2\">\\1</a>"));
    s.replace(link, QStringLiteral("<a href=\"\\2\">\\1</a>"));
    s.replace(bareUrl, QStringLiteral("\\1<a href=\"\\2\">\\2</a>"));
    s.replace(bold, QStringLiteral("<b>\\2</b>"));
    s.replace(italic, QStringLiteral("\\1<i>\\2</i>"));
    return s;
}
} // namespace

QString RichText::fromMarkdown(const QString &markdown)
{
    static const QRegularExpression heading(QStringLiteral("^\\s{0,3}#{1,6}\\s+(.*?)\\s*#*\\s*$"));
    static const QRegularExpression bullet(QStringLiteral("^\\s*[-*+]\\s+(.*)$"));
    static const QRegularExpression rule(QStringLiteral("^\\s*([-*_])(\\s*\\1){2,}\\s*$"));

    QString text = markdown;
    text.replace(QStringLiteral("\r\n"), QStringLiteral("\n"));
    const QStringList lines = escaped(text.trimmed()).split(QLatin1Char('\n'));

    QStringList paragraphs;
    QStringList current;
    auto flush = [&]() {
        if (!current.isEmpty())
            paragraphs << current.join(QStringLiteral("<br>"));
        current.clear();
    };
    for (const QString &raw : lines) {
        const QString line = raw.trimmed().isEmpty() ? QString() : raw;
        if (line.isEmpty() || rule.match(line).hasMatch()) {
            flush();
            continue;
        }
        QRegularExpressionMatch m = heading.match(line);
        if (m.hasMatch()) {
            flush();
            paragraphs << QStringLiteral("<b>") + inlineMarkup(m.captured(1)) + QStringLiteral("</b>");
            continue;
        }
        m = bullet.match(line);
        if (m.hasMatch()) {
            current << QStringLiteral("• ") + inlineMarkup(m.captured(1));
            continue;
        }
        current << inlineMarkup(line.trimmed());
    }
    flush();
    return paragraphs.join(QStringLiteral("<br><br>"));
}
