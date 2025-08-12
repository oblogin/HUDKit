#include "HUDKitSubsystem.h"
#include "HUDKitSettings.h"
#include "HUDLink/HUDLinkWidget.h"

void UHUDKitSubsystem::LinkWidget(TSubclassOf<UUserWidget> WidgetClass, AActor* TargetActor, UUserWidget*& Widget, const float HeightOffset, bool AttachToActor, const bool IsInteractive, const bool StayInScreen)
{
	if (!IsValid(HUDLinkWidget))
	{
		HUDLinkWidget = CreateWidget<UHUDLinkWidget>(GetWorld(), GetDefaultSettings()->HUDLinkClass);
		HUDLinkWidget->AddToViewport(GetDefaultSettings()->HUDLinkZOrder);
	}

	HUDLinkWidget->DisplayWidgetOverActor(WidgetClass, TargetActor, Widget, HeightOffset, AttachToActor, IsInteractive, StayInScreen);
}

void UHUDKitSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
}

void UHUDKitSubsystem::Deinitialize()
{
	Super::Deinitialize();
}

bool UHUDKitSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	if (IsRunningDedicatedServer())
	{
		return false;
	}
	return true;
}

const UHUDKitSettings* UHUDKitSubsystem::GetDefaultSettings()
{
	return GetDefault<UHUDKitSettings>();
}
