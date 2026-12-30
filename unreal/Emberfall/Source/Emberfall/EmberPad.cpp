#include "EmberPad.h"
#include "Features/IModularFeatures.h"
#include "GenericPlatform/GenericApplicationMessageHandler.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "HAL/PlatformApplicationMisc.h"
#include "HAL/Runnable.h"
#include "HAL/RunnableThread.h"
#include "IInputDevice.h"
#include "IInputDeviceModule.h"
#include "Misc/CommandLine.h"

static TAtomic<bool> GSony{ false };
static int32 Asked() { static const int32 N = [] { int32 V = -1; FParse::Value(FCommandLine::Get(), TEXT("EmSony="), V); return V; }(); return N; } // -EmSony=0/1: whose pictures, for checks
void EmPadSony(bool b) { GSony = b; } static int32 GWish = -1; void EmPadPictures(int32 Whose) { GWish = Whose; }
bool EmPadIsSony() { const int32 A = Asked() < 0 ? GWish : Asked(); return A < 0 ? bool(GSony) : A > 0; }
FString EmPadText(const FString& S, int32 Whose)
{
	static const TCHAR* N[] = { TEXT("A"), TEXT("B"), TEXT("X"), TEXT("Y"), TEXT("LB"), TEXT("RB"), TEXT("LT"), TEXT("RT"), TEXT("왼쪽 막대"), TEXT("오른쪽 막대"), TEXT("왼쪽 막대 누르기"), TEXT("오른쪽 막대 누르기"), TEXT("오른쪽 막대 튕기기"), TEXT("십자 왼쪽"), TEXT("십자 위"), TEXT("십자 오른쪽"), TEXT("십자 아래"), TEXT("메뉴 단추"), TEXT("지도 단추") }; // the order of EEmKey
	const TCHAR To = 0xE000 + ((Whose < 0 ? EmPadIsSony() : Whose > 0) ? 32 : 0); FString O; auto An = [&](int32 I) { return S.IsValidIndex(I) && S[I] < 128 && FChar::IsAlnum(S[I]); };
	for (int32 I = 0; I < S.Len();)
	{
		int32 Best = -1, Len = 0; for (int32 K = 0; K < UE_ARRAY_COUNT(N); K++) { const int32 L = FCString::Strlen(N[K]); if (L > Len && !FCString::Strncmp(*S + I, N[K], L) && (K > 7 || (!An(I - 1) && !An(I + L)))) { Best = K; Len = L; } }
		if (Best < 0) { O += S[I++]; continue; } I += Len; if (O.EndsWith(TEXT("[")) && S.IsValidIndex(I) && S[I] == ']') { O.LeftChopInline(1); I++; } O += TCHAR(To + Best);
	}
	return O;
}

#if PLATFORM_WINDOWS
#include "Windows/AllowWindowsPlatformTypes.h"
#include <hidsdi.h>
#include <setupapi.h>
#include "Windows/HideWindowsPlatformTypes.h"
#pragma comment(lib, "hid.lib")
#pragma comment(lib, "setupapi.lib")

struct FEmPadState { uint8 Axis[6] = { 128, 128, 128, 128, 0, 0 }; uint32 Mask = 0; }; // LX LY RX RY L2 R2
enum { BLeft = 1, BDown = 2, BRight = 4, BUp = 8, BL1 = 16, BR1 = 32, BL2 = 64, BR2 = 128, BBack = 256, BStart = 512, BL3 = 1024, BR3 = 2048, BDu = 4096, BDd = 8192, BDl = 16384, BDr = 32768 };

// looks for a pad, listens to it and hands on what the motors shall do; a pad may come and go at any time
class FEmPadReader : public FRunnable
{
public:
	FEmPadReader() { Thread = FRunnableThread::Create(this, TEXT("EmberPad"), 0, TPri_AboveNormal); }
	virtual ~FEmPadReader() { bStop = true; if (Thread) { Thread->Kill(true); delete Thread; } }
	virtual void Stop() override { bStop = true; }
	virtual uint32 Run() override
	{
		while (!bStop) { if (H == INVALID_HANDLE_VALUE) { if (!Find()) { for (int32 I = 0; I < 12 && !bStop; I++) FPlatformProcess::Sleep(.1f); continue; } } if (!Listen()) Close(); } Close(); return 0;
	}
	bool Take(FEmPadState& Out) { FScopeLock L(&Lock); Out = Now; Out.Mask |= Seen; Seen = 0; return bHere; } // a press shorter than a frame counts too
	void Shake(float Big, float Small) { Motor = uint32(FMath::Clamp(Big, 0.f, 1.f) * 255) << 8 | uint32(FMath::Clamp(Small, 0.f, 1.f) * 255); }
private:
	bool Find()
	{
		GUID G; HidD_GetHidGuid(&G); HDEVINFO D = SetupDiGetClassDevsW(&G, nullptr, nullptr, DIGCF_PRESENT | DIGCF_DEVICEINTERFACE); if (D == INVALID_HANDLE_VALUE) return false; SP_DEVICE_INTERFACE_DATA I; I.cbSize = sizeof(I);
		for (DWORD N = 0; H == INVALID_HANDLE_VALUE && SetupDiEnumDeviceInterfaces(D, nullptr, &G, N, &I); N++)
		{
			DWORD Need = 0; SetupDiGetDeviceInterfaceDetailW(D, &I, nullptr, 0, &Need, nullptr); if (Need < sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA_W)) continue; TArray<uint8> B; B.SetNumZeroed(Need); auto* P = reinterpret_cast<SP_DEVICE_INTERFACE_DETAIL_DATA_W*>(B.GetData()); P->cbSize = sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA_W); if (!SetupDiGetDeviceInterfaceDetailW(D, &I, P, Need, nullptr, nullptr)) continue;
			HANDLE Q = CreateFileW(P->DevicePath, 0, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr); if (Q == INVALID_HANDLE_VALUE) continue; HIDD_ATTRIBUTES A; A.Size = sizeof(A); const bool bA = HidD_GetAttributes(Q, &A) != 0; PHIDP_PREPARSED_DATA Pp = nullptr; HIDP_CAPS C; FMemory::Memzero(C); if (bA && A.VendorID == 0x54C && HidD_GetPreparsedData(Q, &Pp)) { HidP_GetCaps(Pp, &C); HidD_FreePreparsedData(Pp); } CloseHandle(Q);
			if (C.UsagePage != 1 || (C.Usage != 5 && C.Usage != 4)) continue; const bool bD5 = A.ProductID == 0xCE6 || A.ProductID == 0xDF2, bD4 = A.ProductID == 0x5C4 || A.ProductID == 0x9CC || A.ProductID == 0xBA0; if (!bD5 && !bD4) continue; { FString Only; if (FParse::Value(FCommandLine::Get(), TEXT("EmPadOnly="), Only) && Only != FString::Printf(TEXT("%x"), A.ProductID)) continue; }
			bWrite = true; H = CreateFileW(P->DevicePath, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, FILE_FLAG_OVERLAPPED, nullptr); if (H == INVALID_HANDLE_VALUE) { bWrite = false; H = CreateFileW(P->DevicePath, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, FILE_FLAG_OVERLAPPED, nullptr); } if (H == INVALID_HANDLE_VALUE) { UE_LOG(LogTemp, Warning, TEXT("EMBER pad %04x is held by another program (%d)"), A.ProductID, int32(GetLastError())); continue; }
			b5 = bD5; InN = C.InputReportByteLength; OutN = C.OutputReportByteLength; bAir = InN != 64; Told = 0; Quiet = 0;
			if (bAir) { uint8 F[64] = { uint8(b5 ? 5 : 2) }; HidD_GetFeature(H, F, b5 ? 41 : 37); } /* over the air it tells everything only after it has been asked */
			UE_LOG(LogTemp, Display, TEXT("EMBER pad found: %s %s"), b5 ? TEXT("DualSense") : TEXT("DualShock 4"), bAir ? TEXT("over the air") : TEXT("by wire"));
		}
		SetupDiDestroyDeviceInfoList(D); return H != INVALID_HANDLE_VALUE;
	}
	bool Listen()
	{
		uint8 B[1024]; OVERLAPPED O; FMemory::Memzero(O); O.hEvent = CreateEventW(nullptr, 1, 0, nullptr); DWORD N = 0; bool bOk = ReadFile(H, B, FMath::Min(InN, 1024), nullptr, &O) != 0 || GetLastError() == ERROR_IO_PENDING; bool bGot = false;
		if (bOk) { const DWORD W = WaitForSingleObject(O.hEvent, 60); if (W == WAIT_TIMEOUT) { CancelIoEx(H, &O); } bGot = GetOverlappedResult(H, &O, &N, 1) != 0; bOk = bGot || GetLastError() == ERROR_OPERATION_ABORTED; } CloseHandle(O.hEvent); if (!bOk) return false;
		if (bGot && N > 9) Read(B, int32(N)); else { Quiet += .06f; if (Quiet > 3 && bHere) { FScopeLock L(&Lock); Now = FEmPadState(); } } Feel(); return true;
	}
	void Read(const uint8* B, int32 N)
	{
		const uint8* P = nullptr; bool bFull5 = false; if (B[0] == 0x01) { P = B + 1; bFull5 = b5 && !bAir; } else if (B[0] == 0x31 && b5 && N > 12) { P = B + 2; bFull5 = true; } else if (B[0] >= 0x11 && B[0] <= 0x19 && !b5 && N > 12) P = B + 3; if (!P) return; Quiet = 0;
		FEmPadState S; for (int32 I = 0; I < 4; I++) S.Axis[I] = P[I]; const uint8* K = P + (bFull5 ? 7 : 4); S.Axis[4] = bFull5 ? P[4] : P[7]; S.Axis[5] = bFull5 ? P[5] : P[8];
		static const uint32 Hat[] = { BDu, BDu | BDr, BDr, BDr | BDd, BDd, BDd | BDl, BDl, BDl | BDu }; uint32 M = (K[0] & 15) < 8 ? Hat[K[0] & 15] : 0; M |= uint32(K[0] >> 4) | uint32(K[1] & 3) << 4; if (S.Axis[4] > 38) M |= BL2; if (S.Axis[5] > 38) M |= BR2; if (K[1] & 16) M |= BBack; if (K[1] & 32) M |= BStart; if (K[1] & 64) M |= BL3; if (K[1] & 128) M |= BR3; if (K[2] & 2) M |= BBack; S.Mask = M; /* the big pad in the middle: like the small button beside it */
		FScopeLock L(&Lock); Now = S; Seen |= M; bHere = true;
	}
	static uint32 Crc(const uint8* B, int32 N) { uint32 C = ~0u; auto Eat = [&](uint8 V) { C ^= V; for (int32 I = 0; I < 8; I++) C = C >> 1 ^ (C & 1 ? 0xEDB88320u : 0); }; Eat(0xA2); for (int32 I = 0; I < N; I++) Eat(B[I]); return ~C; }
	void Feel()
	{
		const uint32 M = Motor; const double T = FPlatformTime::Seconds(); if (!bWrite || M == Told || T - ToldT < .012) return; const uint8 Big = uint8(M >> 8), Small = uint8(M); uint8 B[78] = {}; int32 N = 0;
		if (b5) { const int32 O = bAir ? 2 : 1; B[0] = bAir ? 0x31 : 2; if (bAir) B[1] = 2; B[O] = 3; B[O + 2] = Small; B[O + 3] = Big; N = bAir ? 78 : 48; } else if (bAir) { B[0] = 0x11; B[1] = 0xC0; B[3] = 1; B[6] = Small; B[7] = Big; N = 78; } else { B[0] = 5; B[1] = 1; B[4] = Small; B[5] = Big; N = 32; }
		if (bAir) { const uint32 C = Crc(B, 74); FMemory::Memcpy(B + 74, &C, 4); } uint8 Out[1024] = {}; FMemory::Memcpy(Out, B, N); OVERLAPPED O; FMemory::Memzero(O); O.hEvent = CreateEventW(nullptr, 1, 0, nullptr); if (WriteFile(H, Out, FMath::Clamp(OutN, N, 1024), nullptr, &O) || GetLastError() == ERROR_IO_PENDING) { DWORD W = 0; if (WaitForSingleObject(O.hEvent, 40) == WAIT_TIMEOUT) CancelIoEx(H, &O); GetOverlappedResult(H, &O, &W, 1); } CloseHandle(O.hEvent); Told = M; ToldT = T;
	}
	void Close() { if (H == INVALID_HANDLE_VALUE) return; if (Told) { Motor = 0; ToldT = 0; Feel(); } CloseHandle(H); H = INVALID_HANDLE_VALUE; UE_LOG(LogTemp, Display, TEXT("EMBER pad gone")); FScopeLock L(&Lock); Now = FEmPadState(); Seen = 0; bHere = false; }
	FRunnableThread* Thread = nullptr; TAtomic<bool> bStop{ false }; TAtomic<uint32> Motor{ 0 }; FCriticalSection Lock; FEmPadState Now; uint32 Seen = 0, Told = 0; double ToldT = 0; float Quiet = 0; bool bHere = false, b5 = false, bAir = false, bWrite = false; int32 InN = 64, OutN = 48; HANDLE H = INVALID_HANDLE_VALUE;
};

class FEmPadDevice : public IInputDevice
{
public:
	FEmPadDevice(const TSharedRef<FGenericApplicationMessageHandler>& M) : Msg(M), bAny(FParse::Param(FCommandLine::Get(), TEXT("EmPadAny"))) {}
	virtual void Tick(float) override {}
	virtual void SetMessageHandler(const TSharedRef<FGenericApplicationMessageHandler>& M) override { Msg = M; }
	virtual bool Exec(UWorld*, const TCHAR*, FOutputDevice&) override { return false; }
	virtual bool IsGamepadAttached() const override { return bOn; }
	virtual void SetChannelValue(int32, FForceFeedbackChannelType C, float V) override { if (C == FForceFeedbackChannelType::LEFT_LARGE) Ff.LeftLarge = V; else if (C == FForceFeedbackChannelType::LEFT_SMALL) Ff.LeftSmall = V; else if (C == FForceFeedbackChannelType::RIGHT_LARGE) Ff.RightLarge = V; else Ff.RightSmall = V; Feel(); }
	virtual void SetChannelValues(int32, const FForceFeedbackValues& V) override { Ff = V; Feel(); }
	virtual void SendControllerEvents() override
	{
		FEmPadState S; const bool bHere = R.Take(S); auto& Map = IPlatformInputDeviceMapper::Get(); if (!bHere && !bOn) return;
		if (bHere && !bOn) { if (!bId) { bId = true; Dev = Map.AllocateNewInputDeviceId(); } User = Map.GetPlatformUserForNewlyConnectedDevice(); if (!User.IsValid()) User = Map.GetPrimaryPlatformUser(); Map.Internal_MapInputDeviceToUser(Dev, User, EInputDeviceConnectionState::Connected); bOn = true; UE_LOG(LogTemp, Display, TEXT("EMBER pad speaks, user %d device %d"), User.GetInternalId(), Dev.GetId()); }
		if (bHere && !bAny && !FPlatformApplicationMisc::IsThisApplicationForeground()) S = FEmPadState(); // what is pressed for another window
		static const FGamepadKeyNames::Type An[] = { FGamepadKeyNames::LeftAnalogX, FGamepadKeyNames::LeftAnalogY, FGamepadKeyNames::RightAnalogX, FGamepadKeyNames::RightAnalogY, FGamepadKeyNames::LeftTriggerAnalog, FGamepadKeyNames::RightTriggerAnalog }; float V[6];
		for (int32 I = 0; I < 6; I++) { V[I] = I > 3 ? S.Axis[I] / 255.f : FMath::Clamp((int32(S.Axis[I]) - 128) / 127.f, -1.f, 1.f) * (I & 1 ? -1 : 1); if (V[I] != Was[I] || (I < 4 && FMath::Abs(V[I]) > .1f)) { Msg->OnControllerAnalog(An[I], User, Dev, V[I]); Was[I] = V[I]; } }
		uint32 M = S.Mask; for (int32 I = 0; I < 4; I++) { if (V[I] > .55f) M |= 1u << (16 + I * 2); if (V[I] < -.55f) M |= 1u << (17 + I * 2); }
		static const FGamepadKeyNames::Type Bn[] = { FGamepadKeyNames::FaceButtonLeft, FGamepadKeyNames::FaceButtonBottom, FGamepadKeyNames::FaceButtonRight, FGamepadKeyNames::FaceButtonTop, FGamepadKeyNames::LeftShoulder, FGamepadKeyNames::RightShoulder, FGamepadKeyNames::LeftTriggerThreshold, FGamepadKeyNames::RightTriggerThreshold, FGamepadKeyNames::SpecialLeft, FGamepadKeyNames::SpecialRight, FGamepadKeyNames::LeftThumb, FGamepadKeyNames::RightThumb, FGamepadKeyNames::DPadUp, FGamepadKeyNames::DPadDown, FGamepadKeyNames::DPadLeft, FGamepadKeyNames::DPadRight,
			FGamepadKeyNames::LeftStickRight, FGamepadKeyNames::LeftStickLeft, FGamepadKeyNames::LeftStickUp, FGamepadKeyNames::LeftStickDown, FGamepadKeyNames::RightStickRight, FGamepadKeyNames::RightStickLeft, FGamepadKeyNames::RightStickUp, FGamepadKeyNames::RightStickDown };
		if (M) GSony = true; for (int32 I = 0; I < 24; I++) if ((M ^ Held) >> I & 1) { if (M >> I & 1) Msg->OnControllerButtonPressed(Bn[I], User, Dev, false); else Msg->OnControllerButtonReleased(Bn[I], User, Dev, false); if (bAny) UE_LOG(LogTemp, Display, TEXT("EMBER pad %s %s"), *FName(Bn[I]).ToString(), M >> I & 1 ? TEXT("down") : TEXT("up")); } Held = M;
		if (!bHere) { bOn = false; GSony = false; Map.Internal_MapInputDeviceToUser(Dev, Map.GetUserForUnpairedInputDevices(), EInputDeviceConnectionState::Disconnected); }
	}
private:
	void Feel() { R.Shake(FMath::Max(Ff.LeftLarge, Ff.RightLarge), FMath::Max(Ff.LeftSmall, Ff.RightSmall)); }
	TSharedRef<FGenericApplicationMessageHandler> Msg; FEmPadReader R; FForceFeedbackValues Ff; FPlatformUserId User; FInputDeviceId Dev; bool bOn = false, bId = false, bAny = false; float Was[6] = {}; uint32 Held = 0;
};

class FEmPadMaker : public IInputDeviceModule { public: virtual TSharedPtr<IInputDevice> CreateInputDevice(const TSharedRef<FGenericApplicationMessageHandler>& M) override { return MakeShared<FEmPadDevice>(M); } };
static FEmPadMaker GMaker;
void EmPadStart() { if (!IsRunningCommandlet()) IModularFeatures::Get().RegisterModularFeature(IInputDeviceModule::GetModularFeatureName(), &GMaker); }
void EmPadStop() { IModularFeatures::Get().UnregisterModularFeature(IInputDeviceModule::GetModularFeatureName(), &GMaker); }
#else
void EmPadStart() {}
void EmPadStop() {}
#endif
