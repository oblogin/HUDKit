#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "HUDKitSettings.generated.h"

class UHUDLinkWidget;

UCLASS(config=HUDKit, defaultconfig, meta=(DisplayName="HUD Kit"))
class HUDKIT_API UHUDKitSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UPROPERTY(Config, EditAnywhere, Category = "General", meta = (DisplayName = "HUD Link Class"))
	TSubclassOf<UHUDLinkWidget> HUDLinkClass;
	
	UPROPERTY(Config, EditAnywhere, Category = "General", meta = (DisplayName = "HUD Link Z Order"))
	int32 HUDLinkZOrder;

	static TSubclassOf<UHUDLinkWidget> GetHUDLinkClass()
	{
		return GetDefault<UHUDKitSettings>()->HUDLinkClass;
	}
};
