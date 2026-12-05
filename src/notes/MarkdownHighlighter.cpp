#include "notes/MarkdownHighlighter.h"

#include <QColor>
#include <QFont>

#include <utility>

namespace {
enum BlockState { Normal = 0, InCodeFence = 1 };
}

MarkdownHighlighter::MarkdownHighlighter(QTextDocument *parent)
    : QSyntaxHighlighter(parent)
{
    QTextCharFormat heading;
    heading.setFontWeight(QFont::Bold);
    heading.setForeground(QColor(0x3b, 0x82, 0xf6));
    m_rules.append({QRegularExpression(QStringLiteral("^#{1,6}\\s.*$")), heading});

    QTextCharFormat quote;
    quote.setForeground(QColor(0x6b, 0x72, 0x80));
    quote.setFontItalic(true);
    m_rules.append({QRegularExpression(QStringLiteral("^>.*$")), quote});

    QTextCharFormat listMarker;
    listMarker.setForeground(QColor(0xf5, 0x9e, 0x0b));
    m_rules.append({QRegularExpression(QStringLiteral("^\\s*([-*+]|\\d+\\.)\\s")), listMarker});

    QTextCharFormat bold;
    bold.setFontWeight(QFont::Bold);
    m_rules.append({QRegularExpression(QStringLiteral("\\*\\*[^*]+\\*\\*")), bold});

    QTextCharFormat italic;
    italic.setFontItalic(true);
    m_rules.append({QRegularExpression(QStringLiteral("(?<!\\*)\\*[^*\\s][^*]*\\*(?!\\*)")), italic});

    QTextCharFormat inlineCode;
    inlineCode.setForeground(QColor(0xdb, 0x27, 0x77));
    m_rules.append({QRegularExpression(QStringLiteral("`[^`]+`")), inlineCode});

    QTextCharFormat link;
    link.setForeground(QColor(0x10, 0xb9, 0x81));
    link.setFontUnderline(true);
    m_rules.append({QRegularExpression(QStringLiteral("\\[[^\\]]+\\](\\([^)]*\\))?")), link});

    m_codeBlockFormat.setForeground(QColor(0xdb, 0x27, 0x77));
}

void MarkdownHighlighter::highlightBlock(const QString &text)
{
    const bool fence = text.trimmed().startsWith(QStringLiteral("```"));
    const bool wasInCode = previousBlockState() == InCodeFence;

    if (wasInCode || fence) {
        setFormat(0, int(text.length()), m_codeBlockFormat);
        // A fence line toggles the state; other lines inherit it.
        setCurrentBlockState(fence ? (wasInCode ? Normal : InCodeFence) : InCodeFence);
        return;
    }
    setCurrentBlockState(Normal);

    for (const Rule &rule : std::as_const(m_rules)) {
        auto it = rule.pattern.globalMatch(text);
        while (it.hasNext()) {
            const auto m = it.next();
            setFormat(int(m.capturedStart()), int(m.capturedLength()), rule.format);
        }
    }
}
