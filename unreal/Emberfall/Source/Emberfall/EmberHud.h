#pragma once
#include "GameFramework/HUD.h"
#include "EmberHud.generated.h"
UCLASS()
class EMBERFALL_API AEmHud : public AHUD { GENERATED_BODY() public: virtual void BeginPlay() override; virtual void EndPlay(const EEndPlayReason::Type R) override; private: TSharedPtr<class SWidget> W; };
