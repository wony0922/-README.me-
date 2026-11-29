#include "OreDealAuctionHudWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Button.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/WrapBox.h"
#include "Components/WrapBoxSlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/Texture2D.h"
#include "Styling/SlateTypes.h"

namespace
{
	// BP_TradeManager order, with the imported face textures from /Cards.
	const TCHAR* AuctionHudCardTexturePaths[] = {
		TEXT("/Game/MaterialTraders/Cards/rock.rock"),
		TEXT("/Game/MaterialTraders/Cards/coal.coal"),
		TEXT("/Game/MaterialTraders/Cards/copper.copper"),
		TEXT("/Game/MaterialTraders/Cards/iron.iron"),
		TEXT("/Game/MaterialTraders/Cards/silver.silver"),
		TEXT("/Game/MaterialTraders/Cards/gold.gold"),
		TEXT("/Game/MaterialTraders/Cards/diamond.diamond"),
		TEXT("/Game/MaterialTraders/Cards/adamantium.adamantium"),
	};
	const TCHAR* AuctionCardBackPath = TEXT("/Game/MaterialTraders/Cards/Textures/T_Card_Back.T_Card_Back");

	constexpr float PickerCardWidth = 150.0f;
	constexpr float PickerCardHeight = 210.0f;
	constexpr float PickerStep = 132.0f;
	constexpr float PickerMaxWidth = 1200.0f;
	constexpr float PickerBottom = 40.0f;
	constexpr float PickerLift = 30.0f;
	constexpr float PendingCardWidth = 170.0f;
	constexpr float PendingCardHeight = 238.0f;
	constexpr float ScreenMargin = 40.0f;


	// Mona 12px pixel font (SIL OFL, /Game/MaterialTraders/UI/Fonts/F_Mona12KR). Sizes snap to multiples of 9 pt (= 12 px grid).
	FSlateFontInfo AuctionPixelFont(const FSlateFontInfo& Base, int32 Size)
	{
		static TWeakObjectPtr<UObject> Cached;
		if (!Cached.IsValid()) Cached = LoadObject<UObject>(nullptr, TEXT("/Game/MaterialTraders/UI/Fonts/F_Mona12KR.F_Mona12KR"));
		if (!Cached.IsValid())
		{
			FSlateFontInfo Fallback = Base;
			Fallback.Size = Size;
			return Fallback;
		}
		const int32 Snapped = FMath::Max(9, FMath::RoundToInt(Size / 9.0f) * 9);
		return FSlateFontInfo(Cached.Get(), Snapped, Snapped >= 27 ? FName(TEXT("Bold")) : FName(TEXT("Regular")));
	}

	UTextBlock* MakeLabel(UWidgetTree* Tree, int32 Size, const FLinearColor& Color)
	{
		UTextBlock* Label = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Label->SetFont(AuctionPixelFont(Label->GetFont(), Size));
		Label->SetColorAndOpacity(FSlateColor(Color));
		Label->SetShadowOffset(FVector2D(1.5f, 1.5f));
		Label->SetShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.9f));
		return Label;
	}

	const FLinearColor TextColor(0.98f, 0.95f, 0.86f, 1.0f);
	const FLinearColor GoldColor(1.0f, 0.78f, 0.25f, 1.0f);

	// Dialogue UI pack (cream theme, 720p export). Text inside cream frames uses dark ink.
	const FLinearColor InkColor = FLinearColor(FColor(0x61, 0x3D, 0x3B));
	const FLinearColor InkWarn = FLinearColor(FColor(0xA8, 0x32, 0x28));

	FSlateBrush MakeAuctionDuiBrush(const TCHAR* Name, float NativeW, float NativeH, float L, float T, float R, float B, float PixelScale = 2.0f)
	{
		FSlateBrush Brush;
		if (UTexture2D* Texture = LoadObject<UTexture2D>(nullptr, *FString::Printf(TEXT("/Game/MaterialTraders/UI/Dialogue/T_DUI_%s.T_DUI_%s"), Name, Name)))
			Brush.SetResourceObject(Texture);
		Brush.ImageSize = FVector2D(NativeW * PixelScale, NativeH * PixelScale);
		Brush.DrawAs = ESlateBrushDrawType::Box;
		Brush.Margin = FMargin(L / NativeW, T / NativeH, R / NativeW, B / NativeH);
		return Brush;
	}

	/** Puts Label inside a cream frame and adds the frame to the canvas; the frame follows the label's visibility (see SyncFrame). */
	UCanvasPanelSlot* AddFramed(UWidgetTree* Tree, UCanvasPanel* Canvas, UTextBlock* Label, const FSlateBrush& Brush, const FMargin& Padding)
	{
		UBorder* Frame = Tree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Frame->SetBrush(Brush);
		Frame->SetPadding(Padding);
		Frame->SetHorizontalAlignment(HAlign_Center);
		Frame->SetVerticalAlignment(VAlign_Center);
		Frame->SetContent(Label);
		Frame->SetVisibility(Label->GetVisibility());
		Label->SetShadowColorAndOpacity(FLinearColor::Transparent);
		return Canvas->AddChildToCanvas(Frame);
	}

	void SyncFrame(UTextBlock* Label)
	{
		if (!Label) return;
		if (UBorder* Frame = Cast<UBorder>(Label->GetParent()))
		{
			const ESlateVisibility Wanted = Label->GetVisibility() == ESlateVisibility::Collapsed ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible;
			if (Frame->GetVisibility() != Wanted) Frame->SetVisibility(Wanted);
		}
	}

	FSlateBrush NotificationBrush() { return MakeAuctionDuiBrush(TEXT("Notification"), 224, 32, 12, 8, 16, 8); }
	FSlateBrush TooltipBrush() { return MakeAuctionDuiBrush(TEXT("Tooltip"), 160, 32, 12, 8, 16, 8); }
	FSlateBrush ModalBrush() { return MakeAuctionDuiBrush(TEXT("Modal"), 320, 144, 12, 8, 16, 8); }
}

void UOreDealAuctionHudWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	for (const TCHAR* Path : AuctionHudCardTexturePaths) CardTextures.Add(LoadObject<UTexture2D>(nullptr, Path));
	CardBackTexture = LoadObject<UTexture2D>(nullptr, AuctionCardBackPath);
	if (!RootCanvas) BuildRoot();
	SetVisibility(ESlateVisibility::HitTestInvisible);
}

UTexture2D* UOreDealAuctionHudWidget::TextureFor(int32 Resource) const
{
	UTexture2D* Texture = CardTextures.IsValidIndex(Resource) ? CardTextures[Resource].Get() : nullptr;
	return Texture ? Texture : CardBackTexture.Get();
}

void UOreDealAuctionHudWidget::BuildRoot()
{
	if (!WidgetTree) return;
	RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("OreDealAuctionRoot"));
	WidgetTree->RootWidget = RootCanvas;

	FlashText = MakeLabel(WidgetTree, 24, InkWarn);
	FlashText->SetJustification(ETextJustify::Center);
	FlashText->SetVisibility(ESlateVisibility::Collapsed);
	if (UCanvasPanelSlot* FlashSlot = AddFramed(WidgetTree, RootCanvas, FlashText, ModalBrush(), FMargin(36.0f, 20.0f, 40.0f, 22.0f)))
	{
		FlashSlot->SetAnchors(FAnchors(0.5f, 0.5f));
		FlashSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		FlashSlot->SetAutoSize(true);
		FlashSlot->SetPosition(FVector2D(0.0f, -140.0f));
		FlashSlot->SetZOrder(20);
	}

	PickerHintText = MakeLabel(WidgetTree, 16, InkColor);
	PickerHintText->SetJustification(ETextJustify::Center);
	PickerHintText->SetVisibility(ESlateVisibility::Collapsed);
	if (UCanvasPanelSlot* HintSlot = AddFramed(WidgetTree, RootCanvas, PickerHintText, TooltipBrush(), FMargin(24.0f, 7.0f, 30.0f, 9.0f)))
	{
		HintSlot->SetAnchors(FAnchors(0.5f, 1.0f));
		HintSlot->SetAlignment(FVector2D(0.5f, 1.0f));
		HintSlot->SetAutoSize(true);
		HintSlot->SetPosition(FVector2D(0.0f, -(PickerBottom + PickerCardHeight * 1.15f + PickerLift + 14.0f)));
		HintSlot->SetZOrder(10);
	}

	TurnInfoText = MakeLabel(WidgetTree, 15, InkColor);
	TurnInfoText->SetJustification(ETextJustify::Right);
	TurnInfoText->SetAutoWrapText(true);
	TurnInfoText->SetWrapTextAt(520.0f);
	TurnInfoText->SetVisibility(ESlateVisibility::Collapsed);
	if (UCanvasPanelSlot* TurnInfoSlot = AddFramed(WidgetTree, RootCanvas, TurnInfoText, NotificationBrush(), FMargin(22.0f, 10.0f, 26.0f, 12.0f)))
	{
		TurnInfoSlot->SetAnchors(FAnchors(1.0f, 0.0f));
		TurnInfoSlot->SetAlignment(FVector2D(1.0f, 0.0f));
		TurnInfoSlot->SetAutoSize(true);
		// The legacy phase guide is also shown at the upper-right on non-active players.
		// Keep the trade-specific guide below it so the two speech panels do not overlap.
		TurnInfoSlot->SetPosition(FVector2D(-ScreenMargin, ScreenMargin + 190.0f));
		TurnInfoSlot->SetZOrder(15);
	}

	PendingCardWidget = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	PendingCardWidget->SetVisibility(ESlateVisibility::Collapsed);
	if (UCanvasPanelSlot* CardSlot = RootCanvas->AddChildToCanvas(PendingCardWidget))
	{
		CardSlot->SetAnchors(FAnchors(1.0f, 1.0f));
		CardSlot->SetAlignment(FVector2D(1.0f, 1.0f));
		CardSlot->SetSize(FVector2D(PendingCardWidth, PendingCardHeight));
		CardSlot->SetPosition(FVector2D(-ScreenMargin, -ScreenMargin));
		CardSlot->SetZOrder(10);
	}

	PendingText = MakeLabel(WidgetTree, 15, InkColor);
	PendingText->SetJustification(ETextJustify::Right);
	PendingText->SetVisibility(ESlateVisibility::Collapsed);
	if (UCanvasPanelSlot* TextSlot = AddFramed(WidgetTree, RootCanvas, PendingText, NotificationBrush(), FMargin(24.0f, 10.0f, 30.0f, 12.0f)))
	{
		// Sits right above the bottom-right card it describes, clear of the upper-right control guide.
		TextSlot->SetAnchors(FAnchors(1.0f, 1.0f));
		TextSlot->SetAlignment(FVector2D(1.0f, 1.0f));
		TextSlot->SetAutoSize(true);
		TextSlot->SetPosition(FVector2D(-ScreenMargin, -(ScreenMargin + PendingCardHeight + 12.0f)));
		TextSlot->SetZOrder(10);
	}

	// Trade request window, styled like the AI glasses panel: cream menu panel, plain ink text
	// (no drop shadow, which made the pixel font look doubled), card pictures with the count under
	// each card, and the dialogue pack's buttons.
	TradeModal = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("TradeRequestModal"));
	TradeModal->SetBrush(MakeAuctionDuiBrush(TEXT("MenuPanel"), 288, 220, 12, 8, 16, 8));
	TradeModal->SetPadding(FMargin(40.0f, 30.0f, 40.0f, 30.0f));
	TradeModal->SetHorizontalAlignment(HAlign_Fill);
	TradeModal->SetVerticalAlignment(VAlign_Fill);
	TradeModal->SetVisibility(ESlateVisibility::Collapsed);
	if (UCanvasPanelSlot* ModalSlot = RootCanvas->AddChildToCanvas(TradeModal))
	{
		ModalSlot->SetAnchors(FAnchors(0.5f, 0.5f));
		ModalSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		ModalSlot->SetAutoSize(true);
		ModalSlot->SetZOrder(1000);
	}
	auto PlainLabel = [this](int32 Size, const FLinearColor& Color)
	{
		UTextBlock* Label = MakeLabel(WidgetTree, Size, Color);
		Label->SetShadowColorAndOpacity(FLinearColor::Transparent);
		Label->SetShadowOffset(FVector2D::ZeroVector);
		return Label;
	};
	const FLinearColor Accent = FLinearColor(FColor(0xB5, 0x6C, 0x4C));
	UVerticalBox* ModalContent = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	TradeModal->SetContent(ModalContent);
	TradeModalTextBlock = PlainLabel(36, InkColor);
	TradeModalTextBlock->SetJustification(ETextJustify::Center);
	if (UVerticalBoxSlot* TitleSlot = ModalContent->AddChildToVerticalBox(TradeModalTextBlock)) { TitleSlot->SetHorizontalAlignment(HAlign_Center); TitleSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 6.0f)); }
	TradeWantedLabel = PlainLabel(27, InkColor);
	TradeWantedLabel->SetText(FText::FromString(TEXT("요청자가 가져갈 중앙 카드")));
	if (UVerticalBoxSlot* LabelSlot = ModalContent->AddChildToVerticalBox(TradeWantedLabel)) { LabelSlot->SetHorizontalAlignment(HAlign_Left); LabelSlot->SetPadding(FMargin(0.0f, 10.0f, 0.0f, 6.0f)); }
	TradeWantedRow = WidgetTree->ConstructWidget<UWrapBox>(UWrapBox::StaticClass());
	if (UVerticalBoxSlot* RowSlot = ModalContent->AddChildToVerticalBox(TradeWantedRow)) RowSlot->SetHorizontalAlignment(HAlign_Center);
	TradeOfferedLabel = PlainLabel(27, InkColor);
	TradeOfferedLabel->SetText(FText::FromString(TEXT("요청자가 주는 대가 카드")));
	if (UVerticalBoxSlot* LabelSlot = ModalContent->AddChildToVerticalBox(TradeOfferedLabel)) { LabelSlot->SetHorizontalAlignment(HAlign_Left); LabelSlot->SetPadding(FMargin(0.0f, 14.0f, 0.0f, 6.0f)); }
	TradeOfferedRow = WidgetTree->ConstructWidget<UWrapBox>(UWrapBox::StaticClass());
	if (UVerticalBoxSlot* RowSlot = ModalContent->AddChildToVerticalBox(TradeOfferedRow)) RowSlot->SetHorizontalAlignment(HAlign_Center);
	UTextBlock* ModalHint = PlainLabel(18, Accent);
	ModalHint->SetText(FText::FromString(TEXT("C : 거래한다   ·   Space : 취소한다")));
	if (UVerticalBoxSlot* HintSlot = ModalContent->AddChildToVerticalBox(ModalHint)) { HintSlot->SetHorizontalAlignment(HAlign_Center); HintSlot->SetPadding(FMargin(0.0f, 14.0f, 0.0f, 0.0f)); }
	UHorizontalBox* ModalButtons = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	if (UVerticalBoxSlot* ButtonsSlot = ModalContent->AddChildToVerticalBox(ModalButtons)) { ButtonsSlot->SetHorizontalAlignment(HAlign_Center); ButtonsSlot->SetPadding(FMargin(0.0f, 8.0f, 0.0f, 0.0f)); }
	FButtonStyle DuiButton;
	DuiButton.SetNormal(MakeAuctionDuiBrush(TEXT("ButtonIdle"), 144, 32, 20, 14, 16, 10));
	DuiButton.SetHovered(MakeAuctionDuiBrush(TEXT("ButtonHover"), 144, 32, 20, 14, 16, 10));
	DuiButton.SetPressed(MakeAuctionDuiBrush(TEXT("ButtonPressed"), 144, 32, 20, 14, 16, 10));
	DuiButton.SetNormalPadding(FMargin(26.0f, 4.0f, 26.0f, 8.0f));
	DuiButton.SetPressedPadding(FMargin(26.0f, 6.0f, 26.0f, 6.0f));
	TradeAcceptButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
	TradeRejectButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
	TradeAcceptButton->OnClicked.AddDynamic(this, &UOreDealAuctionHudWidget::HandleTradeAcceptClicked);
	TradeRejectButton->OnClicked.AddDynamic(this, &UOreDealAuctionHudWidget::HandleTradeRejectClicked);
	for (UButton* Button : { TradeAcceptButton.Get(), TradeRejectButton.Get() })
	{
		Button->SetStyle(DuiButton);
		Button->SetBackgroundColor(FLinearColor::White);
	}
	UTextBlock* AcceptLabel = PlainLabel(27, InkColor);
	AcceptLabel->SetText(FText::FromString(TEXT("거래한다")));
	UTextBlock* RejectLabel = PlainLabel(27, InkColor);
	RejectLabel->SetText(FText::FromString(TEXT("취소한다")));
	TradeAcceptButton->SetContent(AcceptLabel);
	TradeRejectButton->SetContent(RejectLabel);
	if (UHorizontalBoxSlot* AcceptSlot = ModalButtons->AddChildToHorizontalBox(TradeAcceptButton)) AcceptSlot->SetPadding(FMargin(14.0f, 4.0f));
	if (UHorizontalBoxSlot* RejectSlot = ModalButtons->AddChildToHorizontalBox(TradeRejectButton)) RejectSlot->SetPadding(FMargin(14.0f, 4.0f));
}

void UOreDealAuctionHudWidget::RebuildPicker(const TArray<int32>& Cards)
{
	for (UBorder* Card : PickerCardWidgets)
		if (Card) Card->RemoveFromParent();
	PickerCardWidgets.Reset();
	PickerMarks.Reset();
	BuiltPickerCards = Cards;
	if (!RootCanvas || !WidgetTree) return;

	for (int32 Index = 0; Index < Cards.Num(); ++Index)
	{
		UBorder* Card = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		if (UTexture2D* Texture = TextureFor(Cards[Index])) Card->SetBrushFromTexture(Texture);
		Card->SetPadding(FMargin(8.0f, 6.0f));
		Card->SetHorizontalAlignment(HAlign_Left);
		Card->SetVerticalAlignment(VAlign_Top);
		Card->SetRenderTransformPivot(FVector2D(0.5f, 1.0f));
		UTextBlock* Mark = MakeLabel(WidgetTree, 15, TextColor);
		Card->SetContent(Mark);
		if (UCanvasPanelSlot* CardSlot = RootCanvas->AddChildToCanvas(Card))
		{
			CardSlot->SetAnchors(FAnchors(0.5f, 1.0f));
			CardSlot->SetAlignment(FVector2D(0.5f, 1.0f));
			CardSlot->SetSize(FVector2D(PickerCardWidth, PickerCardHeight));
		}
		PickerCardWidgets.Add(Card);
		PickerMarks.Add(Mark);
	}
}

void UOreDealAuctionHudWidget::ApplyState(const FOreDealAuctionHudState& State)
{
	if (!RootCanvas) return;
	SetVisibility(State.bTradeModalVisible ? ESlateVisibility::Visible : ESlateVisibility::HitTestInvisible);
	if (TradeModal)
	{
		TradeModal->SetVisibility(State.bTradeModalVisible ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		TradeModal->SetIsEnabled(State.bTradeModalVisible);
	}
	if (TradeModalTextBlock) TradeModalTextBlock->SetText(FText::FromString(State.TradeModalText));
	if (State.TradeWantedCards != BuiltTradeWantedCards) { RebuildTradeCards(TradeWantedRow, State.TradeWantedCards); BuiltTradeWantedCards = State.TradeWantedCards; }
	if (State.TradeOfferedCards != BuiltTradeOfferedCards) { RebuildTradeCards(TradeOfferedRow, State.TradeOfferedCards); BuiltTradeOfferedCards = State.TradeOfferedCards; }
	if (TradeAcceptButton)
		if (UTextBlock* Label = Cast<UTextBlock>(TradeAcceptButton->GetContent())) Label->SetText(FText::FromString(State.TradeAcceptLabel));

	// Hand picker.
	const TArray<int32> EmptyCards;
	const TArray<int32>& Cards = State.bPickerOpen ? State.PickerCards : EmptyCards;
	if (Cards != BuiltPickerCards || PickerCardWidgets.Num() != Cards.Num()) RebuildPicker(Cards);
	const int32 Count = PickerCardWidgets.Num();
	const float Step = Count > 0 ? FMath::Min(PickerStep, PickerMaxWidth / Count) : PickerStep;
	for (int32 Index = 0; Index < Count; ++Index)
	{
		UBorder* Card = PickerCardWidgets[Index];
		if (!Card) continue;
		const bool bCursor = Index == State.PickerCursor;
		const bool bSelected = State.PickerSelected.Contains(Index);
		if (UCanvasPanelSlot* CardSlot = Cast<UCanvasPanelSlot>(Card->Slot))
		{
			const float X = (Index - (Count - 1) * 0.5f) * Step;
			const float Lift = bSelected ? PickerLift : 0.0f;
			CardSlot->SetPosition(FVector2D(X, -(PickerBottom + Lift)));
			CardSlot->SetZOrder(bCursor ? 200 : 100 + Index);
		}
		const float Scale = bCursor ? 1.15f : 1.0f;
		Card->SetRenderScale(FVector2D(Scale, Scale));
		const float Shade = bCursor ? 1.0f : (bSelected ? 0.92f : 0.68f);
		Card->SetBrushColor(FLinearColor(Shade, Shade, Shade, 1.0f));
		if (PickerMarks.IsValidIndex(Index) && PickerMarks[Index])
		{
			static const TCHAR* ResourceNames[] = { TEXT("Rock"), TEXT("Coal"), TEXT("Copper"), TEXT("Iron"), TEXT("Silver"), TEXT("Gold"), TEXT("Diamond"), TEXT("Adamantium") };
			const int32 Resource = State.PickerCards.IsValidIndex(Index) ? State.PickerCards[Index] : INDEX_NONE;
			const FString Name = Resource >= 0 && Resource < UE_ARRAY_COUNT(ResourceNames) ? FString(ResourceNames[Resource]) : FString(TEXT("?"));
			PickerMarks[Index]->SetText(FText::FromString(bSelected ? FString::Printf(TEXT("%s\n%02d ✔"), *Name, Index + 1) : FString::Printf(TEXT("%s\n%02d"), *Name, Index + 1)));
			PickerMarks[Index]->SetColorAndOpacity(FSlateColor(bSelected ? GoldColor : TextColor));
		}
		Card->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
	if (PickerHintText)
	{
		PickerHintText->SetText(FText::FromString(State.PickerHint));
		PickerHintText->SetVisibility(State.bPickerOpen && !State.PickerHint.IsEmpty() ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (TurnInfoText)
	{
		TurnInfoText->SetText(FText::FromString(State.TurnInfo));
		TurnInfoText->SetVisibility(State.bTurnInfoVisible && !State.TurnInfo.IsEmpty() ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}

	// Taken cards queue: only the front card is visible; no browsing.
	const bool bPending = !State.PendingCards.IsEmpty();
	if (PendingCardWidget)
	{
		PendingCardWidget->SetVisibility(bPending ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		if (bPending)
			if (UTexture2D* Texture = TextureFor(State.PendingCards[0])) PendingCardWidget->SetBrushFromTexture(Texture);
	}
	if (PendingText)
	{
		PendingText->SetVisibility(bPending ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		if (bPending)
		{
			FString WagonLine;
			for (int32 Wagon = 0; Wagon < FMath::Max(State.WagonCount, 1); ++Wagon)
			{
				if (!WagonLine.IsEmpty()) WagonLine += TEXT("  ");
				WagonLine += Wagon == State.WagonFocus ? FString::Printf(TEXT("[▶ 마차 %d]"), Wagon + 1) : FString::Printf(TEXT("마차 %d"), Wagon + 1);
			}
			const FString Controls = State.bPendingInputEnabled
				? TEXT("A / D : 마차 선택   ·   Space : 배치")
				: TEXT("E : 마차 슬롯 모드로 바꾼 뒤 배치");
			static const TCHAR* ResourceNames[] = { TEXT("Rock"), TEXT("Coal"), TEXT("Copper"), TEXT("Iron"), TEXT("Silver"), TEXT("Gold"), TEXT("Diamond"), TEXT("Adamantium") };
			const int32 Resource = State.PendingCards[0];
			const FString CardName = Resource >= 0 && Resource < UE_ARRAY_COUNT(ResourceNames) ? FString(ResourceNames[Resource]) : FString(TEXT("?"));
			PendingText->SetText(FText::FromString(FString::Printf(TEXT("배치할 카드: %s  ·  %d장 남음\n%s\n%s"), *CardName, State.PendingCards.Num(), *WagonLine, *Controls)));
		}
	}
	SyncFrame(PickerHintText);
	SyncFrame(TurnInfoText);
	SyncFrame(PendingText);
}

void UOreDealAuctionHudWidget::RebuildTradeCards(UWrapBox* Row, const TArray<int32>& Cards)
{
	if (!Row || !WidgetTree) return;
	Row->ClearChildren();
	TMap<int32, int32> Counts;
	for (int32 Card : Cards) ++Counts.FindOrAdd(Card);
	TArray<int32> Resources;
	Counts.GetKeys(Resources);
	Resources.Sort();
	for (int32 Resource : Resources)
	{
		// Card picture (104 x 146, like the AI glasses panel) with its count centred underneath.
		UVerticalBox* Tile = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		USizeBox* CardBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		CardBox->SetWidthOverride(104.0f);
		CardBox->SetHeightOverride(146.0f);
		UImage* Face = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
		if (UTexture2D* Texture = TextureFor(Resource)) Face->SetBrushFromTexture(Texture);
		CardBox->SetContent(Face);
		Tile->AddChildToVerticalBox(CardBox);
		UTextBlock* Count = MakeLabel(WidgetTree, 27, InkColor);
		Count->SetShadowColorAndOpacity(FLinearColor::Transparent);
		Count->SetShadowOffset(FVector2D::ZeroVector);
		Count->SetJustification(ETextJustify::Center);
		Count->SetText(FText::FromString(FString::Printf(TEXT("x%d"), Counts.FindRef(Resource))));
		if (UVerticalBoxSlot* CountSlot = Tile->AddChildToVerticalBox(Count)) { CountSlot->SetHorizontalAlignment(HAlign_Center); CountSlot->SetPadding(FMargin(0.0f, 2.0f, 0.0f, 0.0f)); }
		if (UWrapBoxSlot* TileSlot = Row->AddChildToWrapBox(Tile)) TileSlot->SetPadding(FMargin(9.0f, 2.0f));
	}
	if (Resources.IsEmpty())
	{
		// e.g. a request that pays nothing: say so instead of leaving an empty gap.
		UTextBlock* None = MakeLabel(WidgetTree, 27, FLinearColor(FColor(0xB5, 0x6C, 0x4C)));
		None->SetShadowColorAndOpacity(FLinearColor::Transparent);
		None->SetText(FText::FromString(TEXT("없음")));
		if (UWrapBoxSlot* NoneSlot = Row->AddChildToWrapBox(None)) NoneSlot->SetPadding(FMargin(0.0f, 6.0f));
	}
}

void UOreDealAuctionHudWidget::SetTradeDecisionCallbacks(FSimpleDelegate OnAccept, FSimpleDelegate OnReject)
{
	TradeAcceptDelegate = MoveTemp(OnAccept);
	TradeRejectDelegate = MoveTemp(OnReject);
}

void UOreDealAuctionHudWidget::HandleTradeAcceptClicked() { TradeAcceptDelegate.ExecuteIfBound(); }
void UOreDealAuctionHudWidget::HandleTradeRejectClicked() { TradeRejectDelegate.ExecuteIfBound(); }

void UOreDealAuctionHudWidget::Flash(const FString& Message, float Seconds)
{
	if (!FlashText) return;
	FlashText->SetText(FText::FromString(Message));
	FlashText->SetVisibility(ESlateVisibility::HitTestInvisible);
	SyncFrame(FlashText);
	FlashRemaining = Seconds;
}

void UOreDealAuctionHudWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (FlashRemaining > 0.0f)
	{
		FlashRemaining -= InDeltaTime;
		if (FlashRemaining <= 0.0f && FlashText)
		{
			FlashText->SetVisibility(ESlateVisibility::Collapsed);
			SyncFrame(FlashText);
		}
	}
}
