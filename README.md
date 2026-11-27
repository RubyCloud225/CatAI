# CatAI
Local, resource-aware engineering assistant for macOS, using C++20 and a planned Ollama backend. P0-001 is a buildable CLI scaffold only. No inference, network requests, or thermal control occurs yet.

## Prerequisites
CMake 3.20+, C++20 compiler (on macOS: Xcode Command Line Tools). Ollama is needed starting at P0-002, not for this scaffold.

## Quick start
See COMMANDS.md. Default profile is Qwen Coder 7B. Profiles use the existing local Ollama aliases; their settings are proposed request defaults, not enforced hardware limits. Model aliases and existing Modelfiles need not be overwritten.

## Architecture
Profile registry -> CLI -> planned Ollama client -> planned thermal/resource controller. macOS monitoring will use Objective-C++ only when implemented. No automatic execution of generated code is planned without isolation and user control.
