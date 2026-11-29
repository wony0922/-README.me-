#include "OreDealMenuFlow.h"

#include "Blueprint/WidgetLayoutLibrary.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "LevelSequenceActor.h"
#include "LevelSequencePlayer.h"
#include "TimerManager.h"

void UOreDealMenuFlow::PlayHostEnterThenOpenLevel(UObject* WorldContextObject, FName LevelName, const FString& Options)
{
	UWorld* World = WorldContextObject ? WorldContextObject->GetWorld() : nullptr;
	if (!World) return;

	ALevelSequenceActor* EnterSequence = nullptr;
	for (TActorIterator<ALevelSequenceActor> It(World); It; ++It)
		if (It->ActorHasTag(TEXT("HostEnterSequence"))) { EnterSequence = *It; break; }
	ULevelSequencePlayer* Player = EnterSequence ? EnterSequence->GetSequencePlayer() : nullptr;
	if (!Player)
	{
		UGameplayStatics::OpenLevel(World, LevelName, true, Options);
		return;
	}
	if (Player->IsPlaying()) return; // already entering (double click)

	// Menu out of the way; the camera move is not interactive.
	UWidgetLayoutLibrary::RemoveAllWidgets(World);
	if (APlayerController* PC = World->GetFirstPlayerController())
	{
		PC->SetInputMode(FInputModeGameOnly());
		PC->bShowMouseCursor = false;
	}

	Player->Play();
	const float Duration = FMath::Max(0.1f, static_cast<float>(Player->GetDuration().AsSeconds()));
	FTimerHandle Handle;
	TWeakObjectPtr<UWorld> WeakWorld(World);
	World->GetTimerManager().SetTimer(Handle, FTimerDelegate::CreateLambda([WeakWorld, LevelName, Options]()
	{
		if (UWorld* TargetWorld = WeakWorld.Get()) UGameplayStatics::OpenLevel(TargetWorld, LevelName, true, Options);
	}), Duration, false);
}
