# CatAI

Lightweight local developer assistant, C++20, Ollama loopback API. P0-002 adds one-shot inference; no active thermal control yet. The default Advanced Eco profile uses DeepSeek-R1 14B with bounded context and output, not a hardware power cap.

macOS dependencies: `brew install pkgconf json-c` (uses system libcurl if discoverable). Linux: pkg-config, libcurl development package, json-c development package, CMake and C++20 compiler. See COMMANDS.md. No Python runtime required; optional mock HTTP test uses Python 3 standard library only.

Only the local HTTP endpoint 127.0.0.1:11434 is used; no redirects or proxies. Use local downloaded model aliases. Model content is not executed. Source is not published; licence selection deferred.

### Thermal monitoring (P0-003)
On macOS the Foundation-backed Objective-C++ provider reads `NSProcessInfo.thermalState`; a portable stub reports unavailable elsewhere. The C++ monitor polls during active requests, reports transitions and stops on completion, failure or cancellation. No new third-party dependency. Thermal pressure is a categorical OS signal, not a temperature or GPU power measurement. Automatic enforcement is planned for P0-004.
