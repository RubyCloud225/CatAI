#include "MidnightWindow.hpp"
#include "NebulaIcon.hpp"
#include "catai/LlamaBackend.hpp"
#include "catai/OllamaClient.hpp"
#include <QApplication>
#include <QMessageBox>
#include <QString>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string_view>
#include <utility>

namespace {
QString qtext(std::string_view s) {
    return QString::fromUtf8(s.data(), static_cast<qsizetype>(s.size()));
}
}

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    app.setApplicationName("CatAI");
    app.setStyle("Fusion");
    catai::desktop::installNebulaIcon();
    const bool preview = argc == 2 && std::string_view(argv[1]) == "--preview";
    auto options = preview ? catai::cli::Options{} : catai::cli::parse_options(argc, argv, false);
    if (options.help) {
        std::cout << "CatAI Midnight: --preview or --interactive [--gguf PATH]\n"; return 0;
    }
    if (!options.error.empty() || (!preview && options.action != "--interactive")) {
        QMessageBox::critical(nullptr, "CatAI", options.error.empty()
            ? QStringLiteral("Launch with bash start.sh --gui, or use --preview.")
            : qtext(options.error));
        return 2;
    }
    try {
        std::unique_ptr<catai::InferenceBackend> backend;
        if (!preview) {
            if (!options.gguf.empty()) {
#ifdef CATAI_LLAMA
                if (options.profile->name != "advanced-eco") throw std::runtime_error("Direct GGUF requires advanced-eco.");
                backend = std::make_unique<catai::LlamaBackend>(options.gguf, options.rate);
#else
                throw std::runtime_error("Direct GGUF backend is not built.");
#endif
            } else {
                backend = std::make_unique<catai::OllamaClient>();
            }
        }
        return catai::desktop::run_window(options, std::move(backend));
    } catch (const std::exception& e) {
        QMessageBox::critical(nullptr, "CatAI", qtext(e.what()));
        return 1;
    }
}
