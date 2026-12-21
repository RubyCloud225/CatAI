#include "MidnightWindow.hpp"
#include "Mascot.hpp"
#include "CodeHighlighter.hpp"
#include "catai/Comfort.hpp"
#include "catai/InferenceSession.hpp"
#include "catai/LlamaBackend.hpp"
#include "catai/OllamaClient.hpp"
#include "catai/ReasoningBudget.hpp"

#include <QApplication>
#include <QPalette>
#include <QStyleHints>
#include <QByteArray>
#include <QKeySequence>
#include <QWidget>
#include <QColor>
#include <QPen>
#include <QModelIndex>
#include <QIODevice>
#include <QCheckBox>
#include <QCloseEvent>
#include <QComboBox>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFileSystemModel>
#include <QFontDatabase>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QMainWindow>
#include <QMessageBox>
#include <QMetaObject>
#include <QPainter>
#include <QPainterPath>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QProcess>
#include <QStandardPaths>
#include <QRadialGradient>
#include <QSaveFile>
#include <QShortcut>
#include <QSplitter>
#include <QStatusBar>
#include <QSyntaxHighlighter>
#include <QRegularExpression>
#include <QTextCharFormat>
#include <QLayout>
#include <QString>
#include <QStringList>
#include <QStringDecoder>
#include <QTextCursor>
#include <QTextDocument>
#include <QTimer>
#include <QTreeView>
#include <QVBoxLayout>

#include <atomic>
#include <iostream>
#include <memory>
#include <string>
#include <string_view>
#include <stdexcept>
#include <thread>
#include <utility>
#include <vector>

namespace {
using namespace catai;
using catai::desktop::CatBadge;
using catai::desktop::CodeHighlighter;
constexpr qsizetype max_file_bytes = 1024 * 1024;
constexpr qsizetype max_prompt_bytes = 32768;

QString qtext(std::string_view s) {
    return QString::fromUtf8(s.data(), static_cast<qsizetype>(s.size()));
}

QString theme() {
    return QStringLiteral(R"QSS(
QWidget { background: #181620; color: #e8e2ef; font-size: 13px; }
QMainWindow, QSplitter { background: #181620; }
QFrame#panel { background: #24212e; border: 1px solid #353043; border-radius: 10px; }
QLabel#brand { color: #e9dbff; font-size: 23px; font-weight: 700; }
QLabel#section { color: #a79bb9; font-size: 11px; font-weight: 600; }
QLabel#muted { color: #ada2bb; }
QLabel#state { color: #c9a7f0; font-size: 13px; font-weight: 600; }
QPushButton { background: #302b40; color: #eee6fd; border: 1px solid #443b58;
              border-radius: 6px; padding: 7px 11px; }
QPushButton:hover { background: #413754; }
QPushButton:pressed { background: #504064; }
QPushButton:disabled { color: #736b81; background: #262330; border-color: #34303e; }
QPushButton#primary { background: #a78ad0; border-color: #a78ad0; color: #181620; font-weight: 700; }
QPushButton#primary:hover { background: #c0a4e5; }
QPushButton#primary:disabled { background: #494257; color: #8a8099; border-color: #494257; }
QPlainTextEdit, QTreeView { background: #1d1a27; border: 1px solid #393345;
             border-radius: 6px; selection-background-color: #514064; }
QPlainTextEdit { padding: 8px; }
QTreeView::item { padding: 5px 2px; }
QTreeView::item:selected { background: #514064; }
QComboBox { background: #302b40; border: 1px solid #443b58; padding: 5px; border-radius: 5px; }
QComboBox QAbstractItemView { background: #302b40; selection-background-color: #514064; }
QSplitter::handle { background: #181620; width: 8px; height: 8px; }
QStatusBar { background: #211e2b; color: #aaa0b9; }
QCheckBox { color: #ada2bb; }
)QSS");
}

class MidnightWindow final : public QMainWindow {
    SessionState session_;
    std::unique_ptr<InferenceBackend> backend_;
    ThermalMonitor monitor_{native_thermal_state};
    std::thread worker_;
    std::atomic<bool> cancel_{false};
    bool busy_ = false, close_pending_ = false, building_ = false;
    QProcess* build_process_ = nullptr;
    QPushButton* build_button_ = nullptr;
    QString root_, current_file_;
    QPlainTextEdit *editor_ = nullptr, *chat_ = nullptr, *composer_ = nullptr, *activity_ = nullptr;
    QLabel *file_label_ = nullptr, *project_label_ = nullptr, *state_ = nullptr, *model_label_ = nullptr;
    QPushButton *send_ = nullptr, *stop_ = nullptr, *new_chat_ = nullptr, *save_ = nullptr;
    QCheckBox* show_thinking_ = nullptr;
    QComboBox *comfort_ = nullptr, *reasoning_ = nullptr;
    QFileSystemModel* files_ = nullptr;
    QTreeView* tree_ = nullptr;
    CatBadge* cat_ = nullptr;
    CodeHighlighter* highlighter_ = nullptr;
    std::unique_ptr<QStringDecoder> thinking_decoder_, answer_decoder_;
    bool last_thinking_ = false, received_chunk_ = false, display_thinking_ = false;

    QLabel* section(const QString& label) {
        auto* l = new QLabel(label); l->setObjectName("section"); return l;
    }
    QPushButton* button(const QString& text, QLayout* layout) {
        auto* b = new QPushButton(text); layout->addWidget(b); return b;
    }
    QFrame* panel(QVBoxLayout*& layout) {
        auto* frame = new QFrame; frame->setObjectName("panel");
        layout = new QVBoxLayout(frame); layout->setContentsMargins(12, 12, 12, 12); layout->setSpacing(9);
        return frame;
    }
    void append(QPlainTextEdit* target, const QString& text) {
        auto cursor = target->textCursor();
        cursor.movePosition(QTextCursor::End);
        cursor.insertText(text);
        target->setTextCursor(cursor);
        target->ensureCursorVisible();
    }
    void log(const QString& text) { activity_->appendPlainText(text); }
    void controls() {
        send_->setEnabled(backend_ && !busy_ && !building_);
        build_button_->setEnabled(!root_.isEmpty() && !busy_ && !building_);
        stop_->setEnabled(busy_);
        new_chat_->setEnabled(!busy_);
        comfort_->setEnabled(session_.direct && backend_ && !busy_);
        reasoning_->setEnabled(session_.direct && backend_ && !busy_);
        show_thinking_->setEnabled(!busy_);
        save_->setEnabled(!current_file_.isEmpty() && editor_->document()->isModified());
    }
    void setPhase(SessionPhase phase, int status = 0) {
        cat_->setPhase(phase);
        switch (phase) {
            case SessionPhase::Admitting: state_->setText("Preparing request…"); break;
            case SessionPhase::Generating: state_->setText("Generating…"); break;
            case SessionPhase::Cooling: state_->setText("Cat nap · cooling"); break;
            case SessionPhase::Idle:
                state_->setText(status ? QStringLiteral("Request ended (%1)").arg(status) : QStringLiteral("Ready"));
                break;
        }
    }
    void event(SessionEventKind kind, bool thinking, SessionPhase phase, int status, const std::string& data) {
        if (kind == SessionEventKind::Phase) { setPhase(phase, status); return; }
        if (kind == SessionEventKind::Diagnostic) { log(qtext(data)); return; }
        if (kind == SessionEventKind::ModelFinished) { append(chat_, "\n"); return; }
        if (thinking && !display_thinking_) return;
        if (!received_chunk_ || last_thinking_ != thinking) {
            append(chat_, thinking ? "\nReasoning (model-generated)\n" : "\nCatAI · unverified answer\n");
            received_chunk_ = true;
            last_thinking_ = thinking;
        }
        auto& decoder = thinking ? thinking_decoder_ : answer_decoder_;
        if (decoder) {
            const QByteArray bytes(data.data(), static_cast<qsizetype>(data.size()));
            const QString decoded = (*decoder)(bytes);
            append(chat_, decoded);
        }
    }
    void send() {
        if (!backend_ || busy_ || building_) return;
        const QString text = composer_->toPlainText();
        const QByteArray bytes = text.toUtf8();
        if (text.trimmed().isEmpty()) return;
        if (bytes.size() > max_prompt_bytes || bytes.contains('\0')) {
            QMessageBox::warning(this, "CatAI", "Prompt exceeds the 32 KiB limit or contains NUL.");
            return;
        }
        if (worker_.joinable()) worker_.join();
        composer_->clear();
        append(chat_, "\nYou\n" + text + "\n");
        received_chunk_ = false;
        last_thinking_ = false;
        thinking_decoder_ = std::make_unique<QStringDecoder>(QStringDecoder::Utf8);
        answer_decoder_ = std::make_unique<QStringDecoder>(QStringDecoder::Utf8);
        display_thinking_ = show_thinking_->isChecked();
        busy_ = true; cancel_.store(false);
        setPhase(SessionPhase::Admitting);
        controls();
        const std::string prompt(bytes.constData(), static_cast<size_t>(bytes.size()));
        // SessionState, model weights and thermal monitor are accessed by
        // exactly one inference owner. UI only receives copied queued events.
        try {
            worker_ = std::thread([this, prompt] {
                RequestHooks hooks;
                hooks.cancelled = [this] { return cancel_.load(); };
                hooks.on_event = [this](const SessionEvent& e) {
                    const auto kind = e.kind;
                    const auto phase = e.phase;
                    const int status = e.status;
                    const bool thinking = e.thinking;
                    const std::string data(e.text);
                    QMetaObject::invokeMethod(this, [this, kind, phase, status, thinking, data] {
                        event(kind, thinking, phase, status, data);
                    }, Qt::QueuedConnection);
                };
                int rc = 1;
                try { rc = run_inference(session_, *backend_, monitor_, prompt, hooks); }
                catch (const std::exception& e) {
                    const std::string message(e.what());
                    QMetaObject::invokeMethod(this, [this, message] { log(qtext(message)); }, Qt::QueuedConnection);
                }
                QMetaObject::invokeMethod(this, [this, rc] {
                    if (worker_.joinable()) worker_.join();
                    busy_ = false;
                    setPhase(SessionPhase::Idle, rc);
                    controls();
                    if (close_pending_) { close_pending_ = false; QTimer::singleShot(0, this, [this] { close(); }); }
                }, Qt::QueuedConnection);
            });
        } catch (const std::exception& e) {
            busy_ = false;
            setPhase(SessionPhase::Idle, 1);
            log(qtext(e.what()));
            controls();
        }
    }
    bool withinRoot(const QString& path) const {
        if (root_.isEmpty() || path.isEmpty()) return false;
        const QString rel = QDir(root_).relativeFilePath(path);
        return rel != ".." && !rel.startsWith("../") && !QDir::isAbsolutePath(rel);
    }
    bool saveFile() {
        if (current_file_.isEmpty()) return false;
        const QFileInfo info(current_file_);
        if (info.isSymLink() || info.canonicalFilePath() != current_file_ || !withinRoot(current_file_)) {
            QMessageBox::warning(this, "CatAI", "The file path has changed or is outside the selected project.");
            return false;
        }
        const QByteArray bytes = editor_->toPlainText().toUtf8();
        if (bytes.size() > max_file_bytes) {
            QMessageBox::warning(this, "CatAI", "Editor file limit is 1 MiB.");
            return false;
        }
        QSaveFile file(current_file_);
        file.setDirectWriteFallback(false);
        if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size() || !file.commit()) {
            QMessageBox::warning(this, "CatAI", "Could not save file: " + file.errorString());
            return false;
        }
        editor_->document()->setModified(false);
        log("Operator saved: " + current_file_);
        controls();
        return true;
    }
    bool canLeave() {
        if (!editor_->document()->isModified()) return true;
        const auto choice = QMessageBox::question(this, "Unsaved changes", "Save changes before leaving this file?",
            QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel, QMessageBox::Save);
        return choice == QMessageBox::Discard || (choice == QMessageBox::Save && saveFile());
    }
    void openProject() {
        if (building_) return;
        const QString selected = QFileDialog::getExistingDirectory(this, "Choose project", root_.isEmpty() ? QDir::homePath() : root_);
        if (selected.isEmpty() || !canLeave()) return;
        root_ = QFileInfo(selected).canonicalFilePath();
        if (root_.isEmpty()) return;
        current_file_.clear();
        editor_->clear(); editor_->document()->setModified(false); editor_->setReadOnly(true);
        highlighter_->useFor(QString{});
        file_label_->setText("No file open");
        project_label_->setText(QFileInfo(root_).fileName().isEmpty() ? root_ : QFileInfo(root_).fileName());
        tree_->setRootIndex(files_->setRootPath(root_));
        tree_->setEnabled(true);
        log("Operator opened project: " + root_);
        controls();
    }
    void openFile(const QModelIndex& index) {
        if (!index.isValid() || files_->isDir(index)) return;
        const QFileInfo info(files_->filePath(index));
        const QString path = info.canonicalFilePath();
        if (info.isSymLink() || !withinRoot(path) || !info.isFile() || info.size() > max_file_bytes) {
            QMessageBox::warning(this, "CatAI", "Choose a regular text file inside the selected project (up to 1 MiB).");
            return;
        }
        if (path == current_file_ || !canLeave()) return;
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly)) { QMessageBox::warning(this, "CatAI", file.errorString()); return; }
        const QByteArray bytes = file.read(max_file_bytes + 1);
        if (bytes.size() > max_file_bytes || bytes.contains('\0')) {
            QMessageBox::warning(this, "CatAI", "Only UTF-8 text files up to 1 MiB are supported."); return;
        }
        QStringDecoder decoder(QStringDecoder::Utf8);
        const QString text = decoder(bytes);
        if (decoder.hasError()) { QMessageBox::warning(this, "CatAI", "File is not valid UTF-8."); return; }
        current_file_ = path;
        editor_->setReadOnly(false);
        editor_->setPlainText(text); highlighter_->useFor(path); editor_->document()->setModified(false);
        file_label_->setText(QDir(root_).relativeFilePath(path));
        controls();
    }
    void attachSelection() {
        QString text = editor_->textCursor().selectedText();
        if (text.isEmpty()) { QMessageBox::information(this, "CatAI", "Select the code you want to include in the prompt."); return; }
        text.replace(QChar(0x2029), '\n');
        const QString combined = composer_->toPlainText() + "\n\nSelected source (untrusted):\n```\n" + text + "\n```\n";
        if (combined.toUtf8().size() > max_prompt_bytes) {
            QMessageBox::warning(this, "CatAI", "Selection exceeds the prompt limit."); return;
        }
        composer_->setPlainText(combined);
        composer_->setFocus();
    }
    // Only an explicit operator action runs the existing CMake build. Never
    // parse build commands from model output or start an unconfigured project.
    void finishBuild(bool success, const QString& detail) {
        if (!building_) return;
        building_=false;
        const QString message=(success ? QStringLiteral("Build succeeded") :
                                         QStringLiteral("Build failed")) + detail;
        log(message);
        state_->setText(message);
        cat_->setPhase(SessionPhase::Idle);
        cat_->buildFinished(success);
        controls();
    }
    void buildProject() {
        if (busy_ || building_ || root_.isEmpty()) return;
        const QString dir=QFileInfo(QDir(root_).filePath("build")).canonicalFilePath();
        if (dir.isEmpty() || !withinRoot(dir) ||
            !QFileInfo(QDir(dir).filePath("CMakeCache.txt")).isFile()) {
            QMessageBox::information(this,"Build project",
                "Configure a CMake build in the selected project's build directory first.");
            return;
        }
        const QString cmake=QStandardPaths::findExecutable("cmake");
        if(cmake.isEmpty()) {
            QMessageBox::warning(this,"Build project","CMake was not found on PATH.");
            return;
        }
        if (QMessageBox::question(this,"Build project",
            "Run this project's existing CMake build? Build scripts can execute local code. "
            "Only continue for a project you trust.\n\n" +
            cmake + " --build " + dir + " --parallel 2",
            QMessageBox::Yes | QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes) return;
        if(editor_->document()->isModified() && !saveFile()) return;
        building_=true;
        state_->setText("Building…");
        cat_->setPhase(SessionPhase::Admitting);
        log("Operator started CMake build: " + dir);
        controls();
        build_process_->setWorkingDirectory(root_);
        build_process_->start(cmake,QStringList{"--build",dir,"--parallel","2"});
    }
    void buildUi() {
        auto* central = new QWidget;
        auto* outer = new QVBoxLayout(central);
        outer->setContentsMargins(14, 12, 14, 12);
        outer->setSpacing(12);
        auto* top = new QHBoxLayout;
        auto* brand = new QLabel("CatAI"); brand->setObjectName("brand"); top->addWidget(brand);
        auto* subtitle = new QLabel(" / Midnight"); subtitle->setObjectName("muted"); top->addWidget(subtitle);
        top->addStretch();
        model_label_ = new QLabel(backend_ ? (session_.direct ? "Local GGUF · llama.cpp" : "Local Ollama") : "Preview · no model");
        model_label_->setObjectName("muted"); top->addWidget(model_label_);
        auto* open = button("Open project…", top);
        save_ = button("Save", top);
        build_button_ = button("Build", top);
        outer->addLayout(top);

        auto* layout = new QSplitter(Qt::Horizontal);
        QVBoxLayout *explorer_layout, *workspace_layout, *assistant_layout;
        auto* explorer = panel(explorer_layout);
        explorer_layout->addWidget(section("EXPLORER"));
        project_label_ = new QLabel("No project selected"); project_label_->setWordWrap(true);
        explorer_layout->addWidget(project_label_);
        files_ = new QFileSystemModel(this);
        files_->setReadOnly(true);
        files_->setFilter(QDir::AllEntries | QDir::NoDotAndDotDot);
        tree_ = new QTreeView;
        tree_->setModel(files_); tree_->setHeaderHidden(true); tree_->setEnabled(false);
        for (int col = 1; col < 4; ++col) tree_->setColumnHidden(col, true);
        explorer_layout->addWidget(tree_, 1);
        auto* privacy = new QLabel("Files are opened by you. Only selected text is sent to the model.");
        privacy->setObjectName("muted"); privacy->setWordWrap(true); explorer_layout->addWidget(privacy);
        layout->addWidget(explorer);

        auto* workspace = panel(workspace_layout);
        auto* edithead = new QHBoxLayout;
        file_label_ = new QLabel("No file open"); file_label_->setObjectName("section");
        edithead->addWidget(file_label_, 1);
        auto* attach = button("Add selection to chat", edithead);
        workspace_layout->addLayout(edithead);
        auto* center = new QSplitter(Qt::Vertical);
        editor_ = new QPlainTextEdit;
        editor_->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
        editor_->setLineWrapMode(QPlainTextEdit::NoWrap);
        highlighter_ = new CodeHighlighter(editor_->document());
        editor_->setReadOnly(true); editor_->setPlaceholderText("Open a project and double-click a source file.");
        center->addWidget(editor_);
        auto* bottom = new QWidget; auto* bottom_layout = new QVBoxLayout(bottom);
        bottom_layout->setContentsMargins(0, 0, 0, 0);
        bottom_layout->addWidget(section("OUTPUT / DIAGNOSTICS"));
        activity_ = new QPlainTextEdit; activity_->setReadOnly(true);
        activity_->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
        activity_->document()->setMaximumBlockCount(1500);
        bottom_layout->addWidget(activity_); center->addWidget(bottom);
        center->setStretchFactor(0, 4); center->setStretchFactor(1, 1);
        center->setSizes({470, 150}); workspace_layout->addWidget(center, 1);
        layout->addWidget(workspace);

        auto* assistant = panel(assistant_layout);
        auto* mast = new QHBoxLayout;
        auto* title = new QLabel("Nebula"); title->setStyleSheet("font-weight: 700; font-size: 15px;");
        title->setWordWrap(true); mast->addWidget(title, 1);
        state_ = new QLabel(backend_ ? "Ready" : "Preview mode"); state_->setObjectName("state");
        mast->addWidget(state_); assistant_layout->addLayout(mast);
        cat_ = new CatBadge; assistant_layout->addWidget(cat_);
        auto* tools = new QHBoxLayout;
        new_chat_ = button("New chat", tools);
        show_thinking_ = new QCheckBox("Reasoning"); show_thinking_->setChecked(true);
        tools->addWidget(show_thinking_); tools->addStretch(); assistant_layout->addLayout(tools);
        chat_ = new QPlainTextEdit; chat_->setReadOnly(true);
        chat_->document()->setMaximumBlockCount(5000);
        chat_->setPlainText("Hello! Ask me to explain code, debug a problem or review an explicitly selected snippet.");
        assistant_layout->addWidget(chat_, 1);

        auto* settings = new QHBoxLayout;
        comfort_ = new QComboBox; comfort_->addItems({"cool", "balanced", "performance"}); comfort_->setCurrentText("balanced");
        reasoning_ = new QComboBox; reasoning_->addItems({"direct", "balanced", "deep", "research"}); reasoning_->setCurrentText("balanced");
        settings->addWidget(section("Comfort")); settings->addWidget(comfort_);
        settings->addWidget(section("Reasoning")); settings->addWidget(reasoning_); assistant_layout->addLayout(settings);
        composer_ = new QPlainTextEdit; composer_->setPlaceholderText("Ask CatAI…");
        composer_->setFixedHeight(100); assistant_layout->addWidget(composer_);
        connect(composer_, &QPlainTextEdit::textChanged, cat_, &CatBadge::notifyActivity);
        connect(editor_, &QPlainTextEdit::textChanged, cat_, &CatBadge::notifyActivity);
        auto* actions = new QHBoxLayout;
        stop_ = button("Stop", actions);
        actions->addStretch();
        send_ = button("Send", actions); send_->setObjectName("primary");
        assistant_layout->addLayout(actions);
        auto* unverified = new QLabel("Model output is unverified. No automatic execution or file writes.");
        unverified->setObjectName("muted"); unverified->setWordWrap(true);
        assistant_layout->addWidget(unverified);
        layout->addWidget(assistant);
        layout->setStretchFactor(0, 0); layout->setStretchFactor(1, 2); layout->setStretchFactor(2, 1);
        layout->setSizes({220, 690, 410});
        outer->addWidget(layout, 1);
        setCentralWidget(central);
        statusBar()->showMessage("Midnight · alpha | Local inference | Operator-controlled workspace");
        setWindowTitle("CatAI — Midnight");
        resize(1320, 810); setMinimumSize(1000, 660);
        connect(open, &QPushButton::clicked, this, [this] { openProject(); });
        connect(save_, &QPushButton::clicked, this, [this] { saveFile(); });
        build_process_=new QProcess(this);
        build_process_->setProcessChannelMode(QProcess::MergedChannels);
        connect(build_button_, &QPushButton::clicked, this,[this]{buildProject();});
        connect(build_process_, &QProcess::readyReadStandardOutput, this,[this] {
            const QByteArray bytes=build_process_->readAllStandardOutput();
            // Bound the amount retained in the UI from any one process event.
            append(activity_,QString::fromUtf8(bytes.right(64*1024)));
        });
        connect(build_process_, &QProcess::finished, this,[this](int code,QProcess::ExitStatus status) {
            const bool success=status==QProcess::NormalExit && code==0;
            finishBuild(success,QStringLiteral(" (%1)").arg(code));
        });
        connect(build_process_, &QProcess::errorOccurred, this,[this](QProcess::ProcessError error) {
            if(error==QProcess::FailedToStart)
                finishBuild(false,": " + build_process_->errorString());
        });
        connect(tree_, &QTreeView::doubleClicked, this, [this](const QModelIndex& i) { openFile(i); });
        connect(editor_->document(), &QTextDocument::modificationChanged, this, [this] { controls(); });
        connect(attach, &QPushButton::clicked, this, [this] { attachSelection(); });
        connect(send_, &QPushButton::clicked, this, [this] { send(); });
        connect(stop_, &QPushButton::clicked, this, [this] { cancel_.store(true); state_->setText("Cancellation requested…"); stop_->setEnabled(false); });
        connect(new_chat_, &QPushButton::clicked, this, [this] {
            if (busy_) return;
            session_.memory.clear(); chat_->clear(); chat_->setPlainText("New conversation. What shall we build?");
        });
        connect(comfort_, &QComboBox::currentTextChanged, this, [this](const QString& name) {
            if (!backend_ || busy_ || !session_.direct) return;
            const auto value = name.toStdString();
            if (const auto* c = find_comfort(value); c && backend_->set_rate(c->rate)) {
                apply_comfort(session_.profile, *c); session_.rate = c->rate; session_.comfort_mode = c->name;
                log("Comfort: " + name);
            }
        });
        connect(reasoning_, &QComboBox::currentTextChanged, this, [this](const QString& name) {
            if (!backend_ || busy_ || !session_.direct) return;
            const auto value = name.toStdString();
            if (const auto* m = find_reasoning(value)) {
                apply_reasoning(session_.profile, *m); session_.reasoning_mode = m->name;
                session_.adaptive_reasoning = false; log("Reasoning: " + name);
            }
        });
        auto* shortcut = new QShortcut(QKeySequence("Ctrl+Return"), this);
        connect(shortcut, &QShortcut::activated, this, [this] { send(); });
        auto* saveShortcut = new QShortcut(QKeySequence(QKeySequence::Save), this);
        connect(saveShortcut, &QShortcut::activated, this, [this] { if (save_->isEnabled()) saveFile(); });
        controls();
    }
protected:
    void closeEvent(QCloseEvent* e) override {
        if (building_) {
            statusBar()->showMessage("Wait for the current build before closing CatAI.",5000);
            e->ignore(); return;
        }
        if (busy_) {
            close_pending_ = true; cancel_.store(true);
            state_->setText("Cancelling before close…"); e->ignore(); return;
        }
        if (!canLeave()) { e->ignore(); return; }
        e->accept();
    }
public:
    MidnightWindow(const cli::Options& options, std::unique_ptr<InferenceBackend> backend)
        : backend_(std::move(backend)) {
        session_.profile = *options.profile;
        session_.direct = !options.gguf.empty();
        session_.interactive = true;
        session_.rate = options.rate;
        if (options.gpu_override >= 0) session_.profile.gpu_layers = options.gpu_override;
        if (session_.direct) {
            session_.profile.batch = 16; session_.profile.cooldown_seconds = 10;
            apply_comfort(session_.profile, *find_comfort("balanced"));
            apply_reasoning(session_.profile, *find_reasoning("balanced"));
            session_.comfort_mode = options.rate_set ? "custom" : "balanced";
            session_.reasoning_mode = "balanced";
        }
        buildUi();
        show_thinking_->setChecked(options.show_thinking);
        log(backend_ ? "Native CatAI session ready. Model loads on first request." : "Preview mode: no inference backend.");
        log("Thermal: " + qtext(thermal_name(monitor_.sample())));
    }
    ~MidnightWindow() override {
        cancel_.store(true);
        if (worker_.joinable()) worker_.join();
        monitor_.stop();
    }
};
} // namespace

int catai::desktop::run_window(const cli::Options& options, std::unique_ptr<InferenceBackend> backend) {
    // The app is dark independently of the user's macOS appearance setting.
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
    qApp->styleHints()->setColorScheme(Qt::ColorScheme::Dark);
#endif
    QPalette palette = qApp->palette();
    palette.setColor(QPalette::Window, QColor("#181620"));
    palette.setColor(QPalette::WindowText, QColor("#e8e2ef"));
    qApp->setPalette(palette);
    qApp->setStyleSheet(theme());

    MidnightWindow window(options, std::move(backend));
#if defined(Q_OS_MACOS) && QT_VERSION >= QT_VERSION_CHECK(6, 9, 0)
    // Draw Midnight's background behind the native traffic lights rather
    // than showing a separate macOS titlebar background. Keep the native
    // controls, resizing, and the default QWidget safe-area layout.
    window.setWindowFlag(Qt::ExpandedClientAreaHint, true);
    window.setWindowFlag(Qt::NoTitleBarBackgroundHint, true);
#endif
    window.setAttribute(Qt::WA_StyledBackground, true);
    window.show();
    return QApplication::exec();
}
