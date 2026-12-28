#include "MidnightWindow.hpp"
#include "MahqBackend.hpp"
#include "Mascot.hpp"
#include "CodeHighlighter.hpp"
#include "ChatTranscript.hpp"
#include "AgentSurface.hpp"
#include "TodoDialog.hpp"
#include "catai/TodoConversation.hpp"
#include "catai/TodoBriefing.hpp"
#include <QDialogButtonBox>
#include "catai/Comfort.hpp"
#include "catai/DesktopInferencePolicy.hpp"
#include "catai/InferenceSession.hpp"
#include "catai/LlamaBackend.hpp"
#include "catai/OllamaClient.hpp"
#include "catai/ReasoningBudget.hpp"

#include <QApplication>
#include <QPalette>
#include <QStyleHints>
#include <QStyle>
#include <QByteArray>
#include <QKeySequence>
#include <QKeyEvent>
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
#include <QGraphicsDropShadowEffect>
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
#include <QProcessEnvironment>
#include <QSignalBlocker>
#include <QSizePolicy>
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
using catai::desktop::ChatTranscript;
using catai::desktop::AgentSurface;
constexpr qsizetype max_file_bytes = 1024 * 1024;
constexpr qsizetype max_prompt_bytes = 32768;

QString qtext(std::string_view s) {
    return QString::fromUtf8(s.data(), static_cast<qsizetype>(s.size()));
}

QString theme() {
    return QStringLiteral(R"QSS(
QWidget { background: #171220; color: #e8e2ef; font-size: 13px; }
QMainWindow, QSplitter { background: #171220; }
QWidget#agentSurface, QWidget#agentColumn, QWidget#nebulaView { background: transparent; }
QFrame#composerShell[landing="true"] { border: 1px solid #d0a5ff; background: #2d2140; }
QWidget#messageContent, QWidget#messageRow, QWidget#markdownPanel { background: transparent; }
QFrame#userMessage { background: #30263f; border: 1px solid #4c3a62; border-radius: 14px; }
QFrame#assistantMessage { background: transparent; border: none; }
QLabel#messageCaption { background: transparent; color: #b9a4d3; font-size: 12px; font-weight: 600; }
QLabel#chatNotice { background: transparent; color: #daa5ad; padding: 6px 12px; }
QTextBrowser#chatProse { background: transparent; border: none; color: #e8e2ef; selection-background-color: #514064; }
QFrame#codeCard { background: #211b2c; border: 1px solid #443451; border-radius: 10px; }
QLabel#codeLanguage { background: transparent; color: #baacca; font-size: 12px; }
QPlainTextEdit#chatCode { background: #171321; border: 1px solid #342940; padding: 5px; color: #e7dfef; }
QPushButton#copyCode { background: #342941; border: 1px solid #514065; padding: 4px 10px; font-size: 11px; }
QPushButton#copyCode:hover { background: #49385b; }
QToolButton#reasoningToggle { background: #282135; color: #b8a3d1; border: 1px solid #463957; border-radius: 7px; padding: 6px 10px; }
QToolButton#reasoningToggle:hover { background: #372b49; }
QFrame#composerShell { background: #272035; border: 1px solid #ad8fdb; border-radius: 18px; }
QPlainTextEdit#prompt { background: transparent; border: none; font-size: 18px; padding: 8px; }
QScrollArea#conversation { background: #171220; border: none; }
QLabel#localStatus { color: #96d7a2; background: transparent; }
QPushButton#primary { border-radius: 16px; padding: 9px 18px; }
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
    Profile base_profile_{};
    std::optional<NativeModelFormat> model_format_;
    std::string model_tag_;
    bool mahq_model_=false;
    bool fixed_model_=false, model_ready_=false, discovering_=false, has_chat_=false, workspace_open_=false;
    int selected_index_=-1;
    QProcess* discovery_=nullptr;
    QComboBox* models_=nullptr;
    QSplitter* panes_=nullptr;
    QWidget *explorer_panel_=nullptr, *workspace_panel_=nullptr, *agent_column_=nullptr, *settings_panel_=nullptr;
    QVBoxLayout* agent_shell_=nullptr;
    AgentSurface* agent_surface_=nullptr;
    QFrame* composer_shell_=nullptr;
    QGraphicsDropShadowEffect* composer_glow_=nullptr;
    QPushButton *workspace_toggle_=nullptr, *refresh_models_=nullptr;
    QLabel* local_status_=nullptr;
    QLabel* thermal_status_=nullptr;
    QComboBox* answer_budget_=nullptr;

    std::unique_ptr<InferenceBackend> backend_;
    ThermalMonitor monitor_{native_thermal_state};
    std::thread worker_;
    std::atomic<bool> cancel_{false};
    bool busy_ = false, close_pending_ = false, building_ = false;
    QProcess* build_process_ = nullptr;
    QPushButton* build_button_ = nullptr;
    QString root_, current_file_;
    QPlainTextEdit *editor_ = nullptr, *composer_ = nullptr, *activity_ = nullptr;
    ChatTranscript* chat_=nullptr;
    QLabel *file_label_ = nullptr, *project_label_ = nullptr, *state_ = nullptr, *model_label_ = nullptr;
    QPushButton *send_ = nullptr, *stop_ = nullptr, *new_chat_ = nullptr, *save_ = nullptr;
    QCheckBox* show_thinking_ = nullptr;
    QCheckBox* task_chat_ = nullptr;
    QComboBox *comfort_ = nullptr, *reasoning_ = nullptr;
    QFileSystemModel* files_ = nullptr;
    QTreeView* tree_ = nullptr;
    CatBadge* cat_ = nullptr;
    CodeHighlighter* highlighter_ = nullptr;
    std::unique_ptr<QStringDecoder> thinking_decoder_, answer_decoder_;
    bool display_thinking_ = false;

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
        send_->setEnabled(backend_ && model_ready_ && !busy_ && !building_ && !discovering_);
        models_->setEnabled(!fixed_model_ && !busy_ && !building_ && !discovering_ && models_->count()>0);
        refresh_models_->setEnabled(!fixed_model_ && backend_ && !busy_ && !building_ && !discovering_);
        build_button_->setEnabled(!root_.isEmpty() && !busy_ && !building_ && !discovering_);
        stop_->setEnabled(busy_); stop_->setVisible(busy_);
        new_chat_->setEnabled(!busy_ && !building_);
        const bool adjustable=backend_ && model_ready_ && !busy_ && !building_ && !discovering_;
        comfort_->setEnabled(adjustable);
        answer_budget_->setEnabled(adjustable && !mahq_model_);
        reasoning_->setEnabled(adjustable && model_format_==NativeModelFormat::DeepSeekR1);
        show_thinking_->setEnabled(!busy_);
        task_chat_->setEnabled(!busy_);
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
    void handleSessionEvent(SessionEventKind kind, bool thinking, SessionPhase phase, int status, bool error, const std::string& data) {
        if (kind == SessionEventKind::Phase) { setPhase(phase, status); return; }
        if (kind == SessionEventKind::Diagnostic) {
            log(qtext(data));
            if(error || data=="[resource] Thermal telemetry unavailable; restricted budget" ||
               data=="[resource] Thermal state FAIR; restricted budget") chat_->notice(qtext(data));
            return;
        }
        if (kind == SessionEventKind::ModelFinished) {
            chat_->finishTurn();
            if(!data.empty() && data!="stop") {
                const QString reason=qtext(data);
                const bool limited=data=="length" || data=="answer_limit" || data=="context_limit";
                chat_->notice(limited
                    ? "Response reached a generation limit ("+reason+"). Try a longer answer budget when thermal conditions permit, or request the remaining code with the last excerpt."
                    : "Model ended with: "+reason);
            }
            return;
        }
        if (thinking && !display_thinking_) return;
        auto& decoder = thinking ? thinking_decoder_ : answer_decoder_;
        if (decoder) {
            const QByteArray bytes(data.data(), static_cast<qsizetype>(data.size()));
            const QString decoded = (*decoder)(bytes);
            chat_->appendChunk(thinking,decoded);
        }
    }
    void showBriefing(){
        try{
            const auto brief=todo::daily_brief();
            QDialog dialog(this);dialog.setWindowTitle("CatAI · Daily briefing");dialog.resize(700,540);
            auto* layout=new QVBoxLayout(&dialog);
            auto* view=new QPlainTextEdit(&dialog);view->setReadOnly(true);view->setPlainText(qtext(brief));layout->addWidget(view,1);
            auto* actions=new QHBoxLayout;
            auto* plan=button("Prepare chat plan",actions);auto* close=button("Close",actions);layout->addLayout(actions);
            plan->setEnabled(!busy_&&!building_&&composer_->toPlainText().trimmed().isEmpty());
            connect(plan,&QPushButton::clicked,&dialog,[&]{
                try{task_chat_->setChecked(false);composer_->setPlainText(qtext(todo::briefing_prompt(brief)));dialog.accept();}
                catch(const std::exception& e){QMessageBox::warning(&dialog,"Daily briefing",qtext(e.what()));}
            });
            connect(close,&QPushButton::clicked,&dialog,&QDialog::reject);
            dialog.exec();
        }catch(const std::exception& e){QMessageBox::warning(this,"Daily briefing",qtext(e.what()));}
    }
    void reviewTaskChanges(const todo::ProposalCapture& capture,const std::vector<todo::Task>& snapshot,bool successful) {
        try {
            auto review=capture.review(snapshot,successful);
            if(!review.has_changes())return;
            QDialog dialog(this);dialog.setWindowTitle("Review task changes");dialog.resize(640,400);
            auto* layout=new QVBoxLayout(&dialog);
            auto* label=new QLabel("Review the proposed changes. Nothing is saved until you approve.",&dialog);
            label->setWordWrap(true);layout->addWidget(label);
            auto* preview=new QPlainTextEdit(&dialog);preview->setReadOnly(true);
            preview->setPlainText(qtext(review.description));layout->addWidget(preview,1);
            auto* buttons=new QDialogButtonBox(QDialogButtonBox::Save|QDialogButtonBox::Cancel,&dialog);
            buttons->button(QDialogButtonBox::Save)->setText("Apply task changes");
            buttons->button(QDialogButtonBox::Cancel)->setDefault(true);
            buttons->button(QDialogButtonBox::Save)->setAutoDefault(false);
            layout->addWidget(buttons);
            connect(buttons,&QDialogButtonBox::accepted,&dialog,&QDialog::accept);
            connect(buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
            if(dialog.exec()==QDialog::Accepted){review.apply(todo::Store{});chat_->notice("Task changes saved.");}
            else chat_->notice("Task changes declined.");
        }catch(const std::exception& e){chat_->notice(qtext(e.what()));}
    }
    void send() {
        if (!backend_ || !model_ready_ || busy_ || building_ || discovering_) return;
        const QString text = composer_->toPlainText();
        const QByteArray bytes = text.toUtf8();
        if (text.trimmed().isEmpty()) return;
        if (bytes.size() > max_prompt_bytes || bytes.contains('\0')) {
            QMessageBox::warning(this, "CatAI", "Prompt exceeds the 32 KiB limit or contains NUL.");
            return;
        }
        std::string prompt(bytes.constData(),static_cast<size_t>(bytes.size()));
        std::optional<std::vector<todo::Task>> task_snapshot;
        if(task_chat_->isChecked()){
            try{
                task_snapshot=todo::Store{}.list();
                const auto today=todo::local_date();
                prompt=todo::conversational_prompt(prompt,*task_snapshot,today,todo::startup_calendar(today));
            }catch(const std::exception& e){QMessageBox::warning(this,"CatAI tasks",qtext(e.what()));return;}
        }
        if (worker_.joinable()) worker_.join();
        composer_->clear();
        has_chat_=true;
        refreshLayout();
        thinking_decoder_ = std::make_unique<QStringDecoder>(QStringDecoder::Utf8);
        answer_decoder_ = std::make_unique<QStringDecoder>(QStringDecoder::Utf8);
        display_thinking_ = show_thinking_->isChecked();
        chat_->beginTurn(text,models_->currentText(),display_thinking_);
        busy_ = true; cancel_.store(false);
        setPhase(SessionPhase::Admitting);
        controls();
        // SessionState, model weights and thermal monitor are accessed by
        // exactly one inference owner. UI only receives copied queued events.
        try {
            worker_ = std::thread([this, prompt,task_snapshot] {
                todo::ProposalCapture capture;
                RequestHooks hooks;
                hooks.cancelled = [this] { return cancel_.load(); };
                hooks.on_event = [this,&capture,&task_snapshot](const SessionEvent& e) {
                    if(task_snapshot){
                        if(e.kind==SessionEventKind::ModelChunk&&!e.thinking)capture.append(e.text);
                        if(e.kind==SessionEventKind::ModelFinished)capture.finish(e.text);
                    }
                    const auto kind = e.kind;
                    const auto phase = e.phase;
                    const int status = e.status;
                    const bool thinking = e.thinking, error=e.error_output;
                    const std::string data(e.text);
                    QMetaObject::invokeMethod(this, [this, kind, phase, status, thinking, error, data] {
                        handleSessionEvent(kind, thinking, phase, status, error, data);
                    }, Qt::QueuedConnection);
                };
                int rc = 1;
                try { rc = run_inference(session_, *backend_, monitor_, prompt, hooks); }
                catch (const std::exception& e) {
                    const std::string message(e.what());
                    QMetaObject::invokeMethod(this, [this, message] {
                        log(qtext(message)); chat_->notice(qtext(message));
                    }, Qt::QueuedConnection);
                }
                QMetaObject::invokeMethod(this, [this, rc,capture=std::move(capture),task_snapshot] {
                    if (worker_.joinable()) worker_.join();
                    busy_ = false;
                    chat_->finishTurn(rc);
                    setPhase(SessionPhase::Idle, rc);
                    controls();
                    if(task_snapshot&&!close_pending_)reviewTaskChanges(capture,*task_snapshot,rc==0&&!cancel_.load());
                    if (close_pending_) { close_pending_ = false; QTimer::singleShot(0, this, [this] { close(); }); }
                }, Qt::QueuedConnection);
            });
        } catch (const std::exception& e) {
            busy_ = false;
            chat_->notice(qtext(e.what()));
            chat_->finishTurn(1);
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
        workspace_open_=true;
        refreshLayout();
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
        if (busy_ || building_ || discovering_ || root_.isEmpty()) return;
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
    void refreshLayout() {
        const bool home=!workspace_open_ && !has_chat_;
        model_label_->setVisible(workspace_open_);
        explorer_panel_->setVisible(workspace_open_);
        workspace_panel_->setVisible(workspace_open_);
        save_->setVisible(workspace_open_);
        build_button_->setVisible(workspace_open_);
        workspace_toggle_->setVisible(!root_.isEmpty());
        workspace_toggle_->setText(workspace_open_?"Chat":"Workspace");
        new_chat_->setVisible(has_chat_);
        chat_->setVisible(has_chat_ || workspace_open_);
        agent_column_->setMinimumWidth(workspace_open_?0:660);
        agent_column_->setMaximumWidth(workspace_open_?QWIDGETSIZE_MAX:820);
        agent_shell_->setStretch(0,home?1:0);
        agent_shell_->setStretch(1,home?0:1);
        agent_shell_->setStretch(2,home?1:0);
        cat_->setLandingMode(home,!workspace_open_);
        agent_surface_->setGlowing(home);
        composer_shell_->setProperty("landing",home);
        composer_shell_->style()->unpolish(composer_shell_);
        composer_shell_->style()->polish(composer_shell_);
        composer_glow_->setEnabled(home);
        if(workspace_open_) panes_->setSizes({220,690,410});
        if(home) composer_->setFocus();
    }
    void updateModelLabels() {
        local_status_->setText(model_ready_ ? (mahq_model_?"● Local · MAHQ":session_.direct?"● Local · native":"● Local · Ollama") :
            (backend_?"No local model selected":"Preview"));
        model_label_->setText(model_ready_?models_->currentText():QStringLiteral("Local AI"));
        model_label_->setVisible(workspace_open_);
    }
    void refreshThermal() {
        const auto thermal=native_thermal_state();
        thermal_status_->setText("Thermal: "+qtext(thermal_name(thermal)));
        const QColor color=thermal==ThermalState::Nominal?QColor("#96d7a2"):
            thermal==ThermalState::Fair?QColor("#eac986"):
            thermal==ThermalState::Unknown?QColor("#b8a8c6"):QColor("#ed9999");
        thermal_status_->setStyleSheet("color: "+color.name()+"; background: transparent;");
    }
    void applyDesktopPolicy() {
        if(!backend_ || busy_ || building_ || discovering_) return;
        const auto* comfort=find_comfort(comfort_->currentText().toStdString());
        const auto* reasoning=find_reasoning(reasoning_->currentText().toStdString());
        if(!comfort || !reasoning) return;
        session_.profile=desktop_inference_profile(base_profile_,*comfort,
            answer_budget_->currentData().toInt(),model_format_,*reasoning);
        if(!model_tag_.empty()) session_.profile.model=model_tag_;
        session_.direct=model_format_.has_value();
        session_.interactive=!mahq_model_; // Send the exact prompt, without conversation augmentation.
        if(mahq_model_) {
            session_.profile.max_tokens=64;
            session_.profile.cpu_only=true;
            session_.profile.threads=2;
        }
        session_.rate=comfort->rate;
        if(session_.direct) backend_->set_rate(comfort->rate);
        session_.comfort_mode=comfort->name;
        session_.reasoning_mode=model_format_==NativeModelFormat::DeepSeekR1?reasoning->name:"backend-managed";
        session_.adaptive_reasoning=false;
        log("Comfort: "+comfort_->currentText()+" · batch "+QString::number(session_.profile.batch)+
            " · post-request rest "+QString::number(session_.profile.cooldown_seconds)+" s · token ceiling "+
            QString::number(session_.profile.max_tokens));
    }
    void chooseModel(int index) {
        if(fixed_model_ || busy_ || building_ || discovering_ || index<0 || index==selected_index_) return;
        const QString tag=models_->itemData(index).toString();
        if(tag.isEmpty()) return;
        const bool mahq=models_->itemData(index,Qt::UserRole+2).toBool();
        const bool native=models_->itemData(index,Qt::UserRole+1).toBool();
        const auto format=native?native_model_format(tag.toStdString()):std::optional<NativeModelFormat>{};
        if(native && !format) return;
        std::unique_ptr<InferenceBackend> next;
        if(mahq) {
            try { next=std::make_unique<catai::desktop::MahqBackend>(); }
            catch(const std::exception& e) {
                QMessageBox::warning(this,"MAHQ Native",qtext(e.what()));
                const QSignalBlocker block(models_); models_->setCurrentIndex(selected_index_);
                return;
            }
        } else if(native) {
#ifdef CATAI_LLAMA
            // Resolve known instruction-model GGUFs. Other model families
            // retain Ollama's own chat templates and conservative controls.
            QProcess resolve;
            auto env=QProcessEnvironment::systemEnvironment();
            env.insert("OLLAMA_HOST","127.0.0.1:11434");
            resolve.setProcessEnvironment(env);
            resolve.start("ollama",QStringList{"show","--modelfile",tag});
            QString path;
            if(resolve.waitForStarted(500) && resolve.waitForFinished(3500) &&
                resolve.exitStatus()==QProcess::NormalExit && resolve.exitCode()==0) {
                const auto lines=QString::fromUtf8(resolve.readAllStandardOutput()).split('\n');
                for(const auto& line:lines) if(line.startsWith("FROM ")) {
                    path=line.mid(5).trimmed();
                    if(path.startsWith('"') && path.endsWith('"')) path=path.mid(1,path.size()-2);
                    break;
                }
            }
            if(resolve.state()!=QProcess::NotRunning) { resolve.kill(); resolve.waitForFinished(500); }
            const QFileInfo file(path);
            if(!file.isAbsolute() || !file.isFile() || !file.isReadable()) {
                QMessageBox::warning(this,"Local model","Could not resolve the native GGUF. Choose its Ollama entry instead.");
                const int fallback=models_->findText(tag);
                if(selected_index_<0 && fallback>=0) {
                    {const QSignalBlocker block(models_); models_->setCurrentIndex(fallback);}
                    chooseModel(fallback);
                } else {const QSignalBlocker block(models_); models_->setCurrentIndex(selected_index_);}
                return;
            }
            next=std::make_unique<LlamaBackend>(file.absoluteFilePath().toStdString(),session_.rate,*format);
#else
            return;
#endif
        } else next=std::make_unique<OllamaClient>();
        // The previous request worker is joined before replacing the backend.
        if(worker_.joinable()) worker_.join();
        backend_=std::move(next);
        model_tag_=tag.toStdString();
        model_format_=format;
        mahq_model_=mahq;
        applyDesktopPolicy();
        selected_index_=index; model_ready_=true;
        state_->setText("Ready");
        updateModelLabels(); refreshThermal(); controls();
        log("Selected local model: "+models_->currentText());
    }
    void discoverModels() {
        if(!backend_ || fixed_model_ || discovering_ || busy_ || building_) return;
        discovering_=true; state_->setText("Finding local models…"); controls();
        discovery_->start("curl",QStringList{"--noproxy","*","--silent","--show-error","--fail","--connect-timeout","2","--max-time","5","http://127.0.0.1:11434/api/tags"});
    }
    void discoveryDone(bool success) {
        if(!discovering_) return;
        discovering_=false;
        std::vector<std::string> tags;
        if(success) try { tags=OllamaClient::parse_models(discovery_->readAllStandardOutput().toStdString()); }
        catch(const std::exception& e) { log(qtext(e.what())); success=false; }
        const bool has_mahq=catai::desktop::MahqBackend::configured();
        if((!success || tags.empty()) && !has_mahq) {
            if(success) {
                const QSignalBlocker block(models_);
                models_->clear(); model_ready_=false; selected_index_=-1;
            }
            state_->setText(success?"No installed models · refresh":"Ollama unavailable · refresh");
            controls(); updateModelLabels(); return;
        }
        const QString previous=models_->currentText();
        int target=-1, qwen=-1, native_deepseek=-1, mahq_index=-1;
        {
            const QSignalBlocker block(models_);
            models_->clear();
            if(has_mahq) {
                models_->addItem("MAHQ Native · experimental","mahq-native");
                mahq_index=models_->count()-1;
                models_->setItemData(mahq_index,true,Qt::UserRole+2);
            }
            for(const auto& name:tags) {
                const QString tag=qtext(name);
                models_->addItem(tag,tag);
                int preferred=models_->count()-1;
#ifdef CATAI_LLAMA
                if(const auto format=native_model_format(name)) {
                    models_->addItem(tag+" · native",tag);
                    models_->setItemData(models_->count()-1,true,Qt::UserRole+1);
                    preferred=models_->count()-1;
                    if(*format==NativeModelFormat::DeepSeekR1 &&
                       (native_deepseek<0 || tag=="deepseek-r1:1.5b")) native_deepseek=preferred;
                }
#endif
                if(tag.startsWith("qwen",Qt::CaseInsensitive) &&
                   (qwen<0 || tag=="qwen2.5-coder:7b" ||
                    (models_->itemData(preferred,Qt::UserRole+1).toBool() &&
                     !models_->itemData(qwen,Qt::UserRole+1).toBool()))) qwen=preferred;
            }
            target=models_->findText(previous);
            if(target<0) target=mahq_index>=0?mahq_index:(qwen>=0?qwen:(native_deepseek>=0?native_deepseek:0));
            models_->setCurrentIndex(target);
        }
        if(model_ready_ && !mahq_model_ && models_->currentText()==previous) {
            selected_index_=target;
            state_->setText("Ready"); updateModelLabels(); controls(); return;
        }
        selected_index_=-1; model_ready_=false;
        chooseModel(target);
        controls();
    }
    void buildUi() {
        auto* central = new QWidget;
        auto* outer = new QVBoxLayout(central);
        outer->setContentsMargins(14, 12, 14, 12);
        outer->setSpacing(12);
        auto* top = new QHBoxLayout;
        auto* brand = new QLabel("CatAI"); brand->setObjectName("brand"); top->addWidget(brand);
        top->addStretch();
        model_label_ = new QLabel(backend_ ? (session_.direct ? "Local GGUF · llama.cpp" : "Local Ollama") : "Preview · no model");
        model_label_->setObjectName("muted"); top->addWidget(model_label_);
        auto* tasks=button("Tasks",top);
        auto* briefing=button("Briefing",top);
        connect(briefing,&QPushButton::clicked,this,[this]{showBriefing();});
        new_chat_=button("New chat",top);
        workspace_toggle_=button("Workspace",top);
        auto* open = button("Open project…", top);
        save_ = button("Save", top);
        build_button_ = button("Build", top);
        outer->addLayout(top);

        auto* layout = new QSplitter(Qt::Horizontal); panes_=layout;
        QVBoxLayout *explorer_layout, *workspace_layout, *assistant_layout;
        auto* explorer = panel(explorer_layout); explorer_panel_=explorer;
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

        auto* workspace = panel(workspace_layout); workspace_panel_=workspace;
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

        auto* assistant = new AgentSurface; agent_surface_=assistant;
        agent_shell_=new QVBoxLayout(assistant);
        agent_shell_->setContentsMargins(8,4,8,4); agent_shell_->setSpacing(0);
        agent_shell_->addStretch(1);
        agent_column_=new QWidget; agent_column_->setObjectName("agentColumn");
        agent_column_->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);
        assistant_layout=new QVBoxLayout(agent_column_);
        assistant_layout->setContentsMargins(0,0,0,0); assistant_layout->setSpacing(0);
        agent_shell_->addWidget(agent_column_,0,Qt::AlignHCenter);
        agent_shell_->addStretch(1);

        chat_ = new ChatTranscript;
        assistant_layout->addWidget(chat_,1);
        cat_ = new CatBadge; assistant_layout->addWidget(cat_);
        auto* shell=new QFrame; shell->setObjectName("composerShell"); composer_shell_=shell;
        composer_glow_=new QGraphicsDropShadowEffect(shell);
        composer_glow_->setBlurRadius(36);
        composer_glow_->setColor(QColor(174,112,255,130));
        composer_glow_->setOffset(0,0);
        shell->setGraphicsEffect(composer_glow_);
        auto* compose_layout=new QVBoxLayout(shell); compose_layout->setContentsMargins(12,10,12,10);
        composer_ = new QPlainTextEdit;
        composer_->setObjectName("prompt"); composer_->setPlaceholderText("What shall we build today?");
        composer_->installEventFilter(this);
        composer_->setFixedHeight(100); compose_layout->addWidget(composer_);
        auto* actions = new QHBoxLayout;
        models_=new QComboBox; models_->setMinimumContentsLength(14);
        models_->setPlaceholderText("Choose local model");
        models_->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
        actions->addWidget(models_,1);
        local_status_=new QLabel("Local"); local_status_->setObjectName("localStatus"); actions->addWidget(local_status_);
        task_chat_=new QCheckBox("Task chat");actions->addWidget(task_chat_);
        task_chat_->setToolTip("Talk about tasks and the authorised daily calendar snapshot. Changes require approval.");
        connect(task_chat_,&QCheckBox::toggled,this,[this](bool on){
            composer_->setPlaceholderText(on?"Tell me what you need to do…":"What shall we build today?");
        });
        auto* settings_button=button("Settings",actions);
        settings_button->setCheckable(true);
        stop_ = button("Stop", actions);
        send_ = button("Send", actions); send_->setObjectName("primary");
        compose_layout->addLayout(actions);
        settings_panel_=new QWidget;
        auto* settings=new QVBoxLayout(settings_panel_); settings->setContentsMargins(0,4,0,0);
        auto* knobs=new QHBoxLayout;
        comfort_ = new QComboBox; comfort_->addItems({"cool", "balanced", "performance"}); comfort_->setCurrentText("cool");
        reasoning_ = new QComboBox; reasoning_->addItems({"direct", "balanced", "deep", "research"}); reasoning_->setCurrentText("balanced");
        knobs->addWidget(section("Comfort")); knobs->addWidget(comfort_);
        knobs->addWidget(section("Reasoning")); knobs->addWidget(reasoning_);
        settings->addLayout(knobs);
        auto* capacity=new QHBoxLayout;
        capacity->addWidget(section("Answer length"));
        answer_budget_=new QComboBox;
        answer_budget_->addItem("Standard · 2048",2048);
        answer_budget_->addItem("Long · 4096",4096);
        answer_budget_->addItem("Extended · 8192",8192);
        answer_budget_->setCurrentIndex(1);
        capacity->addWidget(answer_budget_,1);
        settings->addLayout(capacity);
        auto* more=new QHBoxLayout;
        show_thinking_=new QCheckBox("Show reasoning"); show_thinking_->setChecked(true);
        more->addWidget(show_thinking_);
        refresh_models_=button("Refresh models",more); more->addStretch();
        settings->addLayout(more);
        compose_layout->addWidget(settings_panel_); settings_panel_->hide();
        connect(settings_button,&QPushButton::toggled,settings_panel_,&QWidget::setVisible);
        assistant_layout->addWidget(shell);
        agent_surface_->setGlowTarget(shell);
        state_ = new QLabel(backend_ ? "Ready" : "Preview mode"); state_->setObjectName("state");
        state_->setWordWrap(true);
        auto* status_row=new QHBoxLayout;
        status_row->addWidget(state_,1);
        thermal_status_=new QLabel; thermal_status_->setObjectName("muted");
        status_row->addWidget(thermal_status_);
        assistant_layout->addLayout(status_row);
        connect(composer_, &QPlainTextEdit::textChanged, cat_, &CatBadge::notifyActivity);
        connect(editor_, &QPlainTextEdit::textChanged, cat_, &CatBadge::notifyActivity);
        layout->addWidget(assistant);
        layout->setStretchFactor(0, 0); layout->setStretchFactor(1, 2); layout->setStretchFactor(2, 1);
        layout->setSizes({220, 690, 410});
        outer->addWidget(layout, 1);
        setCentralWidget(central);
        statusBar()->hide();
        setWindowTitle("CatAI — Midnight");
        resize(1320, 810); setMinimumSize(1000, 660);
        discovery_=new QProcess(this);
        connect(discovery_,&QProcess::finished,this,[this](int code,QProcess::ExitStatus status){
            discoveryDone(code==0 && status==QProcess::NormalExit);
        });
        connect(discovery_,&QProcess::errorOccurred,this,[this](QProcess::ProcessError error){
            if(error==QProcess::FailedToStart) discoveryDone(false);
        });
        connect(models_,&QComboBox::currentIndexChanged,this,[this](int i){chooseModel(i);});
        connect(refresh_models_,&QPushButton::clicked,this,[this]{discoverModels();});
        connect(workspace_toggle_,&QPushButton::clicked,this,[this]{
            workspace_open_=!workspace_open_; refreshLayout();
        });
        connect(tasks,&QPushButton::clicked,this,[this]{
            try {
                catai::desktop::TodoDialog dialog(this);
                if(dialog.exec()!=QDialog::Accepted || dialog.prepared_prompt().isEmpty())return;
                if(busy_ || building_ || !composer_->toPlainText().trimmed().isEmpty()) {
                    QMessageBox::information(this,"CatAI tasks","Finish the current request or clear your draft before preparing a task plan.");return;
                }
                task_chat_->setChecked(false);workspace_open_=false;refreshLayout();composer_->setPlainText(dialog.prepared_prompt());composer_->setFocus();
            }catch(const std::exception& e){QMessageBox::warning(this,"CatAI tasks",qtext(e.what()));}
        });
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
            if (busy_ || building_) return;
            session_.memory.clear(); chat_->clear(); has_chat_=false;
            workspace_open_=false; refreshLayout();
        });
        connect(comfort_,&QComboBox::currentTextChanged,this,[this]{applyDesktopPolicy();});
        connect(reasoning_,&QComboBox::currentTextChanged,this,[this]{applyDesktopPolicy();});
        connect(answer_budget_,&QComboBox::currentIndexChanged,this,[this]{applyDesktopPolicy();});
        auto* thermal_timer=new QTimer(this);
        thermal_timer->setInterval(1500);
        connect(thermal_timer,&QTimer::timeout,this,[this]{refreshThermal();});
        thermal_timer->start();
        refreshThermal();
        auto* shortcut = new QShortcut(QKeySequence("Ctrl+Return"), this);
        connect(shortcut, &QShortcut::activated, this, [this] { send(); });
        auto* saveShortcut = new QShortcut(QKeySequence(QKeySequence::Save), this);
        connect(saveShortcut, &QShortcut::activated, this, [this] { if (save_->isEnabled()) saveFile(); });
        refreshLayout();
        controls();
        QTimer::singleShot(0,this,[this]{
            try{
                const auto* ready=std::getenv("CATAI_CALENDAR_STARTUP");
                if((ready&&std::string_view(ready)=="ready")||!todo::Store{}.list().empty())showBriefing();
            }catch(const std::exception& e){log(qtext(e.what()));}
        });
    }
protected:
    bool eventFilter(QObject* object,QEvent* event) override {
        if(object==composer_ && event->type()==QEvent::KeyPress) {
            const auto* key=static_cast<QKeyEvent*>(event);
            if((key->key()==Qt::Key_Return || key->key()==Qt::Key_Enter) &&
               key->modifiers()==Qt::NoModifier && send_ && send_->isEnabled()) {
                send(); return true;
            }
        }
        return QMainWindow::eventFilter(object,event);
    }
    void closeEvent(QCloseEvent* e) override {
        if (building_) {
            QMessageBox::information(this,"Build running","Wait for the current build before closing CatAI.");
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
        fixed_model_=!options.gguf.empty() || !backend_;
        model_ready_=!options.gguf.empty() && bool(backend_);
        session_.direct = !options.gguf.empty();
        session_.interactive = true;
        session_.rate = options.rate;
        if (options.gpu_override >= 0) session_.profile.gpu_layers = options.gpu_override;
        base_profile_=session_.profile;
        if(session_.direct) model_format_=NativeModelFormat::DeepSeekR1;
        if (session_.direct) {
            session_.profile.batch = 16; session_.profile.cooldown_seconds = 10;
            apply_comfort(session_.profile, *find_comfort("balanced"));
            apply_reasoning(session_.profile, *find_reasoning("balanced"));
            session_.comfort_mode = options.rate_set ? "custom" : "balanced";
            session_.reasoning_mode = "balanced";
        }
        buildUi();
        show_thinking_->setChecked(options.show_thinking);
        if(fixed_model_) {
            const QSignalBlocker block(models_);
            models_->addItem(backend_?QStringLiteral("Native GGUF"):QStringLiteral("Preview"));
        }
        if(model_ready_) {
            applyDesktopPolicy();
            if(options.rate_set && session_.direct) {
                session_.rate=options.rate; backend_->set_rate(options.rate);
            }
        }
        updateModelLabels();
        controls();
        if(!fixed_model_) QTimer::singleShot(0,this,[this]{discoverModels();});
        log(backend_ ? "CatAI session ready. Model loads on first request." : "Preview mode: no inference backend.");
        log("Thermal: " + qtext(thermal_name(monitor_.sample())));
    }
    ~MidnightWindow() override {
        cancel_.store(true);
        if(discovery_ && discovery_->state()!=QProcess::NotRunning) {
            discovery_->disconnect(this);
            discovery_->kill(); discovery_->waitForFinished(500);
        }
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
