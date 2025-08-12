#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "HUDKitSubsystem.generated.h"

class UHUDKitSettings;
class UHUDLinkWidget;

UCLASS()
class HUDKIT_API UHUDKitSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:

	UFUNCTION(BlueprintCallable, Category = "HUDKit|Link")
	void LinkWidget(TSubclassOf<UUserWidget> WidgetClass, AActor* TargetActor, UUserWidget*& Widget, const float HeightOffset = 0.0f, bool AttachToActor = true, const bool IsInteractive  = false, const bool StayInScreen = false);

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    
	virtual void Deinitialize() override;
    
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;

	static const UHUDKitSettings* GetDefaultSettings();

private:
	UPROPERTY()
	TObjectPtr<UHUDLinkWidget> HUDLinkWidget;
};
