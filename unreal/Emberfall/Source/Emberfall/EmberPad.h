// PlayStation pads, read straight from the wire: Unreal by itself knows only pads that speak XInput.
#pragma once
#include "CoreMinimal.h"

bool EmPadIsSony(); // the pad that spoke last is one of Sony's
FString EmPadText(const FString& S); // the names of the buttons as they stand on that pad
void EmPadStart(); void EmPadStop();
