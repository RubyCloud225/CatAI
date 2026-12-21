#pragma once
#include <QSyntaxHighlighter>
#include <QRegularExpression>
#include <QTextCharFormat>
#include <QFileInfo>
#include <QColor>
#include <vector>
namespace catai::desktop {
// Basic C/C++ highlighting, independent of the inference engine.
class CodeHighlighter final : public QSyntaxHighlighter {
    struct Rule { QRegularExpression expression; QTextCharFormat format; };
    std::vector<Rule> rules_;
    bool enabled_ = false;
    void add(const QString& expression, const QColor& color) {
        QTextCharFormat format; format.setForeground(color);
        rules_.push_back({QRegularExpression(expression), format});
    }
protected:
    void highlightBlock(const QString& text) override {
        if (!enabled_) return;
        for (const auto& rule : rules_) {
            auto matches = rule.expression.globalMatch(text);
            while (matches.hasNext()) {
                const auto match = matches.next();
                setFormat(match.capturedStart(), match.capturedLength(), rule.format);
            }
        }
    }
public:
    explicit CodeHighlighter(QTextDocument* document) : QSyntaxHighlighter(document) {
        add(QStringLiteral(R"(\b(alignas|auto|bool|break|case|char|class|const|constexpr|continue|double|else|enum|explicit|float|for|if|int|namespace|new|nullptr|private|protected|public|return|static|struct|template|throw|try|using|virtual|void|while)\b)"), QColor("#c4a4ee"));
        add(QStringLiteral(R"(\b[0-9]+(?:\.[0-9]+)?\b)"), QColor("#f3c9a5"));
        add(QStringLiteral(R"rx("(?:\\.|[^"\\])*")rx"), QColor("#a9d8b8"));
        add(QStringLiteral(R"(//.*$)"), QColor("#827a92"));
        add(QStringLiteral(R"(^\s*#\s*\w+.*$)"), QColor("#9ab9e5"));
    }
    void useFor(const QString& path) {
        const QString suffix = QFileInfo(path).suffix().toLower();
        enabled_ = suffix == "cpp" || suffix == "cc" || suffix == "cxx" ||
                   suffix == "h" || suffix == "hpp" || suffix == "c" || suffix == "mm";
        rehighlight();
    }
};

} // namespace catai::desktop
