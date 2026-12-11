#pragma once
#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "RogueFatalDamageReceiver.generated.h"

UINTERFACE(MinimalAPI)
class URogueFatalDamageReceiver : public UInterface { GENERATED_BODY() };
/** 在权威死亡标签施加之前请求最后一次反应；成功者必须立即恢复正生命。 */
class AI_API IRogueFatalDamageReceiver
{
    GENERATED_BODY()
public:
    virtual bool TryPreventFatalDamage()=0;
};
