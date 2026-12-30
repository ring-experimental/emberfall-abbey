#!/bin/sh
# the whole game as one APK for telephones -> unreal/Dist/Android_<Shipping|Development>:  sh unreal/tools/package_android.sh [Shipping|Development] [nocook]     log: Export/package_android_<config>.txt
# needs the Android component of UE 5.9 (Epic Games Launcher > Library > UE 5.9 > Options > Android) and NDK 27.2.12479018 (android sdk install "ndk;27.2.12479018")
# signed with the debug key of the engine: good for installing by hand (adb install -r), not for a shop
C=${1:-Shipping}; R=$(cd "$(dirname "$0")/.." && pwd -W); T="$R/Export/package_android_$C.txt"; [ "$2" = nocook ] && K=-skipcook || K=-cook
[ -d "/d/Epic Games/UE_5.9/Engine/Binaries/Android" ] || [ -d "/d/Epic Games/UE_5.9/Engine/Build/Android" ] || { echo "UE 5.9 has no Android component: tick Android in the options of UE 5.9 in the Epic Games Launcher"; exit 2; }
export ANDROID_HOME=${ANDROID_HOME:-$(cygpath -w "$LOCALAPPDATA/Android/Sdk")}; export NDKROOT="${NDKROOT:-$ANDROID_HOME\\ndk\\27.2.12479018}"; export NDK_ROOT="$NDKROOT"
[ -d "$(cygpath "$NDKROOT")" ] || { echo "no NDK at $NDKROOT"; exit 2; }
MSYS2_ARG_CONV_EXCL="*" "/d/Epic Games/UE_5.9/Engine/Build/BatchFiles/RunUAT.bat" BuildCookRun -project="$R/Emberfall/Emberfall.uproject" -noP4 -utf8output -unattended -platform=Android -cookflavor=ASTC -clientconfig=$C -build $K -stage -pak -iostore -compressed -package $([ $C = Shipping ] && echo -nodebuginfo) -archive -archivedirectory="$R/Dist/Android_$C" > "$T" 2>&1
E=$?; echo "exit $E"; grep -E "error|Error:|BUILD SUCCESSFUL|BUILD FAILED|AutomationTool exiting|Success - |Failure - " "$T" | sort -u | cut -c1-300 | tail -${N:-25}; find "$R/Dist/Android_$C" -name "*.apk" -exec ls -la {} + 2>/dev/null
exit $E
