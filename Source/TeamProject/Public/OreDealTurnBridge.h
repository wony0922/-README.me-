#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "OreDealTurnBridge.generated.h"

/** Server-side bridge for advancing the legacy table game's four turn stages. */
UCLASS()
class TEAMPROJECT_API UOreDealTurnBridge : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Advances the replicated TurnPhaseIndex on the card deck. Returns true only
	 *  when stage four was completed and the caller may advance the active player.
	 */
	UFUNCTION(BlueprintCallable, Category="Ore Deal|Turn")
	static bool CompleteCurrentTurnStage(AActor* CardDeck);

	UFUNCTION(BlueprintPure, Category="Ore Deal|Turn")
	static bool CanPlaceInCurrentTurnStage(AActor* CardDeck, APlayerState* Player, bool bFromReveal);

	UFUNCTION(BlueprintCallable, Category="Ore Deal|Turn")
	static void RecordMandatoryHandPlacement(AActor* CardDeck, APlayerState* Player);

	/** Returns the localized HUD prompt for the current legacy turn stage. */
	UFUNCTION(BlueprintPure, Category="Ore Deal|Turn")
	static FText GetTurnStageLabel(AActor* CardDeck);

	/** Plants a card onto a board with auto-matching, 1-card waste protection, sale/shatter settlement, and Niagara effects. */
	/** Next turn player going around the table (by seat angle around the card deck), not by join order.
	 *  Seats 0/1 face each other and 2/3 face each other, so this gives 0 -> 2 -> 1 -> 3. */
	UFUNCTION(BlueprintPure, Category="Ore Deal|Turn")
	static APlayerState* GetNextTurnPlayer(AActor* CardDeck, APlayerState* CurrentPlayer);

	UFUNCTION(BlueprintCallable, Category="Ore Deal|Turn")
	static bool ExecutePlantCard(AActor* Board, APlayerState* Player, int32 Resource, int32 DesiredWagonIndex, int32& OutPlacedWagonIndex);
};
