# Status — 2026-11-27

- P0-001: owner validated 5/5 native macOS tests (0.32 s).
- P0-002: owner validated 7/7 native macOS tests, discovery of 10 models and live Advanced Eco inference: 561 generated tokens, 26.080980 tokens/s, total 29657 ms, load 7837 ms. Live server-side cancellation remains unverified.
- P0-003: thermal monitoring implemented. Linux regression 9/9 and mock HTTP 4/4 passed. Native Objective-C++ compilation and sensor verification pending owner acceptance.
- P0-004: automatic resource enforcement, cooling and cancellation policy pending.

Advanced Eco remains the default. Thermal monitoring does not enforce limits or measure degrees Celsius or watts. On non-macOS systems the provider reports unavailable. No full syntax highlighting yet.
