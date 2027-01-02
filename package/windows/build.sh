#!/bin/bash
# package/windows/build.sh [VERSION]: reVCS-VERSION-windows-x86_64.zip, ready to play but for the player's disc. No game files.
# With docker; IN_CONTAINER=1: this is already a system like that of the Dockerfile (GitHub). JOBS: parallel jobs, default 4.
# PORTS: a checkout of https://github.com/Polarrrris/PortMaster-Ports (disc/ makes the game's files); fetched when not given
set -e
cd "$(dirname "$0")/../.."
if [ -z "$IN_CONTAINER" ]; then
	docker build -q -t revcs-windows package/windows
	exec docker run --rm -u "$(id -u):$(id -g)" -e IN_CONTAINER=1 -e LCS_RENDERER="${LCS_RENDERER:-VULKAN}" -e JOBS="${JOBS:-4}" ${PORTS:+-e PORTS=/ports -v "$(realpath "$PORTS"):/ports:ro"} -v "$PWD:$PWD" -w "$PWD" revcs-windows package/windows/build.sh "$1"
fi
renderer=${LCS_RENDERER:-VULKAN}
case $renderer in
	VULKAN) B=build-windows; suffix=; offscreen=ON ;;
	D3D9) B=build-windows-d3d9; suffix=-d3d9; offscreen=OFF ;;
	*) echo "Invalid LCS_RENDERER: $renderer" >&2; exit 1 ;;
esac
mkdir -p "$B"
. package/sdl.sh
T=x86_64-w64-mingw32
cmake -G Ninja -S . -B $B -DCMAKE_TOOLCHAIN_FILE="$PWD/vendor/windows64.cmake" -DSDL_OFFSCREEN="$offscreen" -DLCS_RENDERER="$renderer"
cmake --build $B -j "${JOBS:-4}" --target reVCS

name=reVCS${1:+-$1}$suffix-windows-x86_64; W=$(mktemp -d); O=$W/reVCS; mkdir -p $O/licenses
$T-strip --strip-debug -o $O/reVCS.exe $B/reVCS.exe	# the names of the functions stay, for reports (src/skel/CrashReport.cpp)
echo "reVCS ${1:-build $(git log -1 --format='%h of %cs')}" > $O/version.txt	# for reports: package/play.sh, play.cpp
$T-windres package/windows/app.rc $B/app.o
CXX=$T-g++-posix EXTRA=$PWD/$B/app.o "$PORTS/disc/add.sh" $O
$T-g++-posix -std=c++17 -O2 -s -static -municode -mwindows -o $O/play.exe package/windows/play.cpp $B/app.o -lcomdlg32 -lole32 -lshell32 -luuid
# only libraries of Windows itself, and the one of the graphics driver
for f in $O/*.exe; do
	$T-objdump -p $f | sed -n 's/.*DLL Name: //p' | while read -r l; do
		case ${l,,} in kernel32.dll|user32.dll|gdi32.dll|winmm.dll|imm32.dll|ole32.dll|oleaut32.dll|version.dll|advapi32.dll|setupapi.dll|shell32.dll|comdlg32.dll|msvcrt.dll|vulkan-1.dll|d3d9.dll|xinput1_4.dll|xinput9_1_0.dll|xinput1_3.dll) ;; *) echo "$f needs $l"; exit 1 ;; esac
	done
done
if [ "$renderer" = D3D9 ]; then
	$T-objdump -p "$O/reVCS.exe" > "$B/imports.txt"
	grep -qi 'DLL Name: d3d9.dll' "$B/imports.txt"
	if grep -Eqi 'DLL Name: (vulkan-1|opengl32)\.dll' "$B/imports.txt"; then
		echo "Unexpected graphics API import" >&2; exit 1
	fi
	sed 's/a graphics card with a Vulkan driver/a Direct3D 9 graphics card with Shader Model 3.0 (experimental)/; s/$/\r/' package/windows/README.txt > $O/README.txt
	cp "new chat/D3D9.md" "$O/D3D9.md"
else
	sed 's/$/\r/' package/windows/README.txt > $O/README.txt
fi
cp vendor/SDL2/LICENSE.txt $O/licenses/SDL2.txt; cp vendor/librw/LICENSE $O/licenses/librw.txt; cp vendor/glslang/LICENSE.txt $O/licenses/glslang.txt
rm -f $name.zip; (cd $W && zip -qr9 -X "$OLDPWD/$name.zip" reVCS); rm -r $W; ls -l $name.zip
