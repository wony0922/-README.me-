#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "OreDealDeckInfoWidget.generated.h"

class UCanvasPanel;
class UImage;
class UTextBlock;
class UTexture2D;

/**
 * AI glasses panel (Tab): what is left in the draw deck and what has been discarded/sold, per
 * resource, drawn as card pictures with counts. Reads the broker's replicated public counts.
 */
UCLASS()
class TEAMPROJECT_API UOreDealDeckInfoWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	void SetOpen(bool bOpen);
	bool IsOpen() const { return bIsOpen; }
	void Refresh();

private:
	struct FRow
	{
		TArray<TObjectPtr<UImage>> Cards;
		TArray<TObjectPtr<UTextBlock>> Counts;
		TObjectPtr<UTextBlock> Title;
	};

	UPROPERTY(Transient) TObjectPtr<UCanvasPanel> RootCanvas;
	UPROPERTY(Transient) TArray<TObjectPtr<UTexture2D>> CardTextures;
	UPROPERTY(Transient) TArray<TObjectPtr<UImage>> AllCards;
	UPROPERTY(Transient) TArray<TObjectPtr<UTextBlock>> AllTexts;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> FooterText;
	FRow DeckRow;
	FRow DiscardRow;
	bool bIsOpen = false;
	float RefreshElapsed = 0.0f;

	void BuildRoot();
	void BuildRow(FRow& Row, float Top);
	void ApplyRow(FRow& Row, const TArray<int32>& Counts, const TCHAR* Label);
};
