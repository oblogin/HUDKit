#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "HUDLinkWidget.generated.h"

class UCanvasPanelSlot;

USTRUCT()
struct FDisplayedWidgetInfo
{
	GENERATED_BODY()

	// Актор, над которым отображается виджет
	UPROPERTY()
	TWeakObjectPtr<AActor> TargetActor = nullptr;

	// Отображаемый виджет
	UPROPERTY()
	TObjectPtr<UUserWidget> DisplayedWidget = nullptr;

	// Фиксированное смещение по высоте над актором.
	UPROPERTY()
	float HeightOffset = 100.0f;

	// Флаг, указывающий, нужно ли прикреплять виджет к актеру
	UPROPERTY()
	bool bIsInteractive = false;

	// Флаг, указывающий, нужно ли оставаться в пределах экрана
	UPROPERTY()
	bool bStayInScreen = false;

	// Флаг, указывающий, нужно ли прикреплять виджет к актеру
	UPROPERTY()
	bool bAttachToActor = true;

	// Размер виджета
	UPROPERTY()
	FVector2D Size = FVector2D::ZeroVector;

	// Указатель на CanvasPanelSlot
	UPROPERTY()
	TObjectPtr<UCanvasPanelSlot> CanvasSlot = nullptr;

	FDisplayedWidgetInfo()
	{

	}

	FDisplayedWidgetInfo(AActor* InTargetActor, UUserWidget* InDisplayedWidget, const float InHeightOffset = 100.0f, const bool bInAttachToActor = true, const bool bInIsInteractive = false, const bool bInStayInScreen = false, UCanvasPanelSlot* InCanvasSlot = nullptr)
	{
		TargetActor = InTargetActor;
		DisplayedWidget = InDisplayedWidget;
		HeightOffset = InHeightOffset;
		bAttachToActor = bInAttachToActor;
		bIsInteractive = bInIsInteractive;
		bStayInScreen = bInStayInScreen;
		CanvasSlot = InCanvasSlot;
	}

	bool IsValid() const
	{
		return TargetActor.IsValid() && DisplayedWidget != nullptr && CanvasSlot != nullptr;
	}
};


UCLASS()
class HUDKIT_API UHUDLinkWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;

public:
	// Ссылка на CanvasPanel для добавления виджетов
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Overhead Widget", meta = (BindWidget))
	class UCanvasPanel* MainCanvas;

	// Отступ от края экрана для виджетов, прикрепленных к экрану.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Overhead Widget")
	float ScreenEdgeMargin = 20.0f;

	// Создает и отображает виджет заданного класса над указанным актором.
	// Возвращает true, если виджет был успешно создан и отображен, иначе false.
	// bStayInScreen - если true, виджет будет оставаться в пределах экрана, даже если актер за его пределами.
	UFUNCTION(BlueprintCallable, Category = "Overhead Widget")
	bool DisplayWidgetOverActor(TSubclassOf<UUserWidget> WidgetClass, AActor* TargetActor, UUserWidget*& OutCreatedWidget, const float InHeightOffset = 125.0f, bool bAttachToActor = true, bool bIsInteractive = false, bool bStayInScreen = false);

	// Удаляет виджет, отображаемый над указанным актором.
	UFUNCTION(BlueprintCallable, Category = "Overhead Widget")
	void RemoveWidgetForActor(AActor* TargetActor);

	// Удаляет все отображаемые виджеты.
	UFUNCTION(BlueprintCallable, Category = "Overhead Widget")
	void RemoveAllWidgets();

	// Скрывает виджет, отображаемый над указанным актором.
	UFUNCTION(BlueprintCallable, Category = "Overhead Widget")
	void HideWidgetForActor(AActor* TargetActor);

	// Скрывает все отображаемые виджеты.
	UFUNCTION(BlueprintCallable, Category = "Overhead Widget")
	void HideAllWidgets();

	// Показывает виджет, отображаемый над указанным актором.
	UFUNCTION(BlueprintCallable, Category = "Overhead Widget")
	void ShowWidgetForActor(AActor* TargetActor);

	// Показывает все скрытые виджеты.
	UFUNCTION(BlueprintCallable, Category = "Overhead Widget")
	void ShowAllWidgets();

protected:
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	// Массив со всеми активными виджетами
	UPROPERTY()
	TMap<TWeakObjectPtr<AActor>, FDisplayedWidgetInfo> ActiveWidgets;

	void UpdateWidgetPosition(const FDisplayedWidgetInfo& WidgetInfo);

	void SetWidgetInteractivity(UUserWidget* Widget, bool bIsInteractive);

	void UpdateWidgetPositionWithScreenBounds(const FDisplayedWidgetInfo& WidgetInfo);

	void SetupWidget(FDisplayedWidgetInfo& WidgetInfo);
	FVector2D CalculatePositionScaledByDPI(const FVector2D& Location) const;

	FVector2D ViewportSize = FVector2D::ZeroVector;
	float ViewportScale = 1.0f;
	FVector2D ViewportCenter = FVector2D::ZeroVector;

	bool IsWidgetOffScreen(const FDisplayedWidgetInfo& WidgetInfo, const FVector2D& ScreenPosition) const;
};
