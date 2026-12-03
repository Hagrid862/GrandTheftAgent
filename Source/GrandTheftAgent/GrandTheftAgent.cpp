#include "Modules/ModuleManager.h"
#include "PortText.h"

class FGrandTheftAgentModule : public FDefaultGameModuleImpl
{
public:
    void StartupModule() override
    {
        PortText::Register();
    }
};

IMPLEMENT_PRIMARY_GAME_MODULE(FGrandTheftAgentModule, GrandTheftAgent, "GrandTheftAgent");
