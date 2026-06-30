// Copyright (c) 2026 Vladyslav Guba. Licensed under the MIT License.

#include "Threading/ThreadSafeStateActor.h"
#include "Async/TaskGraphInterfaces.h"
#include "Async/Async.h"

void AThreadSafeStateActor::ApplyState(const FVehicleStateSnapshot& InState)
{
	// If we are off the game thread, bounce the call onto it and return. The captured copy of
	// InState keeps the data alive until the task runs; TWeakObjectPtr guards against the actor
	// being destroyed before the task is serviced.
	if (!IsInGameThread())
	{
		TWeakObjectPtr<AThreadSafeStateActor> WeakThis(this);
		AsyncTask(ENamedThreads::GameThread, [WeakThis, InState]()
		{
			if (AThreadSafeStateActor* StrongThis = WeakThis.Get())
			{
				StrongThis->ApplyState(InState);
			}
		});
		return;
	}

	// --- Game thread from here down: safe to touch UObject state and fire events. ---
	CurrentState = InState;
	OnStateApplied(CurrentState);
}
