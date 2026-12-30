// PlayStation pads, read straight from the wire: Unreal by itself knows only pads that speak XInput.
#pragma once
#include "CoreMinimal.h"

void EmPadPictures(int32 Whose); // 0 Xbox, 1 PlayStation, -1 whatever is in the hands
void EmPadSony(bool b); bool EmPadIsSony(); // the pad that spoke last is one of Sony's
FString EmPadText(const FString& S, int32 Whose = -1); // the names of the buttons become signs that the painter draws as pictures: U+E000 and on for Xbox, U+E020 and on for PlayStation (Whose: 0, 1, or the pad in the hands)
enum class EEmKey : uint8 { A, B, X, Y, LB, RB, LT, RT, L, R, L3, R3, Flick, Left, Up, Right, Down, Menu, Map }; // in the order of those signs
void EmPadStart(); void EmPadStop();
