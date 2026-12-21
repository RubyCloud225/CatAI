#pragma once

#include "ChatBlocks.hpp"
#include "CodeHighlighter.hpp"

#include <QApplication>
#include <QClipboard>
#include <QColor>
#include <QFontDatabase>
#include <QFont>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QResizeEvent>
#include <QScrollArea>
#include <QScrollBar>
#include <QSizePolicy>
#include <QTextBrowser>
#include <QTextDocument>
#include <QTextBlock>
#include <QTextBlockFormat>
#include <QTextCursor>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>
#include <QVariant>
#include <QUrl>
#include <cmath>
#include <algorithm>

namespace catai::desktop {

namespace chat {
inline QString utf8(std::string_view s) { return QString::fromUtf8(s.data(),qsizetype(s.size())); }

// Model output is untrusted. Never resolve images, file paths, remote URLs or
// HTML from generated Markdown. Links are displayed, never opened implicitly.
class SafeDocument final : public QTextDocument {
public:
    using QTextDocument::QTextDocument;
protected:
    QVariant loadResource(int,const QUrl&) override { return {}; }
};
class ProseView final : public QTextBrowser {
    // Markdown import creates QTextBlocks, but their default paragraph
    // spacing is too tight for a long-form conversation. Change only the
    // block formatting; never transform the actual text or code.
    void spaceProse(bool markdown) {
        auto* doc=document();
        QTextCursor edit(doc);
        edit.beginEditBlock();
        for(auto block=doc->begin();block.isValid();block=block.next()) {
            QTextCursor cursor(block);
            auto format=block.blockFormat();
            format.setLineHeight(138,QTextBlockFormat::ProportionalHeight);
            if(block.text().trimmed().isEmpty()) {
                format.setTopMargin(0);
                format.setBottomMargin(0);
            } else if(markdown && cursor.currentTable()) {
                format.setTopMargin(3);
                format.setBottomMargin(3);
            } else if(markdown && format.headingLevel()>0) {
                format.setTopMargin(block==doc->begin()?0:18);
                format.setBottomMargin(8);
            } else if(markdown && block.textList()) {
                format.setTopMargin(2);
                format.setBottomMargin(5);
            } else {
                format.setTopMargin(0);
                format.setBottomMargin(block.next().isValid()?13:0);
            }
            cursor.setBlockFormat(format);
        }
        edit.endEditBlock();
    }
    void fit() {
        document()->setTextWidth(std::max(1,viewport()->width()));
        const int h=std::max(24,int(std::ceil(document()->size().height()))+4);
        if(height()!=h) setFixedHeight(h);
    }
protected:
    void resizeEvent(QResizeEvent* e) override { QTextBrowser::resizeEvent(e); fit(); }
    QVariant loadResource(int,const QUrl&) override { return {}; }
public:
    explicit ProseView(QWidget* parent=nullptr) : QTextBrowser(parent) {
        setObjectName("chatProse");
        setDocument(new SafeDocument(this));
        document()->setDocumentMargin(3);
        QFont font=QApplication::font(); font.setPointSizeF(13);
        document()->setDefaultFont(font);
        setOpenLinks(false); setOpenExternalLinks(false);
        setFrameShape(QFrame::NoFrame);
        setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Fixed);
        setTextInteractionFlags(Qt::TextSelectableByMouse|Qt::TextSelectableByKeyboard);
    }
    void updateText(const QString& text,bool markdown) {
        if(markdown) document()->setMarkdown(text,QTextDocument::MarkdownFeatures(QTextDocument::MarkdownDialectGitHub) | QTextDocument::MarkdownNoHTML);
        else setPlainText(text);
        spaceProse(markdown);
        fit();
        QTimer::singleShot(0,this,[this]{fit();});
    }
};

class CodeCard final : public QFrame {
    QPlainTextEdit* code_;
    QPushButton* copy_;
    QString raw_;
public:
    explicit CodeCard(const QString& language,QWidget* parent=nullptr) : QFrame(parent) {
        setObjectName("codeCard");
        auto* outer=new QVBoxLayout(this); outer->setContentsMargins(10,7,10,7); outer->setSpacing(4);
        auto* toolbar=new QHBoxLayout;
        auto* label=new QLabel(language.isEmpty()?QStringLiteral("code"):language.left(40));
        label->setTextFormat(Qt::PlainText); label->setObjectName("codeLanguage");
        toolbar->addWidget(label); toolbar->addStretch();
        copy_=new QPushButton("Copy"); copy_->setObjectName("copyCode"); toolbar->addWidget(copy_);
        outer->addLayout(toolbar);
        code_=new QPlainTextEdit;
        code_->setObjectName("chatCode"); code_->setReadOnly(true);
        code_->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
        code_->setLineWrapMode(QPlainTextEdit::NoWrap);
        code_->setTabStopDistance(code_->fontMetrics().horizontalAdvance(' ')*4);
        const QString lang=language.toLower();
        if(lang=="c++" || lang=="cpp" || lang=="cxx" || lang=="c" || lang=="hpp" || lang=="cc") {
            auto* highlighter=new CodeHighlighter(code_->document());
            highlighter->useFor("snippet.cpp");
        }
        outer->addWidget(code_);
        connect(copy_,&QPushButton::clicked,this,[this]{
            QApplication::clipboard()->setText(raw_);
            copy_->setText("Copied");
            QTimer::singleShot(1200,this,[this]{copy_->setText("Copy");});
        });
    }
    void updateCode(const QString& raw) {
        if(raw_==raw && !code_->document()->isEmpty()) return;
        const auto oldScroll=code_->verticalScrollBar()->value();
        raw_=raw; code_->setPlainText(raw_);
        code_->verticalScrollBar()->setValue(oldScroll);
        const int lines=std::clamp(code_->document()->blockCount(),1,16);
        code_->setFixedHeight(lines*code_->fontMetrics().lineSpacing()+28);
    }
};

// Reuse completed blocks while streaming. Only change the active text/code
// widget, and leave completed copy buttons and text selection intact.
class MarkdownPanel final : public QWidget {
    struct Item { Block block; QWidget* widget=nullptr; };
    QVBoxLayout* layout_;
    std::vector<Item> items_;
public:
    explicit MarkdownPanel(QWidget* parent=nullptr) : QWidget(parent) {
        setObjectName("markdownPanel");
        layout_=new QVBoxLayout(this); layout_->setContentsMargins(0,0,0,0); layout_->setSpacing(14);
    }
    void updateText(const QString& text) {
        const auto bytes=text.toUtf8();
        auto parsed=blocks(std::string_view(bytes.constData(),std::size_t(bytes.size())));
        std::size_t i=0;
        for(;i<items_.size() && i<parsed.size();++i) {
            auto& old=items_[i]; const auto& now=parsed[i];
            if(old.block.code!=now.code || old.block.language!=now.language) break;
            if(old.block.text!=now.text) {
                if(now.code) static_cast<CodeCard*>(old.widget)->updateCode(utf8(now.text));
                else static_cast<ProseView*>(old.widget)->updateText(utf8(now.text),true);
                old.block.text=now.text;
            }
        }
        while(items_.size()>i) {
            auto* widget=items_.back().widget; layout_->removeWidget(widget);
            delete widget; items_.pop_back();
        }
        for(;i<parsed.size();++i) {
            auto& block=parsed[i];
            QWidget* widget=nullptr;
            if(block.code) {
                auto* card=new CodeCard(utf8(block.language)); card->updateCode(utf8(block.text)); widget=card;
            } else {
                auto* prose=new ProseView; prose->updateText(utf8(block.text),true); widget=prose;
            }
            layout_->addWidget(widget);
            items_.push_back({std::move(block),widget});
        }
    }
};
} // namespace chat

class ChatTranscript final : public QScrollArea {
    QWidget* content_;
    QVBoxLayout* messages_;
    chat::MarkdownPanel *answer_=nullptr,*reasoning_=nullptr;
    QToolButton* reasoning_toggle_=nullptr;
    QLabel* status_=nullptr;
    QString answer_text_,reasoning_text_;
    QTimer repaint_timer_;
    bool waiting_=false;
    bool nearBottom() const {
        const auto* bar=verticalScrollBar();
        return bar->maximum()-bar->value()<64;
    }
    void follow(bool yes) {
        if(yes) QTimer::singleShot(0,this,[this]{verticalScrollBar()->setValue(verticalScrollBar()->maximum());});
    }
    void flush() {
        const bool bottom=nearBottom();
        if(reasoning_ && !reasoning_text_.isEmpty()) {
            reasoning_toggle_->show(); reasoning_->updateText(reasoning_text_);
        }
        if(answer_ && !answer_text_.isEmpty()) answer_->updateText(answer_text_);
        follow(bottom);
    }
    QFrame* bubble(const char* name,bool user) {
        auto* row=new QWidget; row->setObjectName("messageRow");
        auto* horizontal=new QHBoxLayout(row); horizontal->setContentsMargins(0,0,0,0);
        auto* card=new QFrame; card->setObjectName(name);
        card->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Preferred);
        if(user) horizontal->addStretch(1);
        horizontal->addWidget(card,user?4:1);
        messages_->insertWidget(messages_->count()-1,row);
        return card;
    }
    static QLabel* caption(const QString& text) {
        auto* label=new QLabel(text);
        label->setTextFormat(Qt::PlainText); label->setObjectName("messageCaption");
        label->setWordWrap(true);
        return label;
    }
public:
    explicit ChatTranscript(QWidget* parent=nullptr) : QScrollArea(parent) {
        setObjectName("conversation");
        setFrameShape(QFrame::NoFrame);
        setWidgetResizable(true);
        setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        content_=new QWidget; content_->setObjectName("messageContent");
        messages_=new QVBoxLayout(content_); messages_->setContentsMargins(6,10,6,10); messages_->setSpacing(18);
        messages_->addStretch(1);
        setWidget(content_);
        repaint_timer_.setSingleShot(true); repaint_timer_.setInterval(75);
        connect(&repaint_timer_,&QTimer::timeout,this,[this]{flush();});
    }
    void beginTurn(const QString& prompt,const QString& model,bool showReasoning) {
        finishTurn();
        auto* user=bubble("userMessage",true);
        auto* userLayout=new QVBoxLayout(user); userLayout->setContentsMargins(14,10,14,10);
        userLayout->addWidget(caption("You"));
        auto* text=new chat::ProseView; userLayout->addWidget(text); text->updateText(prompt,false);
        auto* agent=bubble("assistantMessage",false);
        auto* layout=new QVBoxLayout(agent); layout->setContentsMargins(12,8,12,10); layout->setSpacing(8);
        layout->addWidget(caption("CatAI  ·  "+model));
        reasoning_toggle_=new QToolButton;
        reasoning_toggle_->setObjectName("reasoningToggle");
        reasoning_toggle_->setText("Reasoning…");
        reasoning_toggle_->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        reasoning_toggle_->setArrowType(Qt::RightArrow); reasoning_toggle_->setCheckable(true);
        layout->addWidget(reasoning_toggle_,0,Qt::AlignLeft); reasoning_toggle_->hide();
        reasoning_=new chat::MarkdownPanel; reasoning_->hide(); layout->addWidget(reasoning_);
        connect(reasoning_toggle_,&QToolButton::toggled,reasoning_,[this,panel=reasoning_,toggle=reasoning_toggle_](bool expanded){
            const bool bottom=nearBottom();
            toggle->setArrowType(expanded?Qt::DownArrow:Qt::RightArrow);
            panel->setVisible(expanded); follow(bottom);
        });
        if(!showReasoning) reasoning_toggle_->setEnabled(false);
        answer_=new chat::MarkdownPanel; layout->addWidget(answer_);
        status_=caption("Preparing response…"); layout->addWidget(status_);
        answer_text_.clear(); reasoning_text_.clear(); waiting_=true;
        follow(true);
    }
    void appendChunk(bool thinking,const QString& text) {
        if(!waiting_ || text.isEmpty()) return;
        if(thinking) reasoning_text_+=text;
        else {
            answer_text_+=text;
            if(status_) status_->hide();
            if(reasoning_toggle_) reasoning_toggle_->setText("Model reasoning");
        }
        if(!repaint_timer_.isActive()) repaint_timer_.start();
    }
    void notice(const QString& text) {
        const bool bottom=nearBottom();
        auto* label=caption(text); label->setObjectName("chatNotice");
        label->setTextInteractionFlags(Qt::TextSelectableByMouse);
        messages_->insertWidget(messages_->count()-1,label);
        follow(bottom);
    }
    void finishTurn(int result=0) {
        if(!waiting_) return;
        repaint_timer_.stop(); flush(); waiting_=false;
        reasoning_toggle_->setText("Model reasoning");
        if(status_) {
            if(result!=0) { status_->setText("Response ended ("+QString::number(result)+")"); status_->show(); }
            else if(answer_text_.isEmpty()) {status_->setText("No answer returned."); status_->show();}
            else status_->hide();
        }
    }
    void clear() {
        repaint_timer_.stop(); waiting_=false;
        while(messages_->count()>1) {
            auto* item=messages_->takeAt(0); delete item->widget(); delete item;
        }
        answer_=reasoning_=nullptr; reasoning_toggle_=nullptr; status_=nullptr;
        answer_text_.clear(); reasoning_text_.clear();
    }
};

} // namespace catai::desktop
