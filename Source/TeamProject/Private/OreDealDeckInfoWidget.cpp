#include "OreDealDeckInfoWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"
#include "OreDealAuctionBroker.h"

namespace
{
	const TCHAR* DeckInfoCardPaths[] = {
		TEXT("/Game/MaterialTraders/Cards/rock.rock"), TEXT("/Game/MaterialTraders/Cards/coal.coal"),
		TEXT("/Game/MaterialTraders/Cards/copper.copper"), TEXT("/Game/MaterialTraders/Cards/iron.iron"),
		TEXT("/Game/MaterialTraders/Cards/silver.silver"), TEXT("/Game/MaterialTraders/Cards/gold.gold"),
		TEXT("/Game/MaterialTraders/Cards/diamond.diamond"), TEXT("/Game/MaterialTraders/Cards/adamantium.adamantium"),
	};
	constexpr int32 DeckInfoTypes = UE_ARRAY_COUNT(DeckInfoCardPaths);
	constexpr float PanelW = 1060.0f;
	constexpr float PanelH = 660.0f;
	constexpr float CardW = 104.0f;
	constexpr float CardH = 146.0f;
	constexpr float CardGap = 18.0f;

	const FLinearColor DeckInfoInk = FLinearColor(FColor(0x61, 0x3D, 0x3B));
	const FLinearColor DeckInfoAccent = FLinearColor(FColor(0xB5, 0x6C, 0x4C));

	FSlateFontInfo DeckInfoFont(const FSlateFontInfo& Base, int32 Size)
	{
		static TWeakObjectPtr<UObject> Cached;
		if (!Cached.IsValid()) Cached = LoadObject<UObject>(nullptr, TEXT("/Game/MaterialTraders/UI/Fonts/F_Mona12KR.F_Mona12KR"));
		if (!Cached.IsValid()) { FSlateFontInfo Fallback = Base; Fallback.Size = Size; return Fallback; }
		const int32 Snapped = FMath::Max(9, FMath::RoundToInt(Size / 9.0f) * 9);
		return FSlateFontInfo(Cached.Get(), Snapped, Snapped >= 27 ? FName(TEXT("Bold")) : FName(TEXT("Regular")));
	}

	FSlateBrush DeckInfoPanelBrush()
	{
		// Dialogue UI "MenuPanel" (cream), same 9-slice as the chat window.
		FSlateBrush Brush;
		if (UTexture2D* Texture = LoadObject<UTexture2D>(nullptr, TEXT("/Game/MaterialTraders/UI/Dialogue/T_DUI_MenuPanel.T_DUI_MenuPanel")))
			Brush.SetResourceObject(Texture);
		Brush.ImageSize = FVector2D(320.0f, 240.0f);
		Brush.DrawAs = ESlateBrushDrawType::Box;
		Brush.Margin = FMargin(0.1f);
		return Brush;
	}

	UCanvasPanelSlot* Place(UCanvasPanel* Canvas, UWidget* Widget, const FVector2D& Position, const FVector2D& Size, const FVector2D& Alignment = FVector2D::ZeroVector, bool bAutoSize = false)
	{
		UCanvasPanelSlot* Slot = Canvas->AddChildToCanvas(Widget);
		Slot->SetAnchors(FAnchors(0.5f, 0.5f));
		Slot->SetAlignment(Alignment);
		Slot->SetPosition(Position);
		if (bAutoSize) Slot->SetAutoSize(true);
		else Slot->SetSize(Size);
		return Slot;
	}
}

void UOreDealDeckInfoWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	for (const TCHAR* Path : DeckInfoCardPaths) CardTextures.Add(LoadObject<UTexture2D>(nullptr, Path));
	if (!RootCanvas) BuildRoot();
	SetVisibility(ESlateVisibility::Collapsed);
}

void UOreDealDeckInfoWidget::BuildRoot()
{
	if (!WidgetTree) return;
	RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("DeckInfoRoot"));
	WidgetTree->RootWidget = RootCanvas;

	UBorder* Panel = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Panel->SetBrush(DeckInfoPanelBrush());
	Place(RootCanvas, Panel, FVector2D(-PanelW * 0.5f, -PanelH * 0.5f), FVector2D(PanelW, PanelH));

	auto AddText = [this](int32 Size, const FLinearColor& Color, const FVector2D& Position, const FVector2D& Alignment) -> UTextBlock*
	{
		UTextBlock* Text = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Text->SetFont(DeckInfoFont(Text->GetFont(), Size));
		Text->SetColorAndOpacity(FSlateColor(Color));
		Text->SetJustification(ETextJustify::Center);
		Place(RootCanvas, Text, Position, FVector2D::ZeroVector, Alignment, true);
		AllTexts.Add(Text);
		return Text;
	};
	AddText(36, DeckInfoInk, FVector2D(0.0f, -PanelH * 0.5f + 34.0f), FVector2D(0.5f, 0.0f))->SetText(FText::FromString(TEXT("AI 안경 · 카드 현황")));
	AddText(18, DeckInfoAccent, FVector2D(PanelW * 0.5f - 36.0f, -PanelH * 0.5f + 44.0f), FVector2D(1.0f, 0.0f))->SetText(FText::FromString(TEXT("Tab : 닫기")));

	DeckRow.Title = AddText(27, DeckInfoInk, FVector2D(-PanelW * 0.5f + 48.0f, -PanelH * 0.5f + 104.0f), FVector2D(0.0f, 0.0f));
	BuildRow(DeckRow, -PanelH * 0.5f + 146.0f);
	DiscardRow.Title = AddText(27, DeckInfoInk, FVector2D(-PanelW * 0.5f + 48.0f, -PanelH * 0.5f + 350.0f), FVector2D(0.0f, 0.0f));
	BuildRow(DiscardRow, -PanelH * 0.5f + 392.0f);
	DeckRow.Title->SetJustification(ETextJustify::Left);
	DiscardRow.Title->SetJustification(ETextJustify::Left);
	FooterText = AddText(18, DeckInfoAccent, FVector2D(0.0f, PanelH * 0.5f - 46.0f), FVector2D(0.5f, 0.0f));
}

void UOreDealDeckInfoWidget::BuildRow(FRow& Row, float Top)
{
	const float RowWidth = DeckInfoTypes * CardW + (DeckInfoTypes - 1) * CardGap;
	for (int32 Index = 0; Index < DeckInfoTypes; ++Index)
	{
		const float X = -RowWidth * 0.5f + Index * (CardW + CardGap);
		UImage* Card = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
		if (CardTextures.IsValidIndex(Index) && CardTextures[Index]) Card->SetBrushFromTexture(CardTextures[Index]);
		Place(RootCanvas, Card, FVector2D(X, Top), FVector2D(CardW, CardH));
		Row.Cards.Add(Card);
		AllCards.Add(Card);

		UTextBlock* Count = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Count->SetFont(DeckInfoFont(Count->GetFont(), 27));
		Count->SetColorAndOpacity(FSlateColor(DeckInfoInk));
		Count->SetJustification(ETextJustify::Center);
		Place(RootCanvas, Count, FVector2D(X + CardW * 0.5f, Top + CardH + 2.0f), FVector2D::ZeroVector, FVector2D(0.5f, 0.0f), true); // under the card, not over its art
		Row.Counts.Add(Count);
		AllTexts.Add(Count);
	}
}

void UOreDealDeckInfoWidget::ApplyRow(FRow& Row, const TArray<int32>& Counts, const TCHAR* Label)
{
	int32 Total = 0;
	for (int32 Index = 0; Index < Row.Cards.Num(); ++Index)
	{
		const int32 Count = Counts.IsValidIndex(Index) ? Counts[Index] : 0;
		Total += Count;
		// Types with no cards fade out so the ones that are left stand out at a glance.
		if (Row.Cards[Index]) Row.Cards[Index]->SetColorAndOpacity(Count > 0 ? FLinearColor::White : FLinearColor(0.45f, 0.42f, 0.4f, 0.45f));
		if (Row.Counts[Index]) Row.Counts[Index]->SetText(FText::FromString(FString::Printf(TEXT("x%d"), Count)));
	}
	if (Row.Title) Row.Title->SetText(FText::FromString(FString::Printf(TEXT("%s  ·  %d장"), Label, Total)));
}

void UOreDealDeckInfoWidget::Refresh()
{
	const AOreDealAuctionBroker* Broker = AOreDealAuctionBroker::Find(this);
	const TArray<int32> Empty;
	ApplyRow(DeckRow, Broker ? Broker->GetDeckCountsByType() : Empty, TEXT("덱에 남은 카드"));
	ApplyRow(DiscardRow, Broker ? Broker->GetDiscardCountsByType() : Empty, TEXT("버려지거나 판매된 카드"));
	if (FooterText && Broker)
		FooterText->SetText(FText::FromString(FString::Printf(TEXT("덱 소진 %d / %d회  ·  덱이 비면 버려진 카드를 섞어 다시 채웁니다"),
			Broker->GetDeckDepletionCount(), Broker->GetMaxDeckDepletions())));
}

void UOreDealDeckInfoWidget::SetOpen(bool bOpen)
{
	bIsOpen = bOpen;
	if (bOpen) Refresh();
	SetVisibility(bOpen ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
}

void UOreDealDeckInfoWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (!bIsOpen) return;
	RefreshElapsed += InDeltaTime;
	if (RefreshElapsed >= 0.25f)
	{
		RefreshElapsed = 0.0f;
		Refresh();
	}
}
