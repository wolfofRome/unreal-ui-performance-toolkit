// Copyright (c) 2026 Vladyslav Guba. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ThreadSafeStateActor.generated.h"

/** A snapshot of simulation state that may be produced off the game thread. */
USTRUCT(BlueprintType)
struct FVehicleStateSnapshot
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "State")
	FTransform Transform = FTransform::Identity;

	UPROPERTY(BlueprintReadWrite, Category = "State")
	float Speed = 0.0f;

	UPROPERTY(BlueprintReadWrite, Category = "State")
	float LeanAngle = 0.0f;
};

/**
 * Example actor whose state can be pushed from any thread but is always applied on the game thread.
 *
 * The problem: a physics substep callback, an async simulation task, or a network receive thread
 * may compute new state and want to push it to the actor. Mutating UObject/AActor state, firing
 * delegates, or touching components from a worker thread is a data race and a classic source of
 * intermittent crashes.
 *
 * The pattern: ApplyState() checks IsInGameThread(). If it is already on the game thread it does
 * the work directly; otherwise it re-dispatches itself to the game thread via AsyncTask and
 * returns. Callers do not need to know or care which thread they are on - the safety lives in one
 * place. See README "Thread-Safe State Dispatch".
 */
UCLASS()
class UIPERFORMANCETOOLKIT_API AThreadSafeStateActor : public AActor
{
	GENERATED_BODY()

public:
	/**
	 * Push new state. Safe to call from ANY thread; the actual apply always runs on the game thread.
	 */
	void ApplyState(const FVehicleStateSnapshot& InState);

	UFUNCTION(BlueprintPure, Category = "State")
	const FVehicleStateSnapshot& GetState() const { return CurrentState; }

protected:
	/** Game-thread-only: do the real work (move components, broadcast, etc.). */
	UFUNCTION(BlueprintImplementableEvent, Category = "State")
	void OnStateApplied(const FVehicleStateSnapshot& NewState);

private:
	FVehicleStateSnapshot CurrentState;
};
