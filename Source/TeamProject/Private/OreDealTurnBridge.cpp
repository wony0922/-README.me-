#include "OreDealTurnBridge.h"

#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/Actor.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/GameStateBase.h"
#include "Engine/World.h"
#include "OreDealAuctionBroker.h"
#include "OreDealCardInfo.h"
#include "OreDealAuctionComponent.h"
#include "OreDealTablePlayerController.h"
#include "UObject/UnrealType.h"

namespace
{
	FIntProperty* GetPhaseProperty(AActor* CardDeck)
	{
		return IsValid(CardDeck) ? FindFProperty<FIntProperty>(CardDeck->GetClass(), TEXT("TurnPhaseIndex")) : nullptr;
	}

	bool IsCurrentPlayer(AActor* CardDeck, APlayerState* Player)
	{
		if (!IsValid(CardDeck) || !IsValid(Player)) return false;
		const FObjectPropertyBase* TurnPlayerProperty = FindFProperty<FObjectPropertyBase>(CardDeck->GetClass(), TEXT("TurnPS"));
		return TurnPlayerProperty && TurnPlayerProperty->GetObjectPropertyValue_InContainer(CardDeck) == Player;
	}

	bool CanPlantRepeatedResource(APlayerState* Player)
	{
		APawn* Pawn = IsValid(Player) ? Player->GetPawn() : nullptr;
		if (!IsValid(Pawn) || !Pawn->GetWorld()) return false;

		const FArrayProperty* HandProperty = FindFProperty<FArrayProperty>(Pawn->GetClass(), TEXT("HandCards"));
		const FIntProperty* HandElementProperty = HandProperty ? CastField<FIntProperty>(HandProperty->Inner) : nullptr;
		if (!HandProperty || !HandElementProperty) return false;
		FScriptArrayHelper Hand(HandProperty, HandProperty->ContainerPtrToValuePtr<void>(Pawn));
		if (Hand.Num() <= 0) return false;
		const int32 FrontResource = HandElementProperty->GetPropertyValue(Hand.GetRawPtr(0));

		UClass* BoardClass = StaticLoadClass(AActor::StaticClass(), nullptr, TEXT("/Game/MaterialTraders/Blueprints/BP_CardBoard.BP_CardBoard_C"));
		if (!BoardClass) return false;
		AActor* NearestBoard = nullptr;
		double NearestDistanceSq = TNumericLimits<double>::Max();
		for (TActorIterator<AActor> It(Pawn->GetWorld(), BoardClass); It; ++It)
		{
			const double DistanceSq = FVector::DistSquared(Pawn->GetActorLocation(), It->GetActorLocation());
			if (DistanceSq < NearestDistanceSq) { NearestDistanceSq = DistanceSq; NearestBoard = *It; }
		}
		if (!IsValid(NearestBoard)) return false;

		const FArrayProperty* TypeProperty = FindFProperty<FArrayProperty>(NearestBoard->GetClass(), TEXT("wagonTypes"));
		const FArrayProperty* CountProperty = FindFProperty<FArrayProperty>(NearestBoard->GetClass(), TEXT("wagonCounts"));
		const FIntProperty* TypeElementProperty = TypeProperty ? CastField<FIntProperty>(TypeProperty->Inner) : nullptr;
		const FIntProperty* CountElementProperty = CountProperty ? CastField<FIntProperty>(CountProperty->Inner) : nullptr;
		if (!TypeProperty || !CountProperty || !TypeElementProperty || !CountElementProperty) return false;
		FScriptArrayHelper Types(TypeProperty, TypeProperty->ContainerPtrToValuePtr<void>(NearestBoard));
		FScriptArrayHelper Counts(CountProperty, CountProperty->ContainerPtrToValuePtr<void>(NearestBoard));
		const int32 Slots = FMath::Min(Types.Num(), Counts.Num());
		int32 SoleResource = INDEX_NONE;
		bool bHasOccupiedWagon = false;
		for (int32 Index = 0; Index < Slots; ++Index)
		{
			if (CountElementProperty->GetPropertyValue(Counts.GetRawPtr(Index)) <= 0) continue;
			const int32 Resource = TypeElementProperty->GetPropertyValue(Types.GetRawPtr(Index));
			if (!bHasOccupiedWagon) { SoleResource = Resource; bHasOccupiedWagon = true; }
			else if (SoleResource != Resource) return false;
		}
		return bHasOccupiedWagon && SoleResource == FrontResource;
	}
}

bool UOreDealTurnBridge::CompleteCurrentTurnStage(AActor* CardDeck)
{
	if (!IsValid(CardDeck) || !CardDeck->HasAuthority())
	{
		return false;
	}

	FIntProperty* PhaseProperty = GetPhaseProperty(CardDeck);
	if (!PhaseProperty)
	{
		return false;
	}

	int32 PhaseIndex = PhaseProperty->GetPropertyValue_InContainer(CardDeck);
	if (PhaseIndex < 0 || PhaseIndex > 3)
	{
		PhaseProperty->SetPropertyValue_InContainer(CardDeck, 0);
		CardDeck->ForceNetUpdate();
		return false;
	}

	if (PhaseIndex == 0)
	{
		FIntProperty* PlacementCountProperty = FindFProperty<FIntProperty>(CardDeck->GetClass(), TEXT("TurnPhaseActionCount"));
		if (!PlacementCountProperty || PlacementCountProperty->GetPropertyValue_InContainer(CardDeck) < 1)
		{
			return false;
		}
		PlacementCountProperty->SetPropertyValue_InContainer(CardDeck, 0);
	}

	if (PhaseIndex < 3)
	{
		PhaseProperty->SetPropertyValue_InContainer(CardDeck, PhaseIndex + 1);
		CardDeck->ForceNetUpdate();
		return false;
	}

	PhaseProperty->SetPropertyValue_InContainer(CardDeck, 0);
	CardDeck->ForceNetUpdate();
	return true;
}

bool UOreDealTurnBridge::CanPlaceInCurrentTurnStage(AActor* CardDeck, APlayerState* Player, bool bFromReveal)
{
	const FIntProperty* PhaseProperty = GetPhaseProperty(CardDeck);
	if (!IsValid(CardDeck) || !CardDeck->HasAuthority() || !PhaseProperty || !IsCurrentPlayer(CardDeck, Player)) return false;
	const int32 PhaseIndex = PhaseProperty->GetPropertyValue_InContainer(CardDeck);
	if (PhaseIndex == 0 && !bFromReveal)
	{
		const FIntProperty* CountProperty = FindFProperty<FIntProperty>(CardDeck->GetClass(), TEXT("TurnPhaseActionCount"));
		if (!CountProperty) return false;
		return true;
	}
	return PhaseIndex == 2 && bFromReveal;
}

void UOreDealTurnBridge::RecordMandatoryHandPlacement(AActor* CardDeck, APlayerState* Player)
{
	if (!IsValid(CardDeck) || !IsValid(Player)) return;
	if (!CardDeck->HasAuthority())
	{
		UWorld* World = CardDeck->GetWorld();
		AOreDealTablePlayerController* LocalPC = World ? Cast<AOreDealTablePlayerController>(World->GetFirstPlayerController()) : nullptr;
		if (LocalPC && LocalPC->IsLocalController()) LocalPC->ServerRecordMandatoryHandPlacement(CardDeck, Player);
		return;
	}
	FIntProperty* PhaseProperty = GetPhaseProperty(CardDeck);
	if (!PhaseProperty || !IsCurrentPlayer(CardDeck, Player)) return;
	if (PhaseProperty->GetPropertyValue_InContainer(CardDeck) != 0) return;
	FIntProperty* CountProperty = FindFProperty<FIntProperty>(CardDeck->GetClass(), TEXT("TurnPhaseActionCount"));
	if (!CountProperty) return;
	CountProperty->SetPropertyValue_InContainer(CardDeck, CountProperty->GetPropertyValue_InContainer(CardDeck) + 1);
	CardDeck->ForceNetUpdate();
}

FText UOreDealTurnBridge::GetTurnStageLabel(AActor* CardDeck)
{
	if (!IsValid(CardDeck))
	{
		return FText::GetEmpty();
	}

	const FIntProperty* PhaseProperty = GetPhaseProperty(CardDeck);
	if (!PhaseProperty)
	{
		return FText::GetEmpty();
	}

	APlayerState* TurnPlayer = nullptr;
	if (const FObjectPropertyBase* TurnPlayerProperty = FindFProperty<FObjectPropertyBase>(CardDeck->GetClass(), TEXT("TurnPS")))
		TurnPlayer = Cast<APlayerState>(TurnPlayerProperty->GetObjectPropertyValue_InContainer(CardDeck));

	APlayerController* LocalPC = nullptr;
	if (UWorld* World = CardDeck->GetWorld())
		for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
			if (APlayerController* Candidate = It->Get(); Candidate && Candidate->IsLocalController())
			{
				LocalPC = Candidate;
				break;
			}
	if (const AOreDealTablePlayerController* TablePC = Cast<AOreDealTablePlayerController>(LocalPC))
		if (TablePC->ShouldShowResultPrompt())
			return FText::FromString(TEXT("Space를 눌러 결과창으로 넘어가기"));
	const bool bLocalTurn = LocalPC && TurnPlayer && LocalPC->PlayerState == TurnPlayer;
	const FString TurnLabel = bLocalTurn ? TEXT("내 턴") : TurnPlayer
		? FString::Printf(TEXT("%s 턴"), *[&]() { FString Name = AOreDealAuctionBroker::GetDisplayName(TurnPlayer); return Name.Len() > 12 ? Name.Left(11) + TEXT("…") : Name; }())
		: FString(TEXT("진행 중"));

	const int32 Phase = PhaseProperty->GetPropertyValue_InContainer(CardDeck);
	// Every player may act during the trade stage, so its guide is built from the local player's own
	// auction mode (UOreDealAuctionComponent::BuildControlGuide). Outside it only the turn player acts.
	const UOreDealAuctionComponent* LocalAuction = LocalPC ? LocalPC->FindComponentByClass<UOreDealAuctionComponent>() : nullptr;
	const FString Guide = LocalAuction ? LocalAuction->BuildControlGuide() : FString();
	static const TCHAR* PhaseNames[] = { TEXT("1/4 매립"), TEXT("2/4 거래"), TEXT("3/4 배치"), TEXT("4/4 보급") };
	const FString PhaseName = Phase >= 0 && Phase < UE_ARRAY_COUNT(PhaseNames) ? FString(PhaseNames[Phase]) : FString(TEXT("진행 중"));
	if ((Phase == 1 || Phase == 2) && !Guide.IsEmpty())
		return FText::FromString(FString::Printf(TEXT("▶ %s · %s\n%s"), *TurnLabel, *PhaseName, *Guide));
	if (!bLocalTurn)
		return FText::FromString(FString::Printf(TEXT("▶ %s · %s\n【 관전 】\n마우스  :  시야 회전\n휠 클릭  :  이모트"), *TurnLabel, *PhaseName));
	if (Phase == 0)
		if (const AOreDealTablePlayerController* TablePC = Cast<AOreDealTablePlayerController>(LocalPC))
		{
			TArray<int32> Hand;
			TablePC->GetLocalHandCards(Hand);
			if (Hand.IsEmpty())
				return FText::FromString(FString::Printf(TEXT("▶ %s · 1/4 매립\n【 손패 없음 】\nE  :  다음 단계로"), *TurnLabel));
		}
	switch (Phase)
	{
	case 0: return FText::FromString(FString::Printf(TEXT("▶ %s · 1/4 매립\n【 마차 슬롯 선택 모드 】\nA / D  :  슬롯 이동\nSpace  :  손패 심기\nE  :  확정"), *TurnLabel));
	case 1: return FText::FromString(FString::Printf(TEXT("▶ %s · 2/4 거래"), *TurnLabel));
	case 2: return FText::FromString(FString::Printf(TEXT("▶ %s · 3/4 배치\n【 마차 슬롯 선택 모드 】\nA / D  :  슬롯 이동\nSpace  :  배치"), *TurnLabel));
	case 3: return FText::FromString(FString::Printf(TEXT("▶ %s · 4/4 보급\n【 카드 보충 】\nW / 덱 클릭  :  드로우\nE  :  턴 종료"), *TurnLabel));
	default: return FText::FromString(FString::Printf(TEXT("▶ %s\nE  :  단계 진행"), *TurnLabel));
	}
}

namespace
{
	bool ReadWagonArrays(AActor* Board, TArray<int32>& OutTypes, TArray<int32>& OutCounts)
	{
		if (!IsValid(Board)) return false;
		const FArrayProperty* TypeProp = FindFProperty<FArrayProperty>(Board->GetClass(), TEXT("wagonTypes"));
		const FArrayProperty* CountProp = FindFProperty<FArrayProperty>(Board->GetClass(), TEXT("wagonCounts"));
		const FIntProperty* TypeInner = TypeProp ? CastField<FIntProperty>(TypeProp->Inner) : nullptr;
		const FIntProperty* CountInner = CountProp ? CastField<FIntProperty>(CountProp->Inner) : nullptr;
		if (!TypeProp || !CountProp || !TypeInner || !CountInner) return false;

		FScriptArrayHelper TypeHelper(TypeProp, TypeProp->ContainerPtrToValuePtr<void>(Board));
		FScriptArrayHelper CountHelper(CountProp, CountProp->ContainerPtrToValuePtr<void>(Board));

		OutTypes.SetNum(TypeHelper.Num());
		for (int32 I = 0; I < TypeHelper.Num(); ++I)
			OutTypes[I] = TypeInner->GetPropertyValue(TypeHelper.GetRawPtr(I));

		OutCounts.SetNum(CountHelper.Num());
		for (int32 I = 0; I < CountHelper.Num(); ++I)
			OutCounts[I] = CountInner->GetPropertyValue(CountHelper.GetRawPtr(I));

		return true;
	}

	bool WriteWagonArrays(AActor* Board, const TArray<int32>& InTypes, const TArray<int32>& InCounts)
	{
		if (!IsValid(Board)) return false;
		const FArrayProperty* TypeProp = FindFProperty<FArrayProperty>(Board->GetClass(), TEXT("wagonTypes"));
		const FArrayProperty* CountProp = FindFProperty<FArrayProperty>(Board->GetClass(), TEXT("wagonCounts"));
		const FIntProperty* TypeInner = TypeProp ? CastField<FIntProperty>(TypeProp->Inner) : nullptr;
		const FIntProperty* CountInner = CountProp ? CastField<FIntProperty>(CountProp->Inner) : nullptr;
		if (!TypeProp || !CountProp || !TypeInner || !CountInner) return false;

		FScriptArrayHelper TypeHelper(TypeProp, TypeProp->ContainerPtrToValuePtr<void>(Board));
		FScriptArrayHelper CountHelper(CountProp, CountProp->ContainerPtrToValuePtr<void>(Board));

		for (int32 I = 0; I < InTypes.Num() && I < TypeHelper.Num(); ++I)
			TypeInner->SetPropertyValue(TypeHelper.GetRawPtr(I), InTypes[I]);

		for (int32 I = 0; I < InCounts.Num() && I < CountHelper.Num(); ++I)
			CountInner->SetPropertyValue(CountHelper.GetRawPtr(I), InCounts[I]);

		return true;
	}

	/** Most cards one wagon slot may hold for this resource: DA_CardInfo "최대 스택", 10 if unset. */
	int32 TurnBridgeMaxStack(const AActor* Board, int32 Resource)
	{
		constexpr int32 DefaultMaxStack = 10;
		if (const AOreDealAuctionBroker* Broker = AOreDealAuctionBroker::Find(Board))
			if (const UOreDealCardInfoAsset* Asset = Broker->GetCardInfoAsset())
				if (Asset->CardInfos.IsValidIndex(Resource) && Asset->CardInfos[Resource].MaxStack >= 1)
					return Asset->CardInfos[Resource].MaxStack;
		return DefaultMaxStack;
	}

	bool CanSellSingleCardSlotInTurnBridge(const TArray<int32>& Counts, int32 WagonIndex)
	{
		if (!Counts.IsValidIndex(WagonIndex) || Counts[WagonIndex] != 1) return false;
		int32 OccupiedWagons = 0;
		for (int32 I = 0; I < Counts.Num(); ++I)
		{
			const int32 Count = Counts[I];
			if (Count <= 0) continue;
			if (Count != 1) return false;
			++OccupiedWagons;
		}
		return OccupiedWagons >= 2;
	}

	void AddPlayerGold(APlayerState* Player, int32 Amount)
	{
		if (!IsValid(Player) || Amount <= 0) return;
		if (FIntProperty* GoldProp = FindFProperty<FIntProperty>(Player->GetClass(), TEXT("gold")))
		{
			GoldProp->SetPropertyValue_InContainer(Player, GoldProp->GetPropertyValue_InContainer(Player) + Amount);
			Player->ForceNetUpdate();
		}
	}

	void BroadcastSaleToast(UWorld* World, int32 Resource, int32 Count)
	{
		if (!World || Resource < 0 || Resource >= 8) return;
		static const TCHAR* ToastResourceNames[] = {
			TEXT("Rock"), TEXT("Coal"), TEXT("Copper"), TEXT("Iron"),
			TEXT("Silver"), TEXT("Gold"), TEXT("Diamond"), TEXT("Adamantium")
		};
		for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
		{
			if (AOreDealTablePlayerController* PC = Cast<AOreDealTablePlayerController>(It->Get()))
			{
				PC->ClientShowSaleToast(ToastResourceNames[Resource], Count);
			}
		}
	}
}

APlayerState* UOreDealTurnBridge::GetNextTurnPlayer(AActor* CardDeck, APlayerState* CurrentPlayer)
{
	UWorld* World = IsValid(CardDeck) ? CardDeck->GetWorld() : nullptr;
	AGameStateBase* GameState = World ? World->GetGameState() : nullptr;
	if (!GameState || GameState->PlayerArray.IsEmpty()) return nullptr;
	const TArray<TObjectPtr<APlayerState>>& Players = GameState->PlayerArray;

	// Join order fallback (the previous behaviour) if anyone is not seated yet.
	const int32 JoinIndex = Players.IndexOfByKey(CurrentPlayer);
	APlayerState* JoinOrderNext = Players[(JoinIndex + 1) % Players.Num()];

	// The deck sits at the table centre. Sort players by their angle around it so the turn passes to
	// the neighbouring seat instead of jumping across the table.
	const FVector Centre = CardDeck->GetActorLocation();
	TArray<TPair<float, APlayerState*>> Seated;
	for (APlayerState* Player : Players)
	{
		const APawn* Pawn = Player ? Player->GetPawn() : nullptr;
		if (!Pawn) return JoinOrderNext;
		const FVector Offset = Pawn->GetActorLocation() - Centre;
		float Angle = FMath::RadiansToDegrees(FMath::Atan2(Offset.Y, Offset.X));
		if (Angle < 0.0f) Angle += 360.0f;
		Seated.Emplace(Angle, Player);
	}
	Seated.Sort([](const TPair<float, APlayerState*>& A, const TPair<float, APlayerState*>& B) { return A.Key < B.Key; });
	for (int32 Index = 0; Index < Seated.Num(); ++Index)
		if (Seated[Index].Value == CurrentPlayer) return Seated[(Index + 1) % Seated.Num()].Value;
	return Seated[0].Value;
}

bool UOreDealTurnBridge::ExecutePlantCard(AActor* Board, APlayerState* Player, int32 Resource, int32 DesiredWagonIndex, int32& OutPlacedWagonIndex)
{
	OutPlacedWagonIndex = INDEX_NONE;
	if (!IsValid(Board) || !IsValid(Player) || Resource < 0 || Resource >= 8) return false;

	TArray<int32> Types, Counts;
	if (!ReadWagonArrays(Board, Types, Counts)) return false;
	const int32 NumSlots = FMath::Min(Types.Num(), Counts.Num());
	if (NumSlots <= 0) return false;

	// 규칙 1: 패에 있는 카드와 슬롯 위에 있는 카드가 일치하면 알아서 똑같은 카드의 슬롯으로 자동 지정
	// 단, 그 슬롯이 최대 스택(DA_CardInfo, 기본 10장)에 도달했으면 더 쌓지 않는다.
	const int32 MaxStack = TurnBridgeMaxStack(Board, Resource);
	for (int32 I = 0; I < NumSlots; ++I)
	{
		if (Counts[I] > 0 && Types[I] == Resource)
		{
			if (Counts[I] >= MaxStack)
			{
				// 가득 찬 슬롯을 직접 골랐으면 막고 안내한다. 다른 슬롯을 골랐으면 아래 규칙 2로 그 슬롯에 놓는다.
				if (FMath::Clamp(DesiredWagonIndex, 0, NumSlots - 1) == I)
				{
					if (AOreDealTablePlayerController* PC = Cast<AOreDealTablePlayerController>(Player->GetPlayerController()))
					{
						PC->ClientReceiveChat(TEXT("보호"), FString::Printf(TEXT("마차 한 칸에는 최대 %d장까지 실을 수 있습니다. 상점에서 판매하거나 다른 칸을 고르세요."), MaxStack));
						PC->ClientPlayProtectedCardFeedback(I);
					}
					return false;
				}
				break;
			}
			Counts[I] += 1;
			WriteWagonArrays(Board, Types, Counts);
			OutPlacedWagonIndex = I;
			if (UFunction* UpdateVisual = Board->FindFunction(TEXT("UpdateVisual")))
			{
				Board->ProcessEvent(UpdateVisual, nullptr);
			}
			Board->ForceNetUpdate();
			Player->ForceNetUpdate();
			return true;
		}
	}

	// 규칙 2: 동일 카드가 없는 경우, 지정 슬롯 또는 빈 슬롯으로 배치
	DesiredWagonIndex = FMath::Clamp(DesiredWagonIndex, 0, NumSlots - 1);
	int32 TargetSlot = DesiredWagonIndex;

	if (Counts[DesiredWagonIndex] > 0)
	{
		// 규칙 3: 자원 낭비 보호제 (1장 보호 규칙)
		const int32 OldCount = Counts[DesiredWagonIndex];
		if (OldCount == 1 && !CanSellSingleCardSlotInTurnBridge(Counts, DesiredWagonIndex))
		{
			// 목표 슬롯이 1장 보호 대상임. 빈 슬롯이 있으면 빈 슬롯으로 자동 우회하여 자원 낭비 방지
			int32 EmptySlot = INDEX_NONE;
			for (int32 I = 0; I < NumSlots; ++I)
			{
				if (Counts[I] <= 0)
				{
					EmptySlot = I;
					break;
				}
			}

			if (EmptySlot != INDEX_NONE)
			{
				TargetSlot = EmptySlot;
			}
			else
			{
				// 빈 슬롯도 없고, 해당 마차가 보호 대상이면 덮어쓰기/파쇄 불가
				if (AOreDealTablePlayerController* PC = Cast<AOreDealTablePlayerController>(Player->GetPlayerController()))
				{
					PC->ClientReceiveChat(TEXT("보호"), TEXT("자원 낭비 보호: 1장만 실린 마차는 다른 마차가 2장 이상일 때 버리거나 팔 수 없습니다."));
					PC->ClientPlayProtectedCardFeedback(DesiredWagonIndex);
				}
				return false;
			}
		}
	}

	const int32 OldResource = (TargetSlot < Types.Num()) ? Types[TargetSlot] : INDEX_NONE;
	const int32 OldCount = (TargetSlot < Counts.Num()) ? Counts[TargetSlot] : 0;

	// 기존 슬롯에 다른 카드가 있던 경우: 판매 또는 광물 파쇄 정산 및 나이아가라 이펙트
	if (OldCount > 0 && OldResource >= 0 && OldResource != Resource)
	{
		const int32 Reward = AOreDealTablePlayerController::CalculateSaleReward(OldResource, OldCount, Board);
		if (Reward > 0)
		{
			AddPlayerGold(Player, Reward);
			AOreDealTablePlayerController::BroadcastWagonEffect(Board->GetWorld(), Board, TargetSlot, EOreDealSlotEffect::CoinBurst);
			BroadcastSaleToast(Board->GetWorld(), OldResource, OldCount);
		}
		else
		{
			// 최소 개수 미충족: 0G 광물 파쇄
			AOreDealTablePlayerController::BroadcastWagonEffect(Board->GetWorld(), Board, TargetSlot, EOreDealSlotEffect::MineralShatter);
		}

		if (AOreDealAuctionBroker* Broker = AOreDealAuctionBroker::Find(Board))
		{
			Broker->AddToDiscardPile(OldResource, OldCount);
		}
	}

	// 새 카드 적재
	Types[TargetSlot] = Resource;
	Counts[TargetSlot] = 1;

	WriteWagonArrays(Board, Types, Counts);
	OutPlacedWagonIndex = TargetSlot;

	if (UFunction* UpdateVisual = Board->FindFunction(TEXT("UpdateVisual")))
	{
		Board->ProcessEvent(UpdateVisual, nullptr);
	}
	Board->ForceNetUpdate();
	Player->ForceNetUpdate();
	return true;
}
