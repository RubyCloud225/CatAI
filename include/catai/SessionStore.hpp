#pragma once
#include "catai/ConversationMemory.hpp"
#include <string>
namespace catai {
// Explicit operator-only persistence of bounded conversation excerpts.
void save_session(const ConversationMemory&, const std::string& name);
void load_session(ConversationMemory&, const std::string& name);
}
