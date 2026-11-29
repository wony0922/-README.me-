#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "OreDealMenuFlow.generated.h"

/** Main menu helpers called from WBP_MainMenu. */
UCLASS()
class TEAMPROJECT_API UOreDealMenuFlow : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * "방 만들기": hides the menu, plays the level's HostEnterSequence (camera rushes to the saloon
	 * doors, they swing open, the screen fades to white) and then opens LevelName with Options.
	 * Without that sequence actor it opens the level right away.
	 */
	UFUNCTION(BlueprintCallable, Category = "Ore Deal|Menu", meta = (WorldContext = "WorldContextObject"))
	static void PlayHostEnterThenOpenLevel(UObject* WorldContextObject, FName LevelName, const FString& Options);
};
