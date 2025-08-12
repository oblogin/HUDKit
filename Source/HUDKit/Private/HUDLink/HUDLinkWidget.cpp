#include "HUDLink/HUDLinkWidget.h"

#include "Blueprint/WidgetLayoutLibrary.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Kismet/GameplayStatics.h"

void UHUDLinkWidget::NativeConstruct()
{
	Super::NativeConstruct();
}

bool UHUDLinkWidget::DisplayWidgetOverActor(TSubclassOf<UUserWidget> WidgetClass, AActor* TargetActor, UUserWidget*& OutCreatedWidget, const float InHeightOffset, bool bAttachToActor, const bool bIsInteractive, const bool bStayInScreen)
{
	// TODO: если актор умирает, нужно подписаться и удалять виджет
	if (!IsValid(GEngine) || !IsValid(GEngine->GameViewport))
	{
		UE_LOG(LogTemp, Warning, TEXT("UOverheadWidget::DisplayWidgetOverActor - Invalid GameViewport"));
		return false;
	}

	GEngine->GameViewport->GetViewportSize(ViewportSize);
	ViewportCenter = ViewportSize * 0.5f;
	ViewportScale = UWidgetLayoutLibrary::GetViewportScale(this);
	
	if (!IsValid(TargetActor) || !IsValid(WidgetClass))
	{
		UE_LOG(LogTemp, Warning, TEXT("UOverheadWidget::DisplayWidgetOverActor - Invalid TargetActor or WidgetClass"));
		return false;
	}

	// Проверяем, есть ли уже виджет для этого актора.
	if (ActiveWidgets.Contains(TargetActor))
	{
		UE_LOG(LogTemp, Warning, TEXT("UOverheadWidget::DisplayWidgetOverActor - Widget already exists for this actor"));
		return false;
	}

	if (!IsValid(MainCanvas))
	{
		UE_LOG(LogTemp, Error, TEXT("UOverheadWidget::DisplayWidgetOverActor - MainCanvas is not set up in the widget blueprint!"));
		return false;
	}

	// Создаем виджет.
	UUserWidget* NewWidget = CreateWidget<UUserWidget>(GetWorld(), WidgetClass);
	
	if (!IsValid(NewWidget))
	{
		UE_LOG(LogTemp, Warning, TEXT("UOverheadWidget::DisplayWidgetOverActor - Failed to create widget"));
		return false;
	}

	OutCreatedWidget = NewWidget;
	
	MainCanvas->AddChild(NewWidget);
	MainCanvas->ForceLayoutPrepass();
	
	FDisplayedWidgetInfo WidgetInfo(TargetActor, NewWidget, InHeightOffset, bAttachToActor, bIsInteractive, bStayInScreen);

	SetupWidget(WidgetInfo);
	SetWidgetInteractivity(NewWidget, bIsInteractive);
	UpdateWidgetPosition(WidgetInfo);

	ActiveWidgets.Add(TargetActor, WidgetInfo);

	return true;
}

void UHUDLinkWidget::RemoveWidgetForActor(AActor* TargetActor)
{
	if (ActiveWidgets.Contains(TargetActor))
	{
		FDisplayedWidgetInfo& WidgetInfo = ActiveWidgets[TargetActor];
		if (WidgetInfo.DisplayedWidget)
		{
			WidgetInfo.DisplayedWidget->RemoveFromParent();
		}
		ActiveWidgets.Remove(TargetActor);
	}
}

void UHUDLinkWidget::RemoveAllWidgets()
{
	for (auto& Pair : ActiveWidgets)
	{
		if (Pair.Value.DisplayedWidget)
		{
			Pair.Value.DisplayedWidget->RemoveFromParent();
		}
	}
	ActiveWidgets.Empty();
}

void UHUDLinkWidget::HideWidgetForActor(AActor* TargetActor)
{
	if (ActiveWidgets.Contains(TargetActor))
	{
		FDisplayedWidgetInfo& WidgetInfo = ActiveWidgets[TargetActor];
		if (WidgetInfo.DisplayedWidget && WidgetInfo.DisplayedWidget->IsVisible())
		{
			WidgetInfo.DisplayedWidget->SetVisibility(ESlateVisibility::Hidden);
		}
	}
}

void UHUDLinkWidget::HideAllWidgets()
{
	for (const auto& Pair : ActiveWidgets)
	{
		if (Pair.Value.DisplayedWidget && Pair.Value.DisplayedWidget->IsVisible())
		{
			Pair.Value.DisplayedWidget->SetVisibility(ESlateVisibility::Hidden);
		}
	}
}

void UHUDLinkWidget::ShowWidgetForActor(AActor* TargetActor)
{
	if (ActiveWidgets.Contains(TargetActor))
	{
		FDisplayedWidgetInfo& WidgetInfo = ActiveWidgets[TargetActor];
		if (WidgetInfo.DisplayedWidget && !WidgetInfo.DisplayedWidget->IsVisible())
		{
			WidgetInfo.DisplayedWidget->SetVisibility(ESlateVisibility::Visible);
		}
	}
}

void UHUDLinkWidget::ShowAllWidgets()
{
	for (auto& Pair : ActiveWidgets)
	{
		if (Pair.Value.DisplayedWidget && !Pair.Value.DisplayedWidget->IsVisible())
		{
			Pair.Value.DisplayedWidget->SetVisibility(ESlateVisibility::Visible);
		}
	}
}

void UHUDLinkWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	for (auto It = ActiveWidgets.CreateIterator(); It; ++It)
	{
		FDisplayedWidgetInfo& WidgetInfo = It.Value();

		if (WidgetInfo.IsValid())
		{
			// Обновляем позицию видимых виджетов.
			// Виджеты, прикрепленные к экрану, всегда обновляются и видимы.
			if (WidgetInfo.bAttachToActor && WidgetInfo.DisplayedWidget->IsVisible())
			{
				UpdateWidgetPosition(WidgetInfo);
			}

			// Если актор видим
			if (!WidgetInfo.TargetActor->IsActorBeingDestroyed() && WidgetInfo.TargetActor->WasRecentlyRendered())
			{
				// Делаем виджет видимым
				if (!WidgetInfo.DisplayedWidget->IsVisible())
				{
					WidgetInfo.DisplayedWidget->SetVisibility(ESlateVisibility::Visible);
				}
			}
			// Если актор не видим, скрываем виджет, если он не прикреплен к экрану
			else if (!WidgetInfo.bStayInScreen) // TODO: мы хотим скрывать виджет если например персонаж зашел в здание, но виджет должен оставаться на экране
			{
				// Скрываем виджет если он виден
				if (WidgetInfo.DisplayedWidget->IsVisible())
				{
					WidgetInfo.DisplayedWidget->SetVisibility(ESlateVisibility::Collapsed);
				}
			}
		}
		// Изменено на проверку валидности Get()
		else if (!IsValid(WidgetInfo.DisplayedWidget))
		{
			It.RemoveCurrent();
		}
	}
}

void UHUDLinkWidget::UpdateWidgetPosition(const FDisplayedWidgetInfo& WidgetInfo)
{
	if (!WidgetInfo.IsValid())
	{
		return;
	}

	const APlayerController* PlayerController = GetOwningPlayer();

	if (!IsValid(PlayerController))
	{
		return;
	}
	
	// Получаем позицию актора в мировом пространстве.
	FVector ActorLocation = WidgetInfo.TargetActor->GetActorLocation();

	// Добавляем смещение по высоте.
	ActorLocation.Z += WidgetInfo.HeightOffset;
	
	// Проецируем мировые координаты в экранные.
	FVector2D ScreenPosition;
	UGameplayStatics::ProjectWorldToScreen(PlayerController, ActorLocation, ScreenPosition);

	// Проверяем, выходит ли виджет за пределы экрана
	if (WidgetInfo.bStayInScreen && IsWidgetOffScreen(WidgetInfo, ScreenPosition))
	{
		// Ограничиваем позицию виджета, чтобы он не выходил за пределы экрана.
		ScreenPosition.X = FMath::Clamp(ScreenPosition.X, ScreenEdgeMargin + WidgetInfo.Size.X / 2, ViewportSize.X - ScreenEdgeMargin - WidgetInfo.Size.X / 2);
		ScreenPosition.Y = FMath::Clamp(ScreenPosition.Y, ScreenEdgeMargin + WidgetInfo.Size.Y / 2, ViewportSize.Y - ScreenEdgeMargin - WidgetInfo.Size.Y / 2);

		// Устанавливаем позицию виджета на CanvasPanel.
		WidgetInfo.CanvasSlot->SetPosition(CalculatePositionScaledByDPI(ScreenPosition));
	}
	else
	{
		// Устанавливаем позицию виджета на CanvasPanel.
		WidgetInfo.CanvasSlot->SetPosition(CalculatePositionScaledByDPI(ScreenPosition));
	}
}

void UHUDLinkWidget::SetWidgetInteractivity(UUserWidget* Widget, bool bIsInteractive)
{
	if (!IsValid(Widget))
	{
		return;
	}
	
	if (bIsInteractive)
	{
		Widget->SetVisibility(ESlateVisibility::Visible);
	}
	else
	{
		Widget->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
}

void UHUDLinkWidget::UpdateWidgetPositionWithScreenBounds(const FDisplayedWidgetInfo& WidgetInfo)
{
	
}

void UHUDLinkWidget::SetupWidget(FDisplayedWidgetInfo& WidgetInfo)
{
	// Получаем и сохраняем CanvasPanelSlot
	WidgetInfo.CanvasSlot = UWidgetLayoutLibrary::SlotAsCanvasSlot(WidgetInfo.DisplayedWidget);
	
	if (WidgetInfo.CanvasSlot)
	{
		WidgetInfo.CanvasSlot->SetAutoSize(true);
		WidgetInfo.CanvasSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		WidgetInfo.Size = WidgetInfo.DisplayedWidget->GetDesiredSize() * ViewportScale;
	}
}

FVector2D UHUDLinkWidget::CalculatePositionScaledByDPI(const FVector2D& Location) const
{
	FVector2D ScaledLocation = Location;
	ScaledLocation.X /= ViewportScale;
	ScaledLocation.Y /= ViewportScale;
	return ScaledLocation;
}

bool UHUDLinkWidget::IsWidgetOffScreen(const FDisplayedWidgetInfo& WidgetInfo, const FVector2D& ScreenPosition) const
{
	if (!WidgetInfo.IsValid())
	{
		return false;
	}
	
	if (ScreenPosition.X <= ScreenEdgeMargin + WidgetInfo.Size.X / 2)
	{
		return true;
	}

	if (ScreenPosition.X >= ViewportSize.X - ScreenEdgeMargin - WidgetInfo.Size.X / 2)
	{
		return true;
	}

	if (ScreenPosition.Y <= ScreenEdgeMargin + WidgetInfo.Size.Y / 2)
	{
		return true;
	}

	if (ScreenPosition.Y >= ViewportSize.Y - ScreenEdgeMargin - WidgetInfo.Size.Y / 2)
	{
		return true;
	}

	return false;
}