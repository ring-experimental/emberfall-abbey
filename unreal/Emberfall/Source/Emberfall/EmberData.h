// The numbers of the browser game (Content/Emberfall/Data/*.json), read as they are: metres, seconds, yaw = angle from +z towards +x.
#pragma once
#include "CoreMinimal.h"

struct FEmClip { float D = 1; bool bLoop = false; FString Src; TArray<float> X, Z; };          // X, Z: root motion, 30 samples a second
struct FEmChar { float Height = 1.8f; TMap<FName, FEmClip> Clips; };
struct FEmLunge { bool bOn = false; float T0 = 0, T1 = 0, M = 0; };
struct FEmEvent { float T = 0; FName What; float R = 0; };
struct FEmMove
{
	int32 Index = 0; FName Id, Clip, Rec, Next; FString Snd = TEXT("whoosh_light"); TArray<FVector2D> Win; TArray<FEmEvent> Ev;
	float Can = 1, Stam = 0, M = 1, P = 20, Sp = 1, Wu = 0, W = 0, Tr = 0, Far = 1.25f, Rest = 0, Cd = 0, Near = 0; int32 Ph = 1;
	bool bSlam = false, bCrit = false, bKnock = false, bArc = false, bRun = false; FEmLunge Ln; FVector2D R = FVector2D(0, 2), Arc = FVector2D::ZeroVector;
	float ChainT = -1; int32 ChainI = -1; float RunV = 0, RunMost = 0, RunR = 0; FName RunClip;
};
struct FEmDef
{
	FName Type, Char; FString Name, HitSnd, Voice, DeathSnd, Step; float Hp = 100, Dmg = 10, Poise = 30, Souls = 0, Sight = 13, Walk = 1, Run = 3, Radius = .36f, Guard = 0, Scale = 1, Edge = .08f;
	TMap<FName, FName> Loco; TMap<FName, float> Nom; TArray<FString> Weapon; FVector2D Cd = FVector2D(1, 2); bool bBone = false, bMetal = false, bStrafe = false, bElite = false, bStepHeavy = false, bBoss = false; float WScale = 1; TArray<float> Phases; TArray<FEmMove> Moves;
};
struct FEmSoft { bool bOn = false; float Tel = 1, Dmg = 1, Cd = 1, Parry = 1, Sight = 1, Dull = 1, Stun = 1; bool bWall = false; TArray<int32> Moves; };
struct FEmSpawn { FName Type; float X = 0, Z = 0, Yaw = 0; bool bStill = false, bSleep = false; FEmSoft Soft; };
struct FEmWeapon { FString Name, Model; float Dmg = 50, Stam = 1, Poise = 1, Str = .5f, Fai = .1f; };
struct FEmWayside { FString Name, Text; FVector P; };
struct FEmBoss { FEmSpawn At; float X0 = 0, X1 = 0, Z0 = 0, Z1 = 0; TArray<FName> Drop; };
struct FEmGrip { FTransform R, L; };
struct FEmDiff { float Dmg = .85f, Tel = 1, Parry = .27f, Gap = .55f, Cd = 1.2f; int32 Att = 1; };

struct FEmData
{
	TMap<FName, FEmChar> Chars; TMap<FName, FEmDef> Defs; TMap<FName, FEmMove> Sword; TArray<FEmSpawn> Spawns; TMap<FName, FEmWeapon> Weapons; TArray<FEmWayside> Wayside; TMap<FName, FVector> Shrines; TMap<FName, FString> ShrineNames; TMap<FString, float> Hold, Lag; TMap<FName, FEmBoss> Bosses; TMap<FName, FString> Items; FEmDiff Diff; FEmGrip Grip;
	static const FEmData& Get();
	static float WeaponLen(const FString& Model);
};

// browser space (metres, Y up) -> Unreal (centimetres, Z up)
inline FVector EmAt(double X, double Y, double Z) { return FVector(X * 100, Z * 100, Y * 100); }
inline FVector EmDir(float Yaw) { return FVector(FMath::Sin(Yaw), FMath::Cos(Yaw), 0); }
inline float EmYawOf(const FVector& D) { return FMath::Atan2(D.X, D.Y); }
inline float EmWrap(float A) { return FMath::UnwindRadians(A); }
inline float EmDamp(float K, float Dt) { return 1.f - FMath::Exp(-K * Dt); }
