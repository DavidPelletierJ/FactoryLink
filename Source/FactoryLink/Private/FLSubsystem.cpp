#include "FLSubsystem.h"
#include "FactoryLinkModule.h"
#include "Buildables/FGBuildable.h"
#include "Net/UnrealNetwork.h"
#include "Subsystem/SubsystemActorManager.h"

AFLSubsystem::AFLSubsystem()
{
	ReplicationPolicy = ESubsystemReplicationPolicy::SpawnOnServer_Replicate;
	// Every player needs the names, wherever they are on the map.
	bAlwaysRelevant = true;
}

void AFLSubsystem::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AFLSubsystem, Names);
}

AFLSubsystem* AFLSubsystem::Get(const UWorld* World)
{
	USubsystemActorManager* Manager = World ? World->GetSubsystem<USubsystemActorManager>() : nullptr;
	return Manager ? Manager->GetSubsystemActor<AFLSubsystem>() : nullptr;
}

void AFLSubsystem::PreSaveGame_Implementation(int32 SaveVersion, int32 GameVersion)
{
	// Forget the names of buildings that were dismantled.
	const int32 Removed = Names.RemoveAll([](const FFLNameEntry& Entry) { return !IsValid(Entry.Building); });
	if (Removed > 0)
	{
		bLookupDirty = true;
	}
}

void AFLSubsystem::PostLoadGame_Implementation(int32 SaveVersion, int32 GameVersion)
{
	Names.RemoveAll([](const FFLNameEntry& Entry) { return !IsValid(Entry.Building) || Entry.Name.IsEmpty(); });
	bLookupDirty = true;
	UE_LOG(LogFactoryLink, Log, TEXT("Loaded %d building names"), Names.Num());
}

void AFLSubsystem::RebuildLookup() const
{
	Lookup.Reset();
	for (int32 Index = 0; Index < Names.Num(); ++Index)
	{
		if (Names[Index].Building)
		{
			Lookup.Add(Names[Index].Building.Get(), Index);
		}
	}
	bLookupDirty = false;
}

FString AFLSubsystem::FindName(const AFGBuildable* Building) const
{
	if (!Building || Names.Num() == 0)
	{
		return FString();
	}
	if (bLookupDirty)
	{
		RebuildLookup();
	}
	const int32* Index = Lookup.Find(const_cast<AFGBuildable*>(Building));
	return Index && Names.IsValidIndex(*Index) ? Names[*Index].Name : FString();
}

void AFLSubsystem::SetName(AFGBuildable* Building, const FString& InName)
{
	if (!HasAuthority() || !IsValid(Building))
	{
		return;
	}
	FString Name = InName.TrimStartAndEnd().Left(MaxNameLength);
	const int32 Existing = Names.IndexOfByPredicate([Building](const FFLNameEntry& Entry) { return Entry.Building == Building; });
	if (Name.IsEmpty())
	{
		if (Existing != INDEX_NONE)
		{
			Names.RemoveAt(Existing);
		}
	}
	else if (Existing != INDEX_NONE)
	{
		Names[Existing].Name = Name;
	}
	else
	{
		FFLNameEntry& Entry = Names.AddDefaulted_GetRef();
		Entry.Building = Building;
		Entry.Name = Name;
	}
	bLookupDirty = true;
	ForceNetUpdate();
	OnNamesChanged.Broadcast();
}

void AFLSubsystem::OnRep_Names()
{
	bLookupDirty = true;
	OnNamesChanged.Broadcast();
}
