# FTLC security audit

**30 December 2026 UTC** · [Slonana 0.5.5-slonana.4](https://github.com/slonana-labs/ftlc/tree/8c9dea233ec5f9d5642f45419d6001d66cbc5a98) · [Rysana 0.5.5](https://github.com/rysana-os/ftlc/tree/04df8fc49ed89a7cdd3d308a9ba25953f9fbec10)

This review examined the compiler, runtime, plugins, installation scripts and published binaries
for concealed code, credential theft and unexpected network activity. OpenAI Codex performed
the review using source inspection, controlled execution and local rebuilds.

## Results

**The review found no evidence of a password or wallet stealer, hidden downloader, miner,
backdoor or telemetry.** Ordinary compilation, linking, cache use and the tested plugin
examples made no Internet socket calls. The update command invokes a downloader. The
downloaded installers belong to a separate distribution.

| Question | Result |
| --- | --- |
| What does `ftlc.sh` install? | Upstream Rysana FTLC. Both installers can replace an existing compiler in the selected directory. |
| Did the release binaries match the source? | Yes. The fork's Linux x64 binary and all four upstream binaries offered by the installers matched local rebuilds byte for byte. |
| Can a downloader read passwords? | GNU Wget read a synthetic `.netrc`. In isolated HTTPS tests it used matching credentials after an authentication challenge. The public download requests received no such challenge. |
| What needs attention first? | The runtime can report successful random generation after the OS source fails. Avoid these APIs for generating secrets until the failure handling is fixed. |

The fork snapshot was commit [`8c9dea2`](https://github.com/slonana-labs/ftlc/commit/8c9dea233ec5f9d5642f45419d6001d66cbc5a98).
The upstream snapshot was [`04df8fc`](https://github.com/rysana-os/ftlc/commit/04df8fc49ed89a7cdd3d308a9ba25953f9fbec10).
Source links below point to the audited revisions. The findings describe those snapshots and
the network responses observed on the date above. They do not certify future downloads.

## Findings and recommended changes

### 1. Randomness failure can go unnoticed

**High impact for applications that require unpredictable values.** When the OS fails to supply
four bytes, [`__ftl_getrandom32`](https://github.com/slonana-labs/ftlc/blob/8c9dea233ec5f9d5642f45419d6001d66cbc5a98/src/rt/runtime/regex.c#L1182-L1186) falls back to the
wall clock in whole seconds. The [same fallback](https://github.com/rysana-os/ftlc/blob/04df8fc49ed89a7cdd3d308a9ba25953f9fbec10/src/rt/runtime/regex.c#L1182-L1186)
is present in upstream 0.5.5 and in the local history as far back as `893228e`.

- [`std::random_device`](https://github.com/slonana-labs/ftlc/blob/8c9dea233ec5f9d5642f45419d6001d66cbc5a98/src/rt/prelude/random.hpp#L248-L256) always reports 32 bits of entropy.
- The [intrinsic wrappers](https://github.com/slonana-labs/ftlc/blob/8c9dea233ec5f9d5642f45419d6001d66cbc5a98/src/rt/prelude/intrinsics.hpp#L721-L726) and
  [runtime builtins](https://github.com/slonana-labs/ftlc/blob/8c9dea233ec5f9d5642f45419d6001d66cbc5a98/src/rt/runtime/x87_bits.c#L1268-L1273) for RDRAND and RDSEED
  use the helper and report success on failure.
- [`arc4random` and `tempnam`](https://github.com/slonana-labs/ftlc/blob/8c9dea233ec5f9d5642f45419d6001d66cbc5a98/src/rt/runtime/posix.c#L265-L296) ignore the OS result,
  which can leave their local values uninitialized. The separate `arc4random_buf` loops
  and aborts on permanent errors. The [temporary-name helper](https://github.com/slonana-labs/ftlc/blob/8c9dea233ec5f9d5642f45419d6001d66cbc5a98/src/rt/runtime/posix.c#L1353)
  also uses `__ftl_getrandom32`.

In the [compiled test](evidence/observations.txt), all four OS requests failed.
Consecutive `random_device` results repeated, entropy remained 32, and both hardware-style
functions indicated success. The control obtained distinct values. This demonstrates incorrect
failure handling. The review found no evidence that specific keys were affected.

**Recommendation.** Check the byte count, handle interruptions and short reads, remove the
time fallback, and signal failure as required by each API. Include OS failure and partial-read
cases in regression tests. See [getrandom(2)](https://man7.org/linux/man-pages/man2/getrandom.2.html)
and the [C++ random_device specification](https://eel.is/c%2B%2Bdraft/rand.device).

### 2. Wget consults the user's credential file

**Medium impact when Wget is the selected downloader.** Both the fork's
[updater](https://github.com/slonana-labs/ftlc/blob/8c9dea233ec5f9d5642f45419d6001d66cbc5a98/src/driver/upgrade.cpp#L139-L156) and the [Bash installer](https://ftlc.sh/)
prefer curl and fall back to Wget. Both specify `--no-config` for Wget. Disabling credential
lookup requires the separate [`--no-netrc` option](https://man7.org/linux/man-pages/man1/wget.1.html).

The [driver](https://github.com/slonana-labs/ftlc/blob/8c9dea233ec5f9d5642f45419d6001d66cbc5a98/src/driver/main.cpp#L3792-L3798) expands response files before selecting a
command. An effective `ftlc upgrade --check` can therefore start a download even when supplied
through a response file. Ordinary compilation and `upgrade --help` made no such request.

The review separated file access from network transmission.

1. With the actual fork updater, GNU Wget 1.21.4 opened and [read all 83 bytes](evidence/observations.txt)
   of a synthetic `~/.netrc` whose only entry belonged to an unrelated host. The sandbox blocked
   the network request. The curl 8.5.0 path and the Wget control with `--no-netrc` skipped the file.
2. With the Bash installer's metadata flags, Wget [read a separate 70-byte fixture](evidence/installer-wget.txt)
   before a blocked socket request. Adding `--no-netrc` again prevented the read.
3. [Eleven local HTTPS cases](evidence/netrc-behavior.tsv) used fake credentials and two
   hostnames on an isolated loopback interface. The server recorded only the presence of
   an `Authorization` header. It never stored header values.

| Local HTTPS response | Credential selection observed with GNU Wget 1.21.4 |
| --- | --- |
| Public download, including a redirect | No authorization header, even with a matching entry. |
| HTTP 401 Basic challenge with a matching host | The initial request had no credentials. The retry included authorization. |
| Same challenge with only an unrelated entry, a default-only entry or `--no-netrc` | No authorization header in the tested cases. |
| Challenge on a second host after a redirect | The second host's matching entry could be used. An entry for the original host alone was not forwarded. |

Wget did not upload the credential file. The actual public downloads were fetched separately
with an empty home and no authentication. They returned only HTTP 200 and 302 responses,
with no authentication challenges. No real credentials were used. This observation does not
establish what a different server response, client version or environment would do.

**Recommendation.** Disable netrc lookup, require HTTPS at every redirect and use a trusted
downloader path with a minimal environment. Remove the fallback if equivalent controls cannot
be enforced. The updater already uses [curl protocol restrictions](https://curl.se/docs/manpage.html#--proto-redir).
Its Wget branch permits up to five redirects without an explicit equivalent scheme restriction.

### 3. Installation and updates rely on the publisher's delivery channel

**Medium impact.** The [README at the audited commit](https://github.com/slonana-labs/ftlc/blob/8c9dea233ec5f9d5642f45419d6001d66cbc5a98/readme.md#L13-L19) and the
[installation guide](https://github.com/slonana-labs/ftlc/blob/8c9dea233ec5f9d5642f45419d6001d66cbc5a98/docs/install.md#L12-L13) show commands that run whatever the
installer endpoint returns. Neither command pins the script. The installer checks the compiler
binary after the shell has already received the script.

#### What the two installers do

Both scripts were fetched as text over authenticated HTTPS at 03:19 UTC. Each returned
identical bytes under two different user agents. Both were ASCII, with no concealed control
characters or encoded payloads found. Neither requested administrator privileges, launched
the downloaded compiler, installed a background service, changed a scheduled task or
contained code to enumerate browsers, wallets, SSH keys or cloud credentials.

| Installer | Behavior in the downloaded snapshot |
| --- | --- |
| [Bash, 95 lines](https://ftlc.sh/) | Lines 14–39 detect the OS and architecture and select a downloader and hash tool. Lines 41–83 create temporary files, check the version and SHA-256, set executable permissions and replace `~/.ftlc/bin/ftlc` by default. Lines 85–92 **print** a PATH suggestion. They do not edit shell startup files. |
| [PowerShell, 69 lines](https://ftlc.sh/install.ps1) | Lines 11–26 require Windows x64, select `%LOCALAPPDATA%\ftlc\bin` by default and enable TLS 1.2. Lines 28–53 validate the version and [file hash](https://learn.microsoft.com/en-us/powershell/module/microsoft.powershell.utility/get-filehash), replace `ftlc.exe` and clean up the temporary file. Lines 56–63 can update the current user's registry PATH and the session PATH. When adding the user PATH entry, the script also [clears](https://learn.microsoft.com/en-us/dotnet/api/system.environment.setenvironmentvariable) the user variable `FTLC_INSTALLED`. |

Both honor `FTLC_INSTALL`. Both read [the upstream version](https://rysana.com/ftlc/latest.txt)
and [its checksum list](https://rysana.com/ftlc/releases/0.5.5/checksums.txt), requiring one
matching entry. During this check `rysana.com` redirected binary downloads to
`github.com/rysana-os/ftlc` and then `release-assets.githubusercontent.com`.
The upstream manifest provided Linux x64, Linux arm64, Apple silicon macOS and Windows x64
builds for these scripts. It contained no Intel macOS asset. The [recorded script hashes](evidence/installer-inputs.tsv)
identify the responses reviewed. **Neither installer was executed.**

#### Fork updater and release workflow

The [fork updater](https://github.com/slonana-labs/ftlc/blob/8c9dea233ec5f9d5642f45419d6001d66cbc5a98/src/driver/upgrade.cpp#L185-L266) obtains the version, checksums and
binary from [Slonana releases](https://github.com/slonana-labs/ftlc/releases).
It validates version syntax, requires a unique digest and replaces the executable only after
the hash matches. `--check` stops before installation. Six [offline release fixtures](evidence/observations.txt)
covered a current version, check-only mode, an invalid version, an incorrect checksum,
duplicate entries and a valid replacement. The last case used a disposable copy and the
same verified bytes. All six behaved as expected.

The [release workflow](https://github.com/slonana-labs/ftlc/blob/8c9dea233ec5f9d5642f45419d6001d66cbc5a98/.github/workflows/release.yml#L45-L88) pins actions to commit IDs
and disables checkout credential persistence. A job with `contents: write` restores a compiler
seed using a broad `ftlc-` fallback and can execute it before independently verifying that seed.
It compares the final stages and checks the release manifest later.

**Recommendation.** Pin the intended distribution and verify its release before executing it.
A checksum delivered with a binary detects a mismatch but gives limited protection if both
are replaced. Verify the seed before use, build with read-only permissions, and move publication
to a [separate job with limited permissions](https://docs.github.com/en/actions/reference/security/secure-use).
Verify [signed provenance](https://docs.github.com/en/actions/concepts/security/artifact-attestations)
against the expected project and workflow.

### 4. Objects and cache files contain plaintext source

**Medium impact on shared systems.** The [object writer](https://github.com/slonana-labs/ftlc/blob/8c9dea233ec5f9d5642f45419d6001d66cbc5a98/src/driver/main.cpp#L2119-L2146)
serializes source, paths and definition flags, as [documented](https://github.com/slonana-labs/ftlc/blob/8c9dea233ec5f9d5642f45419d6001d66cbc5a98/docs/command-line.md#L26).
Both a dummy source marker and a `-D` definition were present in the object and its cached
copy. Under `umask 022` each file had mode `0644` and the cache directory had mode `0755`.
Whether other users can read those files also depends on parent directories and access controls.
The regular compile cache is opt-in. [`ftlc run`](https://github.com/slonana-labs/ftlc/blob/8c9dea233ec5f9d5642f45419d6001d66cbc5a98/src/driver/run.cpp#L257) enables
caching by default. No synthetic home-file contents or environment secrets appeared in the
tested outputs.

**Recommendation.** Treat these artifacts as source. Use private directories and `umask 077`,
keep secrets out of compiler arguments, and exclude caches from public build artifacts.

### 5. Optional test recipes evaluate shell commands

**Conditional impact when consuming external build data.** [ossl.sh](https://github.com/slonana-labs/ftlc/blob/8c9dea233ec5f9d5642f45419d6001d66cbc5a98/tests/slonana/link/ossl.sh#L4-L8)
and [validator-one-c.sh](https://github.com/slonana-labs/ftlc/blob/8c9dea233ec5f9d5642f45419d6001d66cbc5a98/tests/slonana/link/validator-one-c.sh#L3-L5) apply `eval` to
generated command data. [replay.awk](https://github.com/slonana-labs/ftlc/blob/8c9dea233ec5f9d5642f45419d6001d66cbc5a98/tests/slonana/link/replay.awk#L18) emits shell
commands from build logs. These [sandbox recipes](https://github.com/slonana-labs/ftlc/blob/8c9dea233ec5f9d5642f45419d6001d66cbc5a98/tests/slonana/link/README.md#L7-L17)
are outside the release workflow and the ordinary test suites. They were reviewed statically.

**Recommendation.** Replace shell evaluation with structured argument arrays. Keep external
builds isolated from credentials and production directories.

## Published binaries and local rebuilds

The tested channels delivered different compilers. The [Slonana release](https://github.com/slonana-labs/ftlc/releases/tag/0.5.5-slonana.4)
identified the fork as `0.5.5-slonana.4`. The [Rysana release](https://github.com/rysana-os/ftlc/releases/tag/0.5.5)
identified the upstream version as `0.5.5`. The [fork metadata](evidence/fork-downloads.tsv)
and [upstream checksums](evidence/installer-inputs.tsv) matched the corresponding local Git snapshots.

| Distribution | Target | Download size in bytes | SHA-256 of both the download and the local build |
| --- | --- | ---: | --- |
| Slonana | Linux x64 | 29,566,752 | `79dad062d64261e30b8091b3b95f06dd111bb378acfe54bae3d11ca86c7e9d3d` |
| Rysana | Linux x64 | 29,341,088 | `2d10f303ee3d57c4d565b02c313d2d585c59ec1602b83d92bd54fc32983e6ab7` |
| Rysana | Linux arm64 | 22,708,704 | `cb258aa6f0f1b2d10309ff10403366a195652a70bd9444d4ea44fa574201b29b` |
| Rysana | macOS arm64 | 23,634,624 | `96dd94016a05bb8ecdd035ff28b1383cc3c7b269cffb4368f74a6fa679965fb9` |
| Rysana | Windows x64 | 28,587,520 | `d0db73805c26686a4c3793e83859b13aac2bd7e8fe75aa7dde8a9e157eb29def` |

The audit client fetched the files with an empty home, verified TLS at every step and followed
the release redirects individually. Downloaded executables stayed outside the build sandbox
and were never launched. Each download was compared directly with its local build using `cmp`.
The binaries matched in full, including the three [cross-compiled targets](evidence/upstream-downloads.tsv).

### How the comparisons were made

1. Fresh snapshots of `0.5.5-slonana.3` and `0.5.5-slonana.4` used GCC 15.2 for generators
   and Clang 22.1.5 for stage 0. GCC 15 had hit an internal compiler error in a full bootstrap
   and Clang 18 lacked required language support. No source patches were needed.
2. The [build procedure](https://github.com/slonana-labs/ftlc/blob/8c9dea233ec5f9d5642f45419d6001d66cbc5a98/docs/build.md#L1-L30) regenerated the runtime cache from 102
   training compilations. Stages 2 and 3 matched each other and the repository checksum for
   Linux x64. The [historical builds](evidence/rebuilds.tsv) include the upstream 0.5.4
   bootstrap compiler, which was itself reproduced from source.
3. For the live download comparison, fresh local copies of both pinned source trees used that
   verified 0.5.4 compiler. Each built the generators, stage 1 and the runtime cache, followed
   by stage 2. Upstream stage 2 produced Linux-hosted cross-compilers using the
   [upstream release recipe](https://github.com/rysana-os/ftlc/blob/04df8fc49ed89a7cdd3d308a9ba25953f9fbec10/.github/workflows/release.yml#L110-L136).
   Those cross-compilers produced the Windows, arm64 Linux and arm64 macOS outputs.
4. The comparison used the repository's manifests and the independently built files. Matching
   bytes show that these downloads can be reproduced from the selected source. They cannot
   exclude defects or malicious logic already present in that source.

## Network and process inventory

| Trigger | Behavior |
| --- | --- |
| Fork `ftlc upgrade` on Linux or macOS | [The driver](https://github.com/slonana-labs/ftlc/blob/8c9dea233ec5f9d5642f45419d6001d66cbc5a98/src/driver/upgrade.cpp#L31-L32) starts at `https://github.com/slonana-labs/ftlc/releases`. Depending on the arguments it requests `/latest/download/latest.txt`, `/download/<version>/checksums.txt` and `/download/<version>/ftlc-<host>`. Redirects can change hosts. Windows and WASI have unavailable stubs. |
| CI on a push to `master` or manual dispatch | GitHub checkout, cache and `gh release` operations. [Publication](https://github.com/slonana-labs/ftlc/blob/8c9dea233ec5f9d5642f45419d6001d66cbc5a98/.github/workflows/release.yml#L147-L161) uses the GitHub job token and checks the default branch. The workflow was inspected statically. |
| Runtime libraries | Programs can use [Linux sockets](https://github.com/slonana-labs/ftlc/blob/8c9dea233ec5f9d5642f45419d6001d66cbc5a98/src/rt/os/linux.c#L646-L663), [macOS sockets](https://github.com/slonana-labs/ftlc/blob/8c9dea233ec5f9d5642f45419d6001d66cbc5a98/src/rt/os/macos.c#L640-L658), [Winsock](https://github.com/slonana-labs/ftlc/blob/8c9dea233ec5f9d5642f45419d6001d66cbc5a98/src/rt/os/windows.c#L1660) and [Windows loopback socket pairs](https://github.com/slonana-labs/ftlc/blob/8c9dea233ec5f9d5642f45419d6001d66cbc5a98/src/rt/os/windows.c#L1812-L1827). [Linux name lookup](https://github.com/slonana-labs/ftlc/blob/8c9dea233ec5f9d5642f45419d6001d66cbc5a98/src/rt/runtime/posix.c#L913-L920) reads hosts data. [Syslog](https://github.com/slonana-labs/ftlc/blob/8c9dea233ec5f9d5642f45419d6001d66cbc5a98/src/rt/runtime/posix_more.c#L918-L920) uses the local `/dev/log` socket. |
| Account and environment APIs | [POSIX account functions](https://github.com/slonana-labs/ftlc/blob/8c9dea233ec5f9d5642f45419d6001d66cbc5a98/src/rt/prelude/posix.hpp#L183-L252) read `/etc/passwd` and `/etc/group` on request. No shadow-password reader was found. The [driver](https://github.com/slonana-labs/ftlc/blob/8c9dea233ec5f9d5642f45419d6001d66cbc5a98/src/driver/main.cpp#L3696-L3707) checks `FTLC_` names for cache decisions. |
| Explicit execution | [`run` and `--diff-opt`](https://github.com/slonana-labs/ftlc/blob/8c9dea233ec5f9d5642f45419d6001d66cbc5a98/src/driver/run.cpp#L155-L222) execute generated programs. [`--pgo-train`](https://github.com/slonana-labs/ftlc/blob/8c9dea233ec5f9d5642f45419d6001d66cbc5a98/src/driver/main.cpp#L4023-L4046) runs the supplied training command through a shell. [Assembly listings](https://github.com/slonana-labs/ftlc/blob/8c9dea233ec5f9d5642f45419d6001d66cbc5a98/src/driver/asm_listing.cpp#L70-L78) invoke objdump. Relinking can [restart the compiler](https://github.com/slonana-labs/ftlc/blob/8c9dea233ec5f9d5642f45419d6001d66cbc5a98/src/driver/main.cpp#L2958-L2960). |
| Source and plugins | [Native plugins](https://github.com/slonana-labs/ftlc/blob/8c9dea233ec5f9d5642f45419d6001d66cbc5a98/plugins/build.sh#L20-L29) are compiled into a separate compiler. The audited fork release listed no plugins. [Plugin file loading](https://github.com/slonana-labs/ftlc/blob/8c9dea233ec5f9d5642f45419d6001d66cbc5a98/src/plugin/load.cpp#L174-L210), includes and [embedding](https://github.com/slonana-labs/ftlc/blob/8c9dea233ec5f9d5642f45419d6001d66cbc5a98/src/front/preprocess.cpp#L3049-L3096) can read files chosen by the input. Isolate untrusted builds even when compiling only. |
| Other URL strings | `rysana.com` appears in diagnostics and documentation. `www.w3.org` identifies an SVG namespace. `llvm.org` and `www.apache.org` appear in attribution and licensing. HTTP-looking text in examples produced no network calls. |

## Local development artifacts

This section covers **ignored files in the audit checkout**. These measurements do not
describe files shipped with a clone or a release. The initial `build/` inventory included
63,938 files, of which 16,761 were third-party headers and 24 were ELF files.

- [Twenty ELF files](evidence/local-artifacts.tsv) were reproduced byte for byte. All 13
  compiler variants produced identical outputs for the same C, C++ and object-file samples.
  The existing `build/stage2` identified itself as 0.5.4 and matched development commit
  `a09d16c`, whose historical checksum file still listed the upstream release.
  `build/seed/ftlc` matched `7773ef1` and `build/stage1` matched `19011ee` (Slonana .2).
- An offline URL recorder showed that 12 of those 13 compilers, including `build/stage2`,
  selected `https://rysana.com/ftlc/latest.txt`. Only `build/stage1` selected this fork's GitHub URL.
- The separate `build/stage1-prof` attempted to create or truncate `/w/prof.bin` even on
  `--version`. Its timer and stack sampler matched the behavior of a local profiling helper.
  With a writable scratch directory, the C++ test produced two 192-byte samples containing
  only zeroes or addresses in its own code. No network activity accompanied them. The
  tracked release compiler did not contain that sampler.
- Exact reproduction remains unverified for the profiler, `build/stage1-zig`,
  `build/stage-pgo` and a 960-byte `build/x.bin` sample. The three experimental compilers
  and the verified local seed each produced a [byte-identical fork stage 2](evidence/compiler-comparison.tsv)
  using known generated inputs. The tiny sample contained CPU and runtime setup, output and
  exit paths, and a main function returning 1. Its inspection found no credential or network operation.

## Coverage and limitations

### Source and history

All 538 tracked files at the audited revision matched the source snapshot byte for byte,
totaling 13,868,364 bytes. Git integrity checks passed. There were no active repository
hooks, submodules, tracked binaries or symlinks. The review scanned 1,313 distinct blobs
reachable through 78 commits across the local refs available at the time. The fork differed
from `04df8fc` in 207 paths, with 63 commits unique to the fork relative to that reference.

Checks covered encoded and joined strings, high-entropy text, numeric arrays, Unicode controls,
secret patterns, process launch sites and raw code emission. No recognized private key or token
patterns matched in the local history. There were no bidirectional controls, invalid UTF-8
sequences or embedded NULs in the tracked tree. Six base64-like strings were character alphabets.
The 100,000-quote input was a [rejection test](https://github.com/slonana-labs/ftlc/blob/8c9dea233ec5f9d5642f45419d6001d66cbc5a98/tests/plugins/lisp_quotes.reject.lisp#L1).
All 34 entries in a 544-byte [decimal formatting table](https://github.com/slonana-labs/ftlc/blob/8c9dea233ec5f9d5642f45419d6001d66cbc5a98/src/rt/runtime/stdio_out.c#L704-L742)
matched independently calculated normalized powers of ten. The [x64 byte arrays](https://github.com/slonana-labs/ftlc/blob/8c9dea233ec5f9d5642f45419d6001d66cbc5a98/src/arch/x64/codegen.cpp#L8314-L8415)
implemented context switches, signal handling, threads and [startup checks](https://github.com/slonana-labs/ftlc/blob/8c9dea233ec5f9d5642f45419d6001d66cbc5a98/src/arch/x64/codegen.cpp#L8528-L8694).
Sensitive-string matches in ignored files came from comments and declarations in third-party headers.

### Linux execution and disassembly

The [198 traced test cases](evidence/runtime-checks.tsv) cover the fork, local compiler variants,
plugin examples and controls. Each row covers the entry program and its descendants. Counts
include blocked attempts. The path column records selected checks, including unsuccessful
lookups. [Selected observations](evidence/observations.txt) distinguish completed reads from lookups.

Tests ran in disposable Linux namespaces with isolated networking, a system-call filter,
read-only source inputs and a synthetic home. The credential fixtures included SSH, cloud,
Solana, Git, browser and shell files plus dummy environment values. Monitoring began at the
sandboxed program's entry. Host shell startup sometimes checked the account database and
local sockets. Host Clang checked configuration paths. The loopback HTTPS tests and public
artifact retrievals were separate from these blocked-network trials.

All 35 compiler comparison tests, 39 plugin tests and six examples passed. The four `bind`
attempts in the comparison suite came from an [invalid-descriptor test](https://github.com/slonana-labs/ftlc/blob/8c9dea233ec5f9d5642f45419d6001d66cbc5a98/tests/slonana/bind_ref_argument.cpp#L6-L7)
built with each compiler.

A symbol-bearing build matched the Linux x64 fork release from byte offset 64 through the
end of the release file. The [static system-call inventory](evidence/static-syscalls.tsv) identified
141 system-call instructions. Another 22 matching byte pairs were operands of other instructions.
No direct socket calls were found. The three identified direct calls to the generic system-call
wrapper were for host identification, child tracking and file replacement. Classification used
surrounding instructions and Linux system-call numbers. It cannot rule out every indirect path.

### Limits

The review combined indicator searches and controlled behavior tests. It did not run native
Windows, macOS or arm64 systems, the two downloaded installers, the release workflow or the
external validator build recipes. No independent release signature or external publisher
identity was established. Untested branches, environment-dependent behavior and future
changes remain possible. Findings are open unless resolved separately after the audited commit.

## Evidence and integrity

The [evidence directory](evidence/) contains selected observations and tab-separated results.
The [SHA-256 manifest](SHA256SUMS) covers this report and all evidence files. From the repository
root, verify the local copy with

```sh
(cd docs/security-audit && sha256sum --check SHA256SUMS)
```

The manifest checks file consistency. Use the signed publication commit to verify which version
of the report was published. No downloaded executable, remote installer, private credential
or temporary signed download URL is included.
