#include "FLRemote.h"
#include "FactoryLinkModule.h"
#include "FLCatalog.h"
#include "FLClient.h"
#include "FLSubsystem.h"
#include "FGCharacterPlayer.h"
#include "FGHUD.h"
#include "FGPlayerController.h"
#include "FGUseableInterface.h"
#include "Buildables/FGBuildable.h"
#include "Buildables/FGBuildableFactory.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"
#include "UI/FGInteractWidget.h"

namespace
{
	UFLRemoteCallObject* GetRemote(APlayerController* Controller)
	{
		AFGPlayerController* FGController = Cast<AFGPlayerController>(Controller);
		return FGController ? FGController->GetRemoteCallObjectOfClass<UFLRemoteCallObject>() : nullptr;
	}

	/** Pause messages are sent in pieces, so pausing a group of thousands doesn't make one huge network message. */
	constexpr int32 PauseBatchSize = 200;
}

// ---------------------------------------------------------------------------------------------------------------------
// Player side

bool FFLActions::OpenWindow(APlayerController* Controller, AFGBuildable* Building)
{
	if (!Controller || !IsValid(Building))
	{
		return false;
	}
	// The game opens a building's window through the HUD; the window itself tells the server who is looking at it.
	AFGHUD* HUD = Cast<AFGHUD>(Controller->GetHUD());
	const TSubclassOf<UFGInteractWidget> WidgetClass = Building->GetInteractWidgetClass();
	if (HUD && WidgetClass)
	{
		HUD->OpenInteractUI(WidgetClass, Building);
		UE_LOG(LogFactoryLink, Verbose, TEXT("Opened %s for %s"), *WidgetClass->GetName(), *Building->GetName());
		return true;
	}

	// No window class: use the building the way the use key would.
	AFGCharacterPlayer* Character = Cast<AFGCharacterPlayer>(Controller->GetPawn());
	if (Character && Building->GetClass()->ImplementsInterface(UFGUseableInterface::StaticClass()))
	{
		FUseState State;
		State.SetUseState(UFGUseState_Valid::StaticClass());
		State.UseLocation = Building->GetActorLocation();
		IFGUseableInterface::Execute_OnUse(Building, Character, State);
		UE_LOG(LogFactoryLink, Log, TEXT("Used %s (it has no window class)"), *Building->GetName());
		return true;
	}
	UE_LOG(LogFactoryLink, Warning, TEXT("Could not open %s (HUD %s, window class %s)"), *Building->GetName(),
		HUD ? TEXT("found") : TEXT("missing"), WidgetClass ? *WidgetClass->GetName() : TEXT("none"));
	return false;
}

void FFLActions::Teleport(APlayerController* Controller, AFGBuildable* Building)
{
	if (!Controller || !IsValid(Building))
	{
		return;
	}
	if (Controller->HasAuthority())
	{
		ServerTeleport(Cast<AFGCharacterPlayer>(Controller->GetPawn()), Building);
	}
	else if (UFLRemoteCallObject* Remote = GetRemote(Controller))
	{
		Remote->Server_Teleport(Building);
	}
}

void FFLActions::SetPaused(APlayerController* Controller, const TArray<AFGBuildable*>& Buildings, bool bPaused)
{
	if (!Controller || Buildings.Num() == 0)
	{
		return;
	}
	if (Controller->HasAuthority())
	{
		ServerSetPaused(Buildings, bPaused);
		return;
	}
	UFLRemoteCallObject* Remote = GetRemote(Controller);
	if (!Remote)
	{
		return;
	}
	for (int32 Start = 0; Start < Buildings.Num(); Start += PauseBatchSize)
	{
		const int32 Count = FMath::Min(PauseBatchSize, Buildings.Num() - Start);
		Remote->Server_SetPaused(TArray<AFGBuildable*>(Buildings.GetData() + Start, Count), bPaused);
	}
}

void FFLActions::Rename(APlayerController* Controller, AFGBuildable* Building, const FString& Name)
{
	if (!Controller || !IsValid(Building))
	{
		return;
	}
	if (Controller->HasAuthority())
	{
		ServerRename(Building, Name);
	}
	else if (UFLRemoteCallObject* Remote = GetRemote(Controller))
	{
		Remote->Server_Rename(Building, Name.Left(AFLSubsystem::MaxNameLength));
	}
}

// ---------------------------------------------------------------------------------------------------------------------
// Server side

bool FFLActions::ServerTeleport(AFGCharacterPlayer* Character, AFGBuildable* Building)
{
	if (!IsValid(Character) || !IsValid(Building) || !Character->HasAuthority() || Character->IsDrivingVehicle())
	{
		return false;
	}
	UWorld* World = Character->GetWorld();
	FVector Origin, Extent;
	Building->GetActorBounds(true, Origin, Extent, false);
	if (Extent.IsNearlyZero())
	{
		Origin = Building->GetActorLocation();
		Extent = FVector(200.f);
	}
	const UCapsuleComponent* Capsule = Character->GetCapsuleComponent();
	const float HalfHeight = Capsule ? Capsule->GetScaledCapsuleHalfHeight() : 90.f;
	const float Radius = Capsule ? Capsule->GetScaledCapsuleRadius() : 35.f;

	FCollisionQueryParams Params(SCENE_QUERY_STAT(FactoryLinkTeleport), false, Character);
	const FVector Forward = Building->GetActorForwardVector().GetSafeNormal2D();
	const FVector Right = Building->GetActorRightVector().GetSafeNormal2D();
	const FVector Sides[] = { Forward, -Forward, Right, -Right };

	// Stand beside the building, on whatever floor is there, looking at it.
	for (const FVector& Side : Sides)
	{
		if (Side.IsNearlyZero())
		{
			continue;
		}
		const float Reach = FMath::Abs(Side.X) * Extent.X + FMath::Abs(Side.Y) * Extent.Y + Radius + 120.f;
		const FVector Spot = Origin + Side * Reach;
		FHitResult Hit;
		const FVector TraceStart(Spot.X, Spot.Y, Origin.Z + Extent.Z);
		const FVector TraceEnd(Spot.X, Spot.Y, Origin.Z - Extent.Z - 800.f);
		if (!World->LineTraceSingleByChannel(Hit, TraceStart, TraceEnd, ECC_Visibility, Params) || Hit.ImpactNormal.Z < 0.6f)
		{
			continue;
		}
		const FVector Location = Hit.ImpactPoint + FVector(0.f, 0.f, HalfHeight + 5.f);
		const FRotator Facing(0.f, (Origin - Location).Rotation().Yaw, 0.f);
		if (Character->TeleportTo(Location, Facing, true) && Character->TeleportTo(Location, Facing))
		{
			if (APlayerController* Controller = Cast<APlayerController>(Character->GetController()))
			{
				Controller->ClientSetRotation(Facing);
			}
			UE_LOG(LogFactoryLink, Log, TEXT("Teleported %s to %s"), *Character->GetName(), *Building->GetName());
			return true;
		}
	}

	// Nowhere to stand beside it: on top of it.
	const FVector Top = Origin + FVector(0.f, 0.f, Extent.Z + HalfHeight + 20.f);
	const bool bMoved = Character->TeleportTo(Top, FRotator(0.f, Character->GetActorRotation().Yaw, 0.f));
	UE_LOG(LogFactoryLink, Log, TEXT("Teleported %s on top of %s: %s"), *Character->GetName(), *Building->GetName(),
		bMoved ? TEXT("ok") : TEXT("blocked"));
	return bMoved;
}

void FFLActions::ServerSetPaused(const TArray<AFGBuildable*>& Buildings, bool bPaused)
{
	int32 Changed = 0;
	for (AFGBuildable* Building : Buildings)
	{
		AFGBuildableFactory* Factory = Cast<AFGBuildableFactory>(Building);
		if (!IsValid(Factory) || !Factory->HasAuthority() || FFLCatalog::GetStatus(Factory) == EFLStatus::None)
		{
			continue;
		}
		if (Factory->IsProductionPaused() != bPaused)
		{
			Factory->SetIsProductionPaused(bPaused);
			++Changed;
		}
	}
	UE_LOG(LogFactoryLink, Log, TEXT("%s %d buildings"), bPaused ? TEXT("Paused") : TEXT("Resumed"), Changed);
}

void FFLActions::ServerRename(AFGBuildable* Building, const FString& Name)
{
	if (AFLSubsystem* Subsystem = IsValid(Building) ? AFLSubsystem::Get(Building->GetWorld()) : nullptr)
	{
		Subsystem->SetName(Building, Name);
	}
}

// ---------------------------------------------------------------------------------------------------------------------
// Remote call object

void UFLRemoteCallObject::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UFLRemoteCallObject, mForceNetField_UFLRemoteCallObject);
}

void UFLRemoteCallObject::Server_Teleport_Implementation(AFGBuildable* Building)
{
	FFLActions::ServerTeleport(GetOwnerPlayerCharacter(), Building);
}

void UFLRemoteCallObject::Server_SetPaused_Implementation(const TArray<AFGBuildable*>& Buildings, bool bPaused)
{
	FFLActions::ServerSetPaused(Buildings, bPaused);
}

void UFLRemoteCallObject::Server_Rename_Implementation(AFGBuildable* Building, const FString& Name)
{
	FFLActions::ServerRename(Building, Name);
}

void UFLRemoteCallObject::Client_OpenPanel_Implementation()
{
	UFLClient::OpenPanelSoon(GetWorld());
}
