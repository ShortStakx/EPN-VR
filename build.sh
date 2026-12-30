#!/bin/sh
# Builds "EPN-VR Launcher.exe" and everything inside it. Needs ziglang 0.17.1 (pip) and Rust 1.100.1 with rust-src (rustup).
set -e
cd "$(dirname "$0")"
Z="python3 -m ziglang"; T="-target x86_64-windows-gnu"; V="-mcpu=x86_64_v2 -std=c++20"

echo "pretend headset"
(cd desktop && $Z c++ $T $V -O2 -s -shared -w -Ithird_party src/desktop.cpp -o openxr_loader.dll -ld3d11 -ld3d12 -ldxgi -lgdi32 -luser32 -lwinmm -lole32 -ladvapi32)

echo "finger tracking"
(cd fingers && $Z rc /:auto-includes gnu /fo res.res -- res.rc && $Z c++ $T -std=c++20 -O2 -s -w -municode -Wl,--subsystem,windows src/main.cpp res.res -o "EPN-VR Fingers.exe" -lshell32 -luser32)

echo "the mod"
(cd mod/src && $Z c++ $T -std=c++20 -O2 -shared -s -I../third_party -w plugin.cpp -lole32 -lws2_32 -o ../epnvr.dll)
mkdir -p mod/profile/plugins && cp mod/epnvr.dll mod/profile/plugins/

echo "unpacker"
B="$(mktemp -d)"; printf '#!/bin/sh\nexec python3 -m ziglang dlltool "$@"\n' > "$B/x86_64-w64-mingw32-dlltool"; chmod +x "$B/x86_64-w64-mingw32-dlltool"; export PATH="$B:$PATH"   # Rust asks for this tool by name; zig has it
SYS="$(rustc ${RUST_TOOLCHAIN:++$RUST_TOOLCHAIN} --print sysroot)"
(cd unpacker/third_party/oodledec && RUSTC_BOOTSTRAP=1 RUSTFLAGS="--remap-path-prefix=$(pwd)=oodledec --remap-path-prefix=${CARGO_HOME:-$HOME/.cargo}=cargo --remap-path-prefix=${RUSTUP_HOME:-$HOME/.rustup}=rustup --remap-path-prefix=$SYS=rustup/toolchains/stable-x86_64-unknown-linux-gnu" cargo ${RUST_TOOLCHAIN:++$RUST_TOOLCHAIN} build --release --locked -Z build-std=std,panic_abort --target x86_64-pc-windows-gnu)
(cd unpacker && $Z rc /:auto-includes gnu /fo unp.res -- unpacker.rc && $Z c++ $T $V -O2 -w -s -Wl,--subsystem,windows -municode src/unpacker.cpp unp.res -o "EPN-VR Unpacker.exe" third_party/oodledec/target/x86_64-pc-windows-gnu/release/liboodledec.a -lole32 -lshell32 -luser32 -luuid -ladvapi32 -lws2_32 -luserenv -lntdll -lbcrypt -lapi-ms-win-core-synch-l1-2-0)

echo "launcher"
(cd launcher && $Z rc /:auto-includes gnu /fo res.res -- res.rc && $Z c++ $T $V -O3 -ffast-math -s -Wl,--subsystem,windows -municode -w src/main.cpp res.res -o "../EPN-VR Launcher.exe" -lwinhttp -lole32 -lshell32 -luser32 -lgdi32 -ldwmapi -luuid -ladvapi32 -lwinmm)

find . -name '*.pdb' -not -path './.git/*' -delete
sha256sum "EPN-VR Launcher.exe"
