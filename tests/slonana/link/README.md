# Linking the slonana validator with ftlc (2026-12-29, slonana v0.1.9374, fork at 229708b)

It links. All 734 files compile with `-c` (systemd support off) and link with the third-party libraries built
from source. The binary starts, passes 7 offline selftests and signs a file identically to the g++ build.
It has not been run as a validator.

Order: `tls.sh` (gmp, nettle, gnutls once with gcc, for their generated headers and a compile log; gnutls with
--disable-hardware-acceleration), `conf.sh`, `b1.sh` `b2.sh` `b3.sh` (ftlc -c of each library), `replay.awk`
(turns a `make V=1` log into ftlc -c commands), `ossl.sh`, then `validator-one-c.sh` per file and
`validator-link-all.sh`. `*_shim.c`, `uring_shim.h` and `cpuid_ctor.c` fill small gaps. The gost28147 object
is compiled from preprocessed source (`-E`, then `-c`) and linked first.

Time on a busy 16-thread laptop: `-c` 35 s, link 149 s, 23 GB peak; g++ -O2 663 s for the same 734 files.
Libraries alone are about 48 s of the link.

The scripts expect the sandbox layout they were written in (/w, /l, /f) and library sources unpacked under
/l/x. They are a record, not a one-command tool.
