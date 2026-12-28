#include "EmberPad.h"
#include "Modules/ModuleManager.h"

class FEmberfallModule : public FDefaultGameModuleImpl { public: virtual void StartupModule() override { EmPadStart(); } virtual void ShutdownModule() override { EmPadStop(); } };
IMPLEMENT_PRIMARY_GAME_MODULE(FEmberfallModule, Emberfall, "Emberfall");
