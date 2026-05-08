#pragma once

#include "Modules/ModuleManager.h"

class FNeonUIModule : public IModuleInterface
{
public:
    virtual void StartupModule() override {}
    virtual void ShutdownModule() override {}
};