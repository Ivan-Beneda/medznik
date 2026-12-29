#pragma once
#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "SurveyPressCommandlet.generated.h"

UCLASS()
class USurveyPressCommandlet : public UCommandlet
{
    GENERATED_BODY()
public:
    USurveyPressCommandlet();
    virtual int32 Main(const FString& Params) override;
};
