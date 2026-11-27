# CatAI P0 checklist
- [x] P0-001.01 C++20 CMake scaffold
- [x] P0-001.02 Typed model profiles and CLI validation
- [x] P0-001.03 Build, test and run scripts
- [x] P0-001.04 Initial CTest coverage
- [ ] P0-001.05 macOS build and test acceptance
- [ ] P0-002 Ollama client: local endpoint, error handling, model availability, request options
- [ ] P0-003 Interactive terminal and streaming, cancellation
- [ ] P0-004 Model lifecycle and unloading
- [ ] P0-005 macOS thermal state monitoring (Objective-C++)
- [ ] P0-006 Resource controller: single request, thermal admission, cancellation, cooldown
- [ ] P0-007 Model selection and explicit escalation
- [ ] P0-008 Bounded conversation history
- [ ] P0-009 User-authorised source and repository context
- [ ] P0-010 Repeatable active inference benchmarks: power, thermal state, latency, throughput and correctness

GPU power caps and token pacing are not assumed to be available through Ollama. Validate actual behaviour before claiming thermal improvement.
