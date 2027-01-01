#include "EmberData.h"
#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

using FObj = TSharedPtr<FJsonObject>; using FArr = TArray<TSharedPtr<FJsonValue>>;
static FObj Load(const TCHAR* Name)
{
	FString S; const FString F = FPaths::ProjectContentDir() / TEXT("Emberfall/Data") / Name; FObj O;
	if (!FFileHelper::LoadFileToString(S, *F) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(S), O)) UE_LOG(LogTemp, Fatal, TEXT("EMBER cannot read %s"), *F);
	return O;
}
static float Num(const FObj& O, const TCHAR* K, float D = 0) { double V; if (O->TryGetNumberField(K, V)) return V; bool B; return O->TryGetBoolField(K, B) ? (B ? 1.f : 0.f) : D; }
static FString Str(const FObj& O, const TCHAR* K, const FString& D = FString()) { FString V; return O->TryGetStringField(K, V) ? V : D; }
static const FArr* Arr(const FObj& O, const TCHAR* K) { const FArr* A = nullptr; return O->TryGetArrayField(K, A) ? A : nullptr; }
static FObj Sub(const FObj& O, const TCHAR* K) { const FObj* S = nullptr; return O->TryGetObjectField(K, S) ? *S : nullptr; }
static FName Nm(const FString& S) { return S.IsEmpty() ? NAME_None : FName(*S); }

static FEmMove ReadMove(const FObj& O, int32 I, FName Id)
{
	FEmMove M; M.Index = I; M.Id = Id; M.Clip = Nm(Str(O, TEXT("clip"))); M.Rec = Nm(Str(O, TEXT("rec"))); M.Next = Nm(Str(O, TEXT("next"))); M.Snd = Str(O, TEXT("snd"), M.Snd);
	if (auto* W = Arr(O, TEXT("win"))) for (auto& V : *W) { auto& A = V->AsArray(); M.Win.Add(FVector2D(A[0]->AsNumber(), A[1]->AsNumber())); }
	if (auto* W = Arr(O, TEXT("ev"))) for (auto& V : *W) { auto& A = V->AsArray(); FEmEvent E; E.T = A[0]->AsNumber(); E.What = FName(*A[1]->AsString()); E.R = A.Num() > 2 ? A[2]->AsNumber() : 0; M.Ev.Add(E); }
	M.Can = Num(O, TEXT("can"), 1); M.Stam = Num(O, TEXT("stam")); M.M = Num(O, TEXT("m"), 1); M.P = Num(O, TEXT("p"), 20); M.Sp = Num(O, TEXT("sp"), 1); M.Wu = Num(O, TEXT("wu")); M.W = Num(O, TEXT("w")); M.Tr = Num(O, TEXT("tr")); M.Far = Num(O, TEXT("far"), 1.25f); M.Rest = Num(O, TEXT("rest")); M.Cd = Num(O, TEXT("cd")); M.Near = Num(O, TEXT("near")); M.Ph = FMath::Max(1, int32(Num(O, TEXT("ph"), 1)));
	M.From = Num(O, TEXT("from")); M.Off = Num(O, TEXT("off")); M.End = Num(O, TEXT("end")); M.Go = Num(O, TEXT("go")); M.bSure = Num(O, TEXT("sure")) > 0; M.bLow = Num(O, TEXT("low")) > 0; M.bSlam = Num(O, TEXT("slam")) > 0; M.bCrit = Num(O, TEXT("crit")) > 0; M.bKnock = Num(O, TEXT("knock")) > 0;
	auto Ln = [&](const TCHAR* K) { if (auto* A = Arr(O, K)) { M.Ln.bOn = true; M.Ln.T0 = (*A)[0]->AsNumber(); M.Ln.T1 = (*A)[1]->AsNumber(); M.Ln.M = (*A)[2]->AsNumber(); } }; Ln(TEXT("ln")); Ln(TEXT("lunge"));
	if (auto* A = Arr(O, TEXT("r"))) M.R = FVector2D((*A)[0]->AsNumber(), (*A)[1]->AsNumber());
	if (auto* A = Arr(O, TEXT("arc"))) { M.bArc = true; M.Arc = FVector2D((*A)[0]->AsNumber(), (*A)[1]->AsNumber()); }
	if (auto* A = Arr(O, TEXT("chain"))) { M.ChainT = (*A)[0]->AsNumber(); M.ChainI = (*A)[1]->AsNumber(); }
	if (auto* A = Arr(O, TEXT("run"))) { M.bRun = true; M.RunV = (*A)[0]->AsNumber(); M.RunMost = (*A)[1]->AsNumber(); M.RunR = (*A)[2]->AsNumber(); M.RunClip = FName(*(*A)[3]->AsString()); }
	M.K = Nm(Str(O, TEXT("k"))); if (Id.IsNone()) M.Id = Nm(Str(O, TEXT("id"), M.K.IsNone() ? FString() : M.K.ToString())); M.Part = Nm(Str(O, TEXT("at"))); M.Len = Num(O, TEXT("len")); M.Sweep = Num(O, TEXT("sweep")); M.Hr = Num(O, TEXT("hr"), .5f); M.Wing = Num(O, TEXT("wing")); M.Turn = Num(O, TEXT("turn")); if (auto* A = Arr(O, TEXT("cue"))) for (auto& V : *A) M.Cue.Add(V->AsNumber()); if (auto* A = Arr(O, TEXT("fire"))) M.Fire = FVector2D((*A)[0]->AsNumber(), (*A)[1]->AsNumber()); if (auto* A = Arr(O, TEXT("a"))) M.A = FVector2D((*A)[0]->AsNumber(), (*A)[1]->AsNumber());
	return M;
}

static FEmDef ReadDef(const FString& Key, const FObj& O)
{
	FEmDef D; D.Type = FName(*Key); D.Char = Nm(Str(O, TEXT("char"))); D.Name = Str(O, TEXT("name")); D.HitSnd = Str(O, TEXT("hitSnd")); D.Voice = Str(O, TEXT("voice")); D.DeathSnd = Str(O, TEXT("deathSnd")); D.Step = Str(O, TEXT("step"));
	D.Hp = Num(O, TEXT("hp")); D.Dmg = Num(O, TEXT("dmg")); D.Poise = Num(O, TEXT("poise")); D.Souls = Num(O, TEXT("souls")); D.Sight = Num(O, TEXT("sight")); D.Radius = Num(O, TEXT("radius"), .36f); D.Guard = Num(O, TEXT("guard")); D.Scale = Num(O, TEXT("scale"), 1); D.Edge = Num(O, TEXT("edge"), Num(O, TEXT("hitR"), .08f));
	if (auto S = Sub(O, TEXT("spd"))) { D.Walk = Num(S, TEXT("walk")); D.Run = Num(S, TEXT("run")); }
	if (auto S = Sub(O, TEXT("loco"))) for (auto& P : S->Values) D.Loco.Add(FName(*FString(P.Key)), FName(*P.Value->AsString()));
	if (auto S = Sub(O, TEXT("nom"))) for (auto& P : S->Values) D.Nom.Add(FName(*FString(P.Key)), P.Value->AsNumber());
	if (auto* A = Arr(O, TEXT("weapon"))) for (auto& V : *A) D.Weapon.Add(V->AsString());
	if (auto* A = Arr(O, TEXT("cd"))) D.Cd = FVector2D((*A)[0]->AsNumber(), (*A)[1]->AsNumber());
	D.bBone = Num(O, TEXT("bone")) > 0; D.bMetal = Num(O, TEXT("metal")) > 0; D.bStrafe = Num(O, TEXT("strafe")) > 0; D.bElite = Num(O, TEXT("elite")) > 0; D.bStepHeavy = Num(O, TEXT("stepHeavy")) > 0;
	D.bBoss = O->HasField(TEXT("boss")); D.bNative = Num(O, TEXT("native")) > 0; D.bStoop = Num(O, TEXT("stoop")) > 0; D.AnimRate = Num(O, TEXT("animRate"), 1); D.Reel = Num(O, TEXT("reel")); D.Aim = Num(O, TEXT("aim"), .24f); D.WScale = Num(O, TEXT("wScale"), 1); if (auto* A = Arr(O, TEXT("phases"))) for (auto& V : *A) D.Phases.Add(V->AsNumber()); if (D.bBoss) { D.bElite = true; if (!O->HasField(TEXT("edge"))) D.Edge = .2f; }
	D.Ranged = Num(O, TEXT("ranged")); if (auto* A = Arr(O, TEXT("tint"))) if (A->Num() > 2) D.Tint = FLinearColor((*A)[0]->AsNumber(), (*A)[1]->AsNumber(), (*A)[2]->AsNumber());
	if (auto* A = Arr(O, TEXT("moves"))) for (int32 I = 0; I < A->Num(); I++) D.Moves.Add(ReadMove((*A)[I]->AsObject(), I, NAME_None));
	D.bDrake = Num(O, TEXT("drake")) > 0; D.bFire = Num(O, TEXT("fire")) > 0; D.bGlass = Num(O, TEXT("glass")) > 0; D.bKneels = Num(O, TEXT("kneels")) > 0; D.Glow = Num(O, TEXT("glow")); D.Volt = Num(O, TEXT("volt")); if (auto S = Sub(O, TEXT("dip"))) { D.bDip = true; D.Dip = ReadMove(S, 99, NAME_None); }
	return D;
}

static void ReadChars(FEmData& R, const FObj& O)
{
	for (auto& P : O->Values) { FEmChar C; auto Ch = P.Value->AsObject(); C.Height = Num(Ch, TEXT("height"), 1.8f); for (auto& Q : Sub(Ch, TEXT("clips"))->Values) { FEmClip K; auto S = Q.Value->AsObject(); K.D = Num(S, TEXT("d"), 1); K.bLoop = Num(S, TEXT("loop")) > 0; K.Src = Str(S, TEXT("src")); if (auto* A = Arr(S, TEXT("x"))) for (auto& V : *A) K.X.Add(V->AsNumber()); if (auto* A = Arr(S, TEXT("z"))) for (auto& V : *A) K.Z.Add(V->AsNumber()); C.Clips.Add(FName(*FString(Q.Key)), K); } R.Chars.Add(FName(*FString(P.Key)), C); }
}
static void ReadSpawns(FEmData& R, const FArr& A)
{
	for (auto& V : A)
	{
		auto& S = V->AsArray(); FEmSpawn P; P.Type = FName(*S[0]->AsString()); P.X = S[1]->AsNumber(); P.Z = S[2]->AsNumber(); P.Yaw = S[3]->AsNumber();
		if (S.Num() > 4) { auto O = S[4]->AsObject(); P.bStill = Num(O, TEXT("still")) > 0; P.bSleep = Num(O, TEXT("sleep")) > 0; if (auto F = Sub(O, TEXT("soft"))) { auto& Q = P.Soft; Q.bOn = true; Q.Tel = Num(F, TEXT("tel"), 1); Q.Dmg = Num(F, TEXT("dmg"), 1); Q.Cd = Num(F, TEXT("cd"), 1); Q.Parry = Num(F, TEXT("parry"), 1); Q.Sight = Num(F, TEXT("sight"), 1); Q.Dull = Num(F, TEXT("dull"), 1); Q.Stun = Num(F, TEXT("stun"), 1); Q.bWall = Num(F, TEXT("wall")) > 0; if (auto* M = Arr(F, TEXT("moves"))) for (auto& K : *M) Q.Moves.Add(K->AsNumber()); } }
		R.Spawns.Add(P);
	}
}

const FEmData& FEmData::Get()
{
	static FEmData R; static bool bDone = false; if (bDone) return R; bDone = true;
	auto G = Load(TEXT("game.json")); ReadChars(R, Load(TEXT("chars.json")));
	for (auto& P : Sub(G, TEXT("ENEMIES"))->Values) R.Defs.Add(FName(*FString(P.Key)), ReadDef(FString(P.Key), P.Value->AsObject()));
	for (auto& P : Sub(Sub(G, TEXT("MOVES")), TEXT("sword"))->Values) R.Sword.Add(FName(*FString(P.Key)), ReadMove(P.Value->AsObject(), 0, FName(*FString(P.Key))));
	for (auto& P : Sub(Sub(G, TEXT("MOVES")), TEXT("heavy"))->Values) R.Heavy.Add(FName(*FString(P.Key)), ReadMove(P.Value->AsObject(), 0, FName(*FString(P.Key))));
	ReadSpawns(R, *Arr(G, TEXT("SPAWNS")));
	for (auto& P : Sub(G, TEXT("TALISMANS"))->Values) { const FObj* O; if (!P.Value->TryGetObject(O)) continue; FEmTalisman T; T.Name = Str(*O, TEXT("name")); T.Desc = Str(*O, TEXT("desc")); for (auto& Q : (*O)->Values) { double V; if (Q.Value->TryGetNumber(V)) T.K.Add(FName(*FString(Q.Key)), V); } R.Talismans.Add(FName(*FString(P.Key)), T); }
	for (auto& V : *Arr(G, TEXT("SHOP"))) { auto O = V->AsObject(); R.Shop.Add({ Str(O, TEXT("id")), Str(O, TEXT("name")), int32(Num(O, TEXT("price"))), int32(Num(O, TEXT("stock"))) }); }
	for (auto& V : *Arr(G, TEXT("CHESTS"))) { auto O = V->AsObject(); FEmGift Q; Q.Souls = Num(O, TEXT("souls")); if (auto* A = Arr(O, TEXT("give"))) { Q.Kind = FName(*(*A)[0]->AsString()); double N; if ((*A)[1]->Type == EJson::Number && (*A)[1]->TryGetNumber(N)) Q.N = N; else Q.Id = FName(*(*A)[1]->AsString()); } R.Gifts.Add(Q); }
	for (auto& P : Sub(G, TEXT("QUESTS"))->Values) { auto O = P.Value->AsObject(); FEmQuest Q; Q.Name = Str(O, TEXT("name")); for (auto& V : *Arr(O, TEXT("steps"))) Q.Steps.Add(V->AsString()); R.Quests.Add(FName(*FString(P.Key)), Q); }
	for (auto& P : Sub(G, TEXT("DIALOG"))->Values) { auto O = P.Value->AsObject(); FEmVoice W; W.Name = Str(O, TEXT("name")); for (auto& Q : O->Values) { const FArr* A; if (!Q.Value->TryGetArray(A)) continue; TArray<FString> L; for (auto& V : *A) L.Add(V->AsString()); W.L.Add(FName(*FString(Q.Key)), L); } R.Voices.Add(FName(*FString(P.Key)), W); }
	for (auto& V : *Arr(G, TEXT("AREAS"))) { auto O = V->AsObject(); FEmArea A; A.Id = FName(*Str(O, TEXT("id"))); A.Name = Str(O, TEXT("name")); A.Mus = FName(*Str(O, TEXT("mus"))); if (auto S = Sub(O, TEXT("amb"))) for (auto& Q : S->Values) A.Amb.Add(FName(*FString(Q.Key)), Q.Value->AsNumber()); R.Areas.Add(A.Id, A); }
	for (auto& P : Sub(G, TEXT("WEAPONS"))->Values) { auto O = P.Value->AsObject(); FEmWeapon W; W.Name = Str(O, TEXT("name")); W.Model = Str(O, TEXT("model")); W.Desc = Str(O, TEXT("desc")); W.bHeavy = Str(O, TEXT("cls")) == TEXT("heavy"); W.bEmber = Num(O, TEXT("ember")) > 0; W.Dmg = Num(O, TEXT("dmg")); W.Stam = Num(O, TEXT("stam"), 1); W.Poise = Num(O, TEXT("poise"), 1); if (auto S = Sub(O, TEXT("scale"))) { W.Str = Num(S, TEXT("str")); W.Fai = Num(S, TEXT("fai")); } R.Weapons.Add(FName(*FString(P.Key)), W); }
	for (auto& V : *Arr(G, TEXT("TIPS"))) R.Tips.Add(V->AsString().Replace(TEXT("<b>"), TEXT("")).Replace(TEXT("</b>"), TEXT("")));
	for (auto& V : *Arr(G, TEXT("WAYSIDE"))) { auto O = V->AsObject(); FEmWayside W; W.Name = Str(O, TEXT("n")); W.Text = Str(O, TEXT("t")); W.P = EmAt(Num(O, TEXT("x")), Num(O, TEXT("y")), Num(O, TEXT("z"))); R.Wayside.Add(W); }
	for (auto& P : Sub(G, TEXT("HOLD"))->Values) R.Hold.Add(FString(P.Key), P.Value->AsNumber());
	for (auto& P : Sub(G, TEXT("LAG"))->Values) R.Lag.Add(FString(P.Key), P.Value->AsNumber());
	for (auto& P : Sub(G, TEXT("DIFF"))->Values) { auto D = P.Value->AsObject(); FEmDiff Q; Q.Name = Str(D, TEXT("name")); Q.Dmg = Num(D, TEXT("dmg"), Q.Dmg); Q.Tel = Num(D, TEXT("tel"), Q.Tel); Q.Parry = Num(D, TEXT("parry"), Q.Parry); Q.Gap = Num(D, TEXT("gap"), Q.Gap); Q.Cd = Num(D, TEXT("cd"), Q.Cd); Q.Att = Num(D, TEXT("att"), Q.Att); Q.Desc = Str(D, TEXT("desc")); Q.Drink = Num(D, TEXT("drink")); Q.Guard = Num(D, TEXT("guard")); Q.Combo = Num(D, TEXT("combo")); Q.Delay = Num(D, TEXT("delay")); Q.Catch = Num(D, TEXT("catch")); Q.Boss = Num(D, TEXT("boss"), 1); Q.Early = Num(D, TEXT("early"), 1); R.Diffs.Add(FName(*FString(P.Key)), Q); } R.Diff = R.Diffs.FindChecked("normal");
	for (auto& P : Sub(G, TEXT("BOSSES"))->Values) { auto O = P.Value->AsObject(); auto* A = Arr(O, TEXT("at")); auto* R4 = Arr(O, TEXT("arena")); if (!A || !R4) continue; FEmBoss B; B.At.Type = FName(*FString(P.Key)); B.At.X = (*A)[0]->AsNumber(); B.At.Z = (*A)[1]->AsNumber(); B.At.Yaw = (*A)[2]->AsNumber(); B.At.bStill = true; B.Area = FName(*Str(O, TEXT("area"))); B.Mus = FName(*Str(O, TEXT("mus"))); B.X0 = (*R4)[0]->AsNumber(); B.X1 = (*R4)[1]->AsNumber(); B.Z0 = (*R4)[2]->AsNumber(); B.Z1 = (*R4)[3]->AsNumber(); if (auto* L = Arr(O, TEXT("drop"))) for (auto& V : *L) B.Drop.Add(FName(*V->AsString())); R.Bosses.Add(B.At.Type, B); }
	for (auto& P : Sub(G, TEXT("ITEMS"))->Values) { R.Items.Add(FName(*FString(P.Key)), Str(P.Value->AsObject(), TEXT("name"))); R.ItemText.Add(FName(*FString(P.Key)), Str(P.Value->AsObject(), TEXT("desc"))); }
	for (auto& P : Sub(G, TEXT("SHRINES"))->Values) { R.ShrineNames.Add(FName(*FString(P.Key)), P.Value->AsString()); R.ShrineOrder.Add(FName(*FString(P.Key))); }
	auto L = Load(TEXT("places.json")); for (auto& P : Sub(L, TEXT("shrines"))->Values) { auto& A = P.Value->AsArray(); R.Shrines.Add(FName(*FString(P.Key)), EmAt(A[0]->AsNumber(), A[1]->AsNumber(), A[2]->AsNumber())); }
	for (auto& V : *Arr(L, TEXT("chests"))) { auto& A = V->AsArray(); R.ChestAt.Add(FVector4(EmAt(A[0]->AsNumber(), A[1]->AsNumber(), A[2]->AsNumber()), A[3]->AsNumber())); }
	// what only the Unreal version has (the stone golem from Fab)
	auto E = Load(TEXT("extra.json")); ReadChars(R, Sub(E, TEXT("chars"))); for (auto& P : Sub(E, TEXT("enemies"))->Values) R.Defs.Add(FName(*FString(P.Key)), ReadDef(FString(P.Key), P.Value->AsObject())); ReadSpawns(R, *Arr(E, TEXT("spawns"))); for (auto& P : Sub(E, TEXT("hold"))->Values) R.Hold.Add(FString(P.Key), P.Value->AsNumber());
	if (FPaths::FileExists(FPaths::ProjectContentDir() / TEXT("Emberfall/Data/moth.json"))) { auto M = Load(TEXT("moth.json")); ReadChars(R, Sub(M, TEXT("chars"))); for (auto& P : Sub(M, TEXT("enemies"))->Values) R.Defs.Add(FName(*FString(P.Key)), ReadDef(FString(P.Key), P.Value->AsObject())); } // the trial of the moth, see tools/moth.py
	{ auto M = Load(TEXT("walk.json")); for (const TCHAR* K : { TEXT("gate_w"), TEXT("under"), TEXT("woken") }) { R.ShrineNames.Add(K, Str(Sub(M, TEXT("NAMES")), K)); R.ShrineOrder.Add(K); } for (auto& P : Sub(M, TEXT("enemies"))->Values) R.Defs.Add(FName(*FString(P.Key)), ReadDef(FString(P.Key), P.Value->AsObject())); for (auto& V : *Arr(M, TEXT("areas"))) { auto O = V->AsObject(); FEmArea A; A.Id = FName(*Str(O, TEXT("id"))); A.Name = Str(O, TEXT("name")); A.Mus = FName(*Str(O, TEXT("mus"))); if (auto S = Sub(O, TEXT("amb"))) for (auto& Q : S->Values) A.Amb.Add(FName(*FString(Q.Key)), Q.Value->AsNumber()); R.Areas.Add(A.Id, A); } } // the walking abbey, see tools/walk.py
	auto Gr = Load(TEXT("grip.json")); auto One = [&](const TCHAR* K) { auto O = Sub(Gr, K); auto& P = *Arr(O, TEXT("p")); auto& Q = *Arr(O, TEXT("q")); return FTransform(FQuat(Q[0]->AsNumber(), Q[1]->AsNumber(), Q[2]->AsNumber(), Q[3]->AsNumber()).GetNormalized(), FVector(P[0]->AsNumber(), P[1]->AsNumber(), P[2]->AsNumber())); }; R.Grip.R = One(TEXT("R")); R.Grip.L = One(TEXT("L"));
	return R;
}
float FEmData::WeaponLen(const FString& M)
{
	static const TMap<FString, float> L = { {TEXT("estoc"), 1.02f}, {TEXT("hammer"), .8f}, {TEXT("mace"), .68f}, {TEXT("lordblade"), .95f}, {TEXT("bastard"), 1.18f}, {TEXT("shortsword"), .72f}, {TEXT("maul"), 1.15f}, {TEXT("falchion"), .72f}, {TEXT("rustsword"), .88f}, {TEXT("spear"), 1.75f}, {TEXT("claw"), .28f}, {TEXT("wrench"), .72f}, {TEXT("signallamp"), .68f}, {TEXT("dollarm"), .68f}, {TEXT("harpoon"), 1.75f}, {TEXT("anchor"), 1.15f}, {TEXT("piston"), 1.15f}, {TEXT("baton"), 1.18f}, {TEXT("golemhammer"), .55f}, {TEXT("stelaesword"), 3.62f}, {TEXT("odranmaul"), 1.3f}, {TEXT("obsidian"), .97f}, {TEXT("hotmaul"), 1.3f}, {TEXT("fang"), 1.2f}, {TEXT("troll"), 1.4f} };
	const float* P = L.Find(M); return P ? *P : 1.f;
}
