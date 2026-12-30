# Install, upgrade, remove

For the Slonana fork, use the [fork's releases](https://github.com/slonana-labs/ftlc/releases)
or [build from source](build.md). The [security audit](security-audit/README.md) lists the
verified hashes and explains what the installers change.

The `ftlc.sh` commands below install upstream FTLC from Rysana and can replace a compiler
in the selected directory. The installed compiler determines which releases `ftlc upgrade` uses.
Upstream files are under `https://rysana.com/ftlc/releases/<version>/`.

The release has binaries for x86-64 (2013+) Linux and, experimental, arm64 Linux, macOS on Apple silicon and x86-64 Windows,
and FTLC as a [WebAssembly module](targets/wasm.md) (`ftlc-wasm64-wasi.wasm`, `ftlc-wasm32-wasi.wasm`: experimental; the
installer does not fetch them). The
x86-64 `ftlc` needs a CPU with AVX2 and BMI2: Intel Haswell (2013) or AMD Excavator, or newer; the arm64 Linux one
runs on every ARMv8.0 CPU (Cortex-A53 and newer, Raspberry Pi 3 and newer).

```sh
curl -fsSL https://ftlc.sh | bash   # install the newest release in ~/.ftlc/bin
irm https://ftlc.sh/install.ps1 | iex   # Windows (PowerShell): in %LOCALAPPDATA%\ftlc\bin
```

```sh
ftlc upgrade   # the newest release (ftlc upgrade 0.5.5: that version)
```

```sh
rm -rf ~/.ftlc ~/.cache/ftlc   # remove FTLC and its compile cache
```

`curl -fsSL https://ftlc.sh | FTLC_INSTALL=<dir> bash` installs in `<dir>/bin` instead. The cache is in `$FTLC_CACHE_DIR`
when that is set, else in `$XDG_CACHE_HOME/ftlc` when that is.