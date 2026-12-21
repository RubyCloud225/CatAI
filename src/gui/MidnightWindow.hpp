#pragma once
#include "catai/CliOptions.hpp"
#include "catai/InferenceBackend.hpp"
#include <memory>
namespace catai::desktop {
int run_window(const cli::Options& options, std::unique_ptr<InferenceBackend> backend);
}
