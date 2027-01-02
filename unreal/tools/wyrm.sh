#!/bin/sh
# builds the dragon of the cradle out of the Fab pack:  sh unreal/tools/wyrm.sh [out] [bake] [ue [tex mesh clips]]
cd "$(dirname "$0")/../.."; U="/d/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe"; R=$(pwd -W)
case " $* " in *" out "*) sh unreal/tools/ue.sh unreal/tools/wyrm_out.py | grep "EM " ;; esac
case " $* " in *" bake "*) "/c/Program Files/Blender Foundation/Blender 5.2/blender.exe" -b -P unreal/tools/wyrm_bake.py | grep -E "relief|skin|membrane|Error" ;; esac
case " $* " in *" mesh "*) rm -f unreal/Emberfall/Content/Emberfall/Chars/wyrm/wyrm/SkeletalMeshes/wyrm.uasset unreal/Emberfall/Content/Emberfall/Chars/wyrm/wyrm/Textures/T_wyrm_height.uasset ;; esac # one that is loaded cannot be made anew
case " $* " in *" ue "*) A=$(echo " $* " | sed 's/.* ue //'); "$U" "$R/unreal/Emberfall/Emberfall.uproject" -run=pythonscript -script="$R/unreal/tools/wyrm_ue.py $A" -EnablePlugins=GeometryScripting -unattended -nosplash -AllowCommandletRendering -stdout -FullStdOutLogOutput > unreal/Export/wyrm/ue.txt 2>&1; grep -E "EM |Error|error:" unreal/Export/wyrm/ue.txt | grep -v "aqProf" | sed 's/^\[[^]]*\]\[[^]]*\]//' | cut -c1-500 ;; esac
