# P0-006A: security acceptance gate

Native Metal inference remains on macOS. OpenShell is a separate local execution environment for future verifier actions, not a sandbox around the native CatAI process. The policy template is based on the documented v1 schema. No gateway or sandbox is provisioned by CatAI. All model capabilities remain denied, including after a successful probe.

1. Install OpenShell from https://docs.nvidia.com/openshell/latest/about/installation and configure a local gateway according to the installed release. Record the CLI version and driver. Do not use a remote gateway, providers, GPU access, credentials, host mounts or real project files for this stage.
2. From the repository root, inspect `openshell sandbox create --help`. Create a disposable sandbox with `openshell sandbox create --name catai-probe --from nvcr.io/nvidia/base/ubuntu:24.04 --policy security/openshell-policy.yaml -- /bin/bash`. Keep the session open. If a listed policy path is missing, hard_requirement may reject startup; investigate the image rather than relaxing enforcement.
3. In a second terminal run `bash scripts/openshell_probe.sh catai-probe`. Review the effective policy printed before confirming. The fixed probe checks a non-root identity, temporary workspace read/write and denial of a system-directory write. The latter can also be denied by ordinary Unix permissions; it is not independent proof of Landlock.
4. Before enabling tools in a later stage, validate reads/writes outside the workspace against a synthetic otherwise-readable canary, symlink and traversal attempts, no network egress (with a controlled reachable test endpoint), no host mounts or credentials, effective enforcement and logs, timeouts and cleanup, process and memory ceilings, and failure-closed behaviour on a lost gateway. Verify the correct local driver and effective policy. No real project files until all checks pass.
5. Delete the disposable sandbox (`openshell sandbox delete catai-probe`) and shut down the unused gateway as appropriate for the installed version to avoid unnecessary resource consumption.

References: https://docs.nvidia.com/openshell/latest/reference/policy-schema and https://docs.nvidia.com/openshell/latest/sandboxes/manage-sandboxes . The template and CLI commands are not runtime-validated in this build. The probe is not a security certification and cannot grant permissions.

## P0-006B — launcher and preliminary acceptance tooling
- `bash start.sh` launches the existing native direct backend with Balanced defaults, using local Ollama model metadata or `CATAI_GGUF` (absolute readable path). No builds, downloads or gateway startup.
- `bash scripts/openshell_acceptance.sh catai-probe` extends the operator smoke probe with symlink/traversal write-denial checks. These may be denied by Unix permissions alone and are not proof of isolation. All capabilities remain locked; live Mac gateway, effective policy, readable canary, controlled network tests, host isolation, resource limits and failure-closed tests are outstanding.

## P0-012C — calendar-only capability

The separate `security/openshell-calendar-policy.yaml` grants only curl HTTPS
GET to the Google primary calendar events endpoint. All coding and verifier
sandbox policies remain unchanged. The native launcher calls a fixed operator
bridge, not model-generated commands. Google refresh credentials remain on the
host; the dedicated local sandbox receives a short-lived access token via stdin.
No calendar write, provider attach, host mount or general browsing permission.
Review the effective policy, gateway locality and enforcement before consent;
see COMMANDS.md for setup. Runtime verification must be done on the Mac.
