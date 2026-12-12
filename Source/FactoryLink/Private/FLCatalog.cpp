#include "FLCatalog.h"
#include "FactoryLinkModule.h"
#include "FGBuildableSubsystem.h"
#include "FGBuildingTagInterface.h"
#include "FGInventoryComponent.h"
#include "FGPowerInfoComponent.h"
#include "FGRecipe.h"
#include "FGTrainStationIdentifier.h"
#include "Buildables/FGBuildable.h"
#include "Buildables/FGBuildableAutomatedWorkBench.h"
#include "Buildables/FGBuildableCircuitSwitch.h"
#include "Buildables/FGBuildableDockingStation.h"
#include "Buildables/FGBuildableDroneStation.h"
#include "Buildables/FGBuildableFactory.h"
#include "Buildables/FGBuildableGenerator.h"
#include "Buildables/FGBuildableHubTerminal.h"
#include "Buildables/FGBuildableMAM.h"
#include "Buildables/FGBuildableManufacturer.h"
#include "Buildables/FGBuildablePipeReservoir.h"
#include "Buildables/FGBuildablePipelineAttachment.h"
#include "Buildables/FGBuildablePowerStorage.h"
#include "Buildables/FGBuildableRailroadStation.h"
#include "Buildables/FGBuildableResourceExtractor.h"
#include "Buildables/FGBuildableResourceExtractorBase.h"
#include "Buildables/FGBuildableResourceSink.h"
#include "Buildables/FGBuildableResourceSinkShop.h"
#include "Buildables/FGBuildableSpaceElevator.h"
#include "Buildables/FGBuildableStorage.h"
#include "Buildables/FGBuildableTrainPlatform.h"
#include "Buildables/FGBuildableTrainPlatformEmpty.h"
#include "Resources/FGExtractableResourceInterface.h"
#include "Resources/FGItemDescriptor.h"
#include "Resources/FGResourceDescriptor.h"
#include "UObject/ObjectKey.h"

#define LOCTEXT_NAMESPACE "FactoryLink"

namespace
{
	bool IsFluid(TSubclassOf<UFGItemDescriptor> Item)
	{
		if (!Item)
		{
			return false;
		}
		const EResourceForm Form = UFGItemDescriptor::GetForm(Item);
		return Form == EResourceForm::RF_LIQUID || Form == EResourceForm::RF_GAS;
	}

	TSubclassOf<UFGItemDescriptor> GetExtractedResource(const AFGBuildable* Building)
	{
		const AFGBuildableResourceExtractorBase* Extractor = Cast<AFGBuildableResourceExtractorBase>(Building);
		if (!Extractor)
		{
			return nullptr;
		}
		const TScriptInterface<IFGExtractableResourceInterface> Resource = Extractor->GetExtractableResource();
		if (!Resource.GetObject() || !Resource.GetInterface())
		{
			return nullptr;
		}
		return Resource.GetInterface()->GetResourceClass();
	}

	FText GetBuildingName(const AFGBuildable* Building)
	{
		if (const TSubclassOf<UFGItemDescriptor> Descriptor = Building->GetBuiltWithDescriptor())
		{
			const FText Name = UFGItemDescriptor::GetItemName(Descriptor);
			if (!Name.IsEmpty())
			{
				return Name;
			}
		}
		if (!Building->mDisplayName.IsEmpty())
		{
			return Building->mDisplayName;
		}
		const AFGBuildable* Defaults = Building->GetClass()->GetDefaultObject<AFGBuildable>();
		if (Defaults && !Defaults->mDisplayName.IsEmpty())
		{
			return Defaults->mDisplayName;
		}
		FString ClassName = Building->GetClass()->GetName();
		ClassName.RemoveFromStart(TEXT("Build_"));
		ClassName.RemoveFromEnd(TEXT("_C"));
		return FText::FromString(ClassName);
	}
}

// ---------------------------------------------------------------------------------------------------------------------
// Sorting buildings into tabs and groups

bool FFLCatalog::HasInteractWidget(UClass* Class)
{
	const AFGBuildable* Defaults = Class ? Class->GetDefaultObject<AFGBuildable>() : nullptr;
	return Defaults && !Defaults->mInteractWidgetSoftClass.IsNull();
}

FFLCatalog::FClassInfo FFLCatalog::Classify(UClass* Class)
{
	// Classes don't change while the game runs, so each is looked at once.
	static TMap<FObjectKey, FClassInfo> Cache;
	if (const FClassInfo* Found = Cache.Find(Class))
	{
		return *Found;
	}

	FClassInfo Info;
	const FString Name = Class->GetName();

	if (Class->IsChildOf(AFGBuildableHubTerminal::StaticClass()))
	{
		Info.Special = EFLSpecial::Hub;
		Info.Category = EFLCategory::Other;
	}
	else if (Class->IsChildOf(AFGBuildableMAM::StaticClass()))
	{
		Info.Special = EFLSpecial::Mam;
		Info.Category = EFLCategory::Other;
	}
	else if (Class->IsChildOf(AFGBuildableResourceSinkShop::StaticClass()))
	{
		Info.Special = EFLSpecial::Shop;
		Info.Category = EFLCategory::Other;
	}
	else if (Class->IsChildOf(AFGBuildableResourceSink::StaticClass()))
	{
		Info.Special = EFLSpecial::Sink;
		Info.Category = EFLCategory::Other;
	}
	else if (Class->IsChildOf(AFGBuildableSpaceElevator::StaticClass()))
	{
		Info.Special = EFLSpecial::SpaceElevator;
		Info.Category = EFLCategory::Other;
	}
	// The Craft Bench (Build_WorkBench, and Build_WorkBenchIntegrated inside the HUB) and the Equipment Workshop
	// (Build_Workshop) are plain buildables with a work bench component, not factories.
	else if (Name.StartsWith(TEXT("Build_Workshop")))
	{
		Info.Special = EFLSpecial::Workshop;
		Info.Category = EFLCategory::Other;
	}
	else if (Class->IsChildOf(AFGBuildableAutomatedWorkBench::StaticClass()) || Name.StartsWith(TEXT("Build_WorkBench")))
	{
		Info.Special = EFLSpecial::CraftBench;
		Info.Category = EFLCategory::Other;
	}
	else if (Class->IsChildOf(AFGBuildablePipelineAttachment::StaticClass())
		|| Class->IsChildOf(AFGBuildableTrainPlatformEmpty::StaticClass()))
	{
		// Pumps, valves and empty platforms: thousands of them, nothing to manage.
	}
	else if (Class->IsChildOf(AFGBuildableManufacturer::StaticClass()))
	{
		Info.Category = EFLCategory::Production;
	}
	else if (Class->IsChildOf(AFGBuildableResourceExtractorBase::StaticClass()))
	{
		Info.Category = EFLCategory::Extraction;
	}
	else if (Class->IsChildOf(AFGBuildableGenerator::StaticClass())
		|| Class->IsChildOf(AFGBuildablePowerStorage::StaticClass())
		|| Class->IsChildOf(AFGBuildableCircuitSwitch::StaticClass()))
	{
		Info.Category = EFLCategory::Power;
	}
	else if (Class->IsChildOf(AFGBuildableStorage::StaticClass())
		|| Class->IsChildOf(AFGBuildablePipeReservoir::StaticClass()))
	{
		Info.Category = EFLCategory::Storage;
	}
	else if (Class->IsChildOf(AFGBuildableTrainPlatform::StaticClass())
		|| Class->IsChildOf(AFGBuildableDroneStation::StaticClass())
		|| Class->IsChildOf(AFGBuildableDockingStation::StaticClass()))
	{
		Info.Category = EFLCategory::Logistics;
	}
	else if (Class->IsChildOf(AFGBuildableFactory::StaticClass()))
	{
		// Anything else with a window, modded machines included.
		Info.Category = EFLCategory::Other;
	}

	// Only buildings with a window to open are listed, and AWESOME Sinks (no window, but worth seeing).
	if (Info.Category != EFLCategory::Count && Info.Special == EFLSpecial::None && !HasInteractWidget(Class)
		&& !Class->IsChildOf(AFGBuildableResourceSink::StaticClass()))
	{
		Info.Category = EFLCategory::Count;
	}

	Cache.Add(Class, Info);
	return Info;
}

namespace
{
	/**
	 * The HUB's built-in parts (its burners, storage box, Craft Bench and terminal) are never built on their own, so
	 * they have no icon: borrow the one of the stand-alone building (or of the HUB itself).
	 */
	UTexture2D* GetFallbackIcon(const UClass* BuildingClass)
	{
		static const TCHAR* const Fallbacks[][2] =
		{
			{ TEXT("Build_GeneratorIntegratedBiomass"), TEXT("/Game/FactoryGame/Buildable/Factory/GeneratorBiomass/Desc_GeneratorBiomass_Automated.Desc_GeneratorBiomass_Automated_C") },
			{ TEXT("Build_StorageIntegrated"), TEXT("/Game/FactoryGame/Buildable/Factory/StoragePlayer/Desc_StoragePlayer.Desc_StoragePlayer_C") },
			{ TEXT("Build_WorkBenchIntegrated"), TEXT("/Game/FactoryGame/Buildable/Factory/WorkBench/Desc_WorkBench.Desc_WorkBench_C") },
			{ TEXT("Build_HubTerminal"), TEXT("/Game/FactoryGame/Buildable/Factory/TradingPost/Desc_TradingPost.Desc_TradingPost_C") },
		};
		static TMap<const UClass*, TWeakObjectPtr<UTexture2D>> Cache;
		// The icon can be unloaded with the world it was used in: look it up again then.
		const TWeakObjectPtr<UTexture2D>* Found = Cache.Find(BuildingClass);
		if (Found && Found->IsValid())
		{
			return Found->Get();
		}
		UTexture2D* Icon = nullptr;
		const FString Name = BuildingClass->GetName();
		for (const auto& Pair : Fallbacks)
		{
			if (Name.StartsWith(Pair[0]))
			{
				if (UClass* Descriptor = LoadObject<UClass>(nullptr, Pair[1]))
				{
					Icon = UFGItemDescriptor::GetSmallIcon(TSubclassOf<UFGItemDescriptor>(Descriptor));
				}
				if (!Icon)
				{
					UE_LOG(LogFactoryLink, Warning, TEXT("No fallback icon for %s (%s)"), *Name, Pair[1]);
				}
				break;
			}
		}
		Cache.Add(BuildingClass, Icon);
		return Icon;
	}
}

void FFLCatalog::Build(UWorld* World, const FVector& ViewerLocation, FFLSnapshot& Out)
{
	const double StartTime = FPlatformTime::Seconds();
	Out = FFLSnapshot();

	AFGBuildableSubsystem* Subsystem = World ? AFGBuildableSubsystem::Get(World) : nullptr;
	if (!Subsystem)
	{
		return;
	}

	TMap<TPair<UClass*, UClass*>, int32> GroupIndex;
	double SpecialDistance[(int32)EFLSpecial::Count];
	for (double& Distance : SpecialDistance)
	{
		Distance = TNumericLimits<double>::Max();
	}

	for (AFGBuildable* Building : Subsystem->GetAllBuildablesRef())
	{
		if (!IsValid(Building))
		{
			continue;
		}
		UClass* Class = Building->GetClass();
		const FClassInfo Info = Classify(Class);

		if (Info.Special != EFLSpecial::None)
		{
			const double Distance = FVector::DistSquared(Building->GetActorLocation(), ViewerLocation);
			if (Distance < SpecialDistance[(int32)Info.Special])
			{
				SpecialDistance[(int32)Info.Special] = Distance;
				Out.Specials[(int32)Info.Special] = Building;
			}
		}
		if (Info.Category == EFLCategory::Count)
		{
			continue;
		}

		UClass* SubKey = nullptr;
		if (Info.Category == EFLCategory::Production)
		{
			if (const AFGBuildableManufacturer* Manufacturer = Cast<AFGBuildableManufacturer>(Building))
			{
				SubKey = Manufacturer->GetCurrentRecipe();
			}
		}
		else if (Info.Category == EFLCategory::Extraction)
		{
			SubKey = GetExtractedResource(Building);
		}

		const TPair<UClass*, UClass*> Key(Class, SubKey);
		int32* Index = GroupIndex.Find(Key);
		if (!Index)
		{
			TSharedPtr<FFLGroup> Group = MakeShared<FFLGroup>();
			Group->Category = Info.Category;
			Group->BuildableClass = Class;
			if (Info.Category == EFLCategory::Production)
			{
				Group->Recipe = SubKey;
			}
			else if (Info.Category == EFLCategory::Extraction)
			{
				Group->Resource = SubKey;
			}
			Index = &GroupIndex.Add(Key, Out.Groups.Add(Group));
		}
		Out.Groups[*Index]->Members.Add(Building);
		Out.MachineCount++;
		Out.CountByCategory[(int32)Info.Category]++;
	}
	Out.CountByCategory[(int32)EFLCategory::All] = Out.MachineCount;

	// Names and icons, once per group.
	for (const TSharedPtr<FFLGroup>& Group : Out.Groups)
	{
		const AFGBuildable* First = Group->Members[0].Get();
		Group->Title = GetBuildingName(First);
		const TSubclassOf<UFGItemDescriptor> BuildingDescriptor = First->GetBuiltWithDescriptor();
		UTexture2D* Icon = BuildingDescriptor ? UFGItemDescriptor::GetSmallIcon(BuildingDescriptor) : nullptr;
		if (!Icon)
		{
			Icon = GetFallbackIcon(First->GetClass());
		}

		if (Group->Category == EFLCategory::Production)
		{
			const TSubclassOf<UFGRecipe> Recipe = Group->Recipe.Get();
			if (Recipe)
			{
				Group->Detail = UFGRecipe::GetRecipeName(Recipe);
				const TArray<FItemAmount> Products = UFGRecipe::GetProducts(Recipe);
				if (Products.Num() > 0 && Products[0].ItemClass)
				{
					if (UTexture2D* ProductIcon = UFGItemDescriptor::GetSmallIcon(Products[0].ItemClass))
					{
						Icon = ProductIcon;
					}
				}
			}
			else
			{
				Group->Detail = LOCTEXT("NoRecipeDetail", "No recipe set");
			}
			Group->bPausable = true;
		}
		else if (Group->Category == EFLCategory::Extraction)
		{
			const TSubclassOf<UFGItemDescriptor> Resource = Group->Resource.Get();
			if (Resource)
			{
				Group->Detail = UFGItemDescriptor::GetItemName(Resource);
				if (UTexture2D* ResourceIcon = UFGItemDescriptor::GetSmallIcon(Resource))
				{
					Icon = ResourceIcon;
				}
			}
			Group->bPausable = true;
		}
		else if (Group->Category == EFLCategory::Power)
		{
			Group->bPausable = First->IsA<AFGBuildableGenerator>();
		}

		Group->bHasWindow = !First->IsA<AFGBuildableResourceSink>() || HasInteractWidget(First->GetClass());
		Group->Icon = Icon;
		Group->SearchText = (Group->Title.ToString() + TEXT(" ") + Group->Detail.ToString()).ToLower();
	}

	Out.Groups.Sort([](const TSharedPtr<FFLGroup>& A, const TSharedPtr<FFLGroup>& B)
	{
		if (A->Category != B->Category)
		{
			return A->Category < B->Category;
		}
		const int32 TitleOrder = A->Title.CompareTo(B->Title);
		if (TitleOrder != 0)
		{
			return TitleOrder < 0;
		}
		return A->Detail.CompareTo(B->Detail) < 0;
	});

	Out.BuildMilliseconds = (FPlatformTime::Seconds() - StartTime) * 1000.0;
	UE_LOG(LogFactoryLink, Log, TEXT("Listed %d buildings in %d groups (of %d buildables) in %.2f ms"),
		Out.MachineCount, Out.Groups.Num(), Subsystem->GetAllBuildablesRef().Num(), Out.BuildMilliseconds);
}

// ---------------------------------------------------------------------------------------------------------------------
// Live state of one building (only asked for the rows on screen)

EFLStatus FFLCatalog::GetStatus(const AFGBuildable* Building)
{
	if (const AFGBuildablePowerStorage* Battery = Cast<AFGBuildablePowerStorage>(Building))
	{
		switch (Battery->GetBatteryStatus())
		{
		case EBatteryStatus::BS_PowerIn: return EFLStatus::Charging;
		case EBatteryStatus::BS_PowerOut: return EFLStatus::Discharging;
		case EBatteryStatus::BS_IdleFull: return EFLStatus::Full;
		case EBatteryStatus::BS_IdleEmpty: return EFLStatus::Empty;
		default: return EFLStatus::Idle;
		}
	}
	const AFGBuildableFactory* Factory = Cast<AFGBuildableFactory>(Building);
	const bool bProduces = Factory && (Building->IsA<AFGBuildableManufacturer>()
		|| Building->IsA<AFGBuildableResourceExtractorBase>() || Building->IsA<AFGBuildableGenerator>()
		|| Building->IsA<AFGBuildableResourceSink>());
	if (!bProduces)
	{
		return EFLStatus::None;
	}
	if (Factory->IsProductionPaused())
	{
		return EFLStatus::Paused;
	}
	if (const AFGBuildableManufacturer* Manufacturer = Cast<AFGBuildableManufacturer>(Factory))
	{
		if (!Manufacturer->GetCurrentRecipe())
		{
			return EFLStatus::NoRecipe;
		}
	}
	if (Factory->IsProducing())
	{
		// Fuelled and ready, but its grid takes nothing from it (no consumers, or other generators cover them).
		if (const AFGBuildableGenerator* Generator = Cast<AFGBuildableGenerator>(Factory))
		{
			float Produced = 0.f, Capacity = 0.f;
			if (GetGeneratorPower(Generator, Produced, Capacity) && Produced <= 0.f && Capacity > 0.f)
			{
				return EFLStatus::NoDemand;
			}
		}
		return EFLStatus::Running;
	}
	if (!Factory->IsA<AFGBuildableGenerator>() && Factory->GetPowerInfo() && !Factory->HasPower())
	{
		return EFLStatus::NoPower;
	}
	return EFLStatus::Idle;
}

float FFLCatalog::GetProductivity(const AFGBuildable* Building)
{
	// Generators: how much of their capacity the grid is drawing.
	if (const AFGBuildableGenerator* Generator = Cast<AFGBuildableGenerator>(Building))
	{
		return FMath::Clamp(Generator->GetLoadPercentage(), 0.f, 1.f);
	}
	const AFGBuildableFactory* Factory = Cast<AFGBuildableFactory>(Building);
	if (!Factory || !(Factory->IsA<AFGBuildableManufacturer>() || Factory->IsA<AFGBuildableResourceExtractorBase>()))
	{
		return -1.f;
	}
	return Factory->GetProductivity();
}

float FFLCatalog::GetClockSpeed(const AFGBuildable* Building)
{
	const AFGBuildableFactory* Factory = Cast<AFGBuildableFactory>(Building);
	if (!Factory || !(Factory->IsA<AFGBuildableManufacturer>() || Factory->IsA<AFGBuildableResourceExtractorBase>()
		|| Factory->IsA<AFGBuildableGenerator>()))
	{
		return -1.f;
	}
	return Factory->GetCurrentPotential();
}

float FFLCatalog::GetRatePerMinute(const AFGBuildable* Building)
{
	if (const AFGBuildableManufacturer* Manufacturer = Cast<AFGBuildableManufacturer>(Building))
	{
		const TSubclassOf<UFGRecipe> Recipe = Manufacturer->GetCurrentRecipe();
		if (!Recipe)
		{
			return -1.f;
		}
		const TArray<FItemAmount> Products = UFGRecipe::GetProducts(Recipe);
		const float CycleTime = Manufacturer->GetProductionCycleTime();
		if (Products.Num() == 0 || CycleTime <= KINDA_SMALL_NUMBER)
		{
			return -1.f;
		}
		const float Boost = FMath::Max(Manufacturer->GetCurrentProductionBoost(), 1.f);
		float Rate = Products[0].Amount * 60.f / CycleTime * Boost;
		if (IsFluid(Products[0].ItemClass))
		{
			Rate /= 1000.f;
		}
		return Rate;
	}
	if (const AFGBuildableResourceExtractor* Extractor = Cast<AFGBuildableResourceExtractor>(Building))
	{
		float Rate = Extractor->GetExtractionPerMinute();
		if (IsFluid(GetExtractedResource(Building)))
		{
			Rate /= 1000.f;
		}
		return Rate;
	}
	return -1.f;
}

namespace
{
	/** Once per generator class: every power number it has, to see where modded generators keep their output. */
	void LogGeneratorOnce(const AFGBuildableGenerator* Generator)
	{
		static TSet<const UClass*> Logged;
		if (!Generator || Logged.Contains(Generator->GetClass()))
		{
			return;
		}
		Logged.Add(Generator->GetClass());

		const UClass* Native = Generator->GetClass();
		while (Native && !Native->HasAnyClassFlags(CLASS_Native))
		{
			Native = Native->GetSuperClass();
		}
		UE_LOG(LogFactoryLink, Verbose, TEXT("Generator %s (native %s): producing=%d load=%.3f capacity=%.1f"),
			*Generator->GetClass()->GetName(), Native ? *Native->GetName() : TEXT("?"), Generator->IsProducing() ? 1 : 0,
			Generator->GetLoadPercentage(), Generator->GetPowerProductionCapacity());

		TInlineComponentArray<UFGPowerInfoComponent*> Infos(const_cast<AFGBuildableGenerator*>(Generator));
		for (const UFGPowerInfoComponent* Info : Infos)
		{
			UE_LOG(LogFactoryLink, Verbose, TEXT("  power info %s%s: connected=%d base=%.2f dynCap=%.2f demand=%.3f regulated=%.2f consumption=%.2f"),
				*Info->GetName(), Info == Generator->GetPowerInfo() ? TEXT(" (main)") : TEXT(""), Info->IsConnected() ? 1 : 0,
				Info->GetBaseProduction(), Info->GetDynamicProductionCapacity(), Info->GetDynamicProductionDemandFactor(),
				Info->GetRegulatedDynamicProduction(), Info->GetActualConsumption());
		}

		// Numbers on the class that sound like power (Blueprint variables included).
		for (TFieldIterator<FProperty> It(Generator->GetClass()); It; ++It)
		{
			const FString Name = It->GetName();
			if (!(Name.Contains(TEXT("Power")) || Name.Contains(TEXT("Load")) || Name.Contains(TEXT("Produc")) || Name.Contains(TEXT("MW"))))
			{
				continue;
			}
			double Value = 0.0;
			if (const FFloatProperty* Float = CastField<FFloatProperty>(*It))
			{
				Value = Float->GetPropertyValue_InContainer(Generator);
			}
			else if (const FDoubleProperty* Double = CastField<FDoubleProperty>(*It))
			{
				Value = Double->GetPropertyValue_InContainer(Generator);
			}
			else if (const FBoolProperty* Bool = CastField<FBoolProperty>(*It))
			{
				Value = Bool->GetPropertyValue_InContainer(Generator) ? 1.0 : 0.0;
			}
			else
			{
				continue;
			}
			UE_LOG(LogFactoryLink, Verbose, TEXT("  %s.%s = %.3f"), *It->GetOwnerClass()->GetName(), *Name, Value);
		}
	}
}

bool FFLCatalog::GetGeneratorPower(const AFGBuildable* Building, float& OutProduced, float& OutCapacity)
{
	const AFGBuildableGenerator* Generator = Cast<AFGBuildableGenerator>(Building);
	if (!Generator)
	{
		return false;
	}
	LogGeneratorOnce(Generator);
	OutCapacity = Generator->GetPowerProductionCapacity();
	// The load (0..1) is what the generator's own window shows.
	OutProduced = OutCapacity * FMath::Clamp(Generator->GetLoadPercentage(), 0.f, 1.f);
	if (OutProduced <= 0.f)
	{
		// Some modded generators feed the grid through power info components of their own.
		TInlineComponentArray<UFGPowerInfoComponent*> Infos(const_cast<AFGBuildableGenerator*>(Generator));
		for (const UFGPowerInfoComponent* Info : Infos)
		{
			OutProduced += Info->GetBaseProduction() + Info->GetRegulatedDynamicProduction();
		}
	}
	return true;
}

bool FFLCatalog::GetBatteryCharge(const AFGBuildable* Building, float& OutStored, float& OutCapacity)
{
	const AFGBuildablePowerStorage* Battery = Cast<AFGBuildablePowerStorage>(Building);
	if (!Battery)
	{
		return false;
	}
	OutStored = Battery->GetPowerStore();
	OutCapacity = Battery->GetPowerStoreCapacity();
	return true;
}

bool FFLCatalog::AddContents(const AFGBuildable* Building, TMap<UClass*, float>& Totals, int32& InOutUsedSlots, int32& InOutSlots)
{
	if (const AFGBuildablePipeReservoir* Reservoir = Cast<AFGBuildablePipeReservoir>(Building))
	{
		const TSubclassOf<UFGItemDescriptor> Fluid = Reservoir->GetFluidDescriptor();
		const float Content = Reservoir->GetFluidContent();
		if (Fluid && Content > 0.01f)
		{
			Totals.FindOrAdd(Fluid.Get()) += Content;
		}
		return true;
	}
	const AFGBuildableStorage* Storage = Cast<AFGBuildableStorage>(Building);
	if (!Storage)
	{
		return false;
	}
	const UFGInventoryComponent* Inventory = const_cast<AFGBuildableStorage*>(Storage)->GetStorageInventory();
	if (!Inventory)
	{
		return true;
	}
	const int32 Size = Inventory->GetSizeLinear();
	InOutSlots += Size;
	for (int32 Index = 0; Index < Size; ++Index)
	{
		FInventoryStack Stack;
		if (Inventory->IsIndexEmpty(Index) || !Inventory->GetStackFromIndex(Index, Stack))
		{
			continue;
		}
		++InOutUsedSlots;
		if (UClass* Item = Stack.Item.GetItemClass())
		{
			float Amount = (float)Stack.NumItems;
			if (IsFluidItem(Item))
			{
				Amount /= 1000.f;
			}
			Totals.FindOrAdd(Item) += Amount;
		}
	}
	return true;
}

void FFLCatalog::SortContents(const TMap<UClass*, float>& Totals, TArray<FFLItemCount>& Out)
{
	Out.Reset(Totals.Num());
	for (const TPair<UClass*, float>& Pair : Totals)
	{
		Out.Add({ Pair.Key, Pair.Value });
	}
	Out.Sort([](const FFLItemCount& A, const FFLItemCount& B) { return A.Count > B.Count; });
}

bool FFLCatalog::IsFluidItem(UClass* Item)
{
	return Item && Item->IsChildOf(UFGItemDescriptor::StaticClass()) && IsFluid(TSubclassOf<UFGItemDescriptor>(Item));
}

const FString& FFLCatalog::GetSearchName(UClass* Item)
{
	static TMap<FObjectKey, FString> Cache;
	if (const FString* Found = Cache.Find(Item))
	{
		return *Found;
	}
	FString Name;
	if (Item && Item->IsChildOf(UFGItemDescriptor::StaticClass()))
	{
		Name = UFGItemDescriptor::GetItemName(TSubclassOf<UFGItemDescriptor>(Item)).ToString().ToLower();
	}
	return Cache.Add(Item, Name);
}

FText FFLCatalog::GetValueText(const AFGBuildable* Building, EFLCategory Category)
{
	if (!Building)
	{
		return FText::GetEmpty();
	}
	switch (Category)
	{
	case EFLCategory::Production:
	case EFLCategory::Extraction:
	{
		const float Rate = GetRatePerMinute(Building);
		return Rate >= 0.f ? FText::Format(LOCTEXT("PerMinute", "{0} / min"), FormatRate(Rate)) : FText::GetEmpty();
	}
	case EFLCategory::Power:
		if (const AFGBuildableCircuitSwitch* Switch = Cast<AFGBuildableCircuitSwitch>(Building))
		{
			return Switch->IsSwitchOn() ? LOCTEXT("SwitchOn", "Switched on") : LOCTEXT("SwitchOff", "Switched off");
		}
		{
			float Produced = 0.f, Capacity = 0.f;
			if (GetGeneratorPower(Building, Produced, Capacity))
			{
				return FText::Format(LOCTEXT("Megawatts", "{0} of {1} MW"), FormatRate(Produced), FormatRate(Capacity));
			}
			if (GetBatteryCharge(Building, Produced, Capacity))
			{
				return FText::Format(LOCTEXT("MegawattHours", "{0} / {1} MWh"), FormatRate(Produced), FormatRate(Capacity));
			}
		}
		return FText::GetEmpty();
	case EFLCategory::Storage:
		if (const AFGBuildablePipeReservoir* Reservoir = Cast<AFGBuildablePipeReservoir>(Building))
		{
			return FText::Format(LOCTEXT("FluidFill", "{0} / {1} m³"), FormatRate(Reservoir->GetFluidContent()),
				FormatRate(Reservoir->GetFluidContentMax()));
		}
		if (const AFGBuildableStorage* Storage = Cast<AFGBuildableStorage>(Building))
		{
			const UFGInventoryComponent* Inventory = const_cast<AFGBuildableStorage*>(Storage)->GetStorageInventory();
			if (!Inventory)
			{
				return FText::GetEmpty();
			}
			const int32 Size = Inventory->GetSizeLinear();
			int32 Used = 0;
			for (int32 Index = 0; Index < Size; ++Index)
			{
				if (!Inventory->IsIndexEmpty(Index))
				{
					++Used;
				}
			}
			return FText::Format(LOCTEXT("SlotsUsed", "{0} / {1} slots"), FText::AsNumber(Used), FText::AsNumber(Size));
		}
		return FText::GetEmpty();
	default:
		return FText::GetEmpty();
	}
}

FString FFLCatalog::GetDefaultName(const AFGBuildable* Building, const FText& Title)
{
	if (const AFGBuildableRailroadStation* Station = Cast<AFGBuildableRailroadStation>(Building))
	{
		if (const AFGTrainStationIdentifier* Identifier = Station->GetStationIdentifier())
		{
			const FString StationName = Identifier->GetStationName().ToString();
			if (!StationName.IsEmpty())
			{
				return StationName;
			}
		}
	}
	if (Building->GetClass()->ImplementsInterface(UFGBuildingTagInterface::StaticClass())
		&& IFGBuildingTagInterface::Execute_HasBuildingTag(Building))
	{
		const FString Tag = IFGBuildingTagInterface::Execute_GetBuildingTag(Building);
		if (!Tag.IsEmpty())
		{
			return Tag;
		}
	}

	// The actor's name ends in a number that is saved with it: its last digits tell buildings apart, and stay the same.
	const FString ActorName = Building->GetName();
	int32 DigitsStart = ActorName.Len();
	while (DigitsStart > 0 && FChar::IsDigit(ActorName[DigitsStart - 1]))
	{
		--DigitsStart;
	}
	FString Id = ActorName.Mid(DigitsStart);
	if (Id.IsEmpty())
	{
		Id = FString::Printf(TEXT("%04u"), GetTypeHash(ActorName) % 10000);
	}
	else if (Id.Len() > 4)
	{
		Id = Id.Right(4);
	}
	return FString::Printf(TEXT("%s #%s"), *Title.ToString(), *Id);
}

// ---------------------------------------------------------------------------------------------------------------------
// Labels

FText FFLCatalog::GetStatusText(EFLStatus Status)
{
	switch (Status)
	{
	case EFLStatus::Running: return LOCTEXT("StatusRunning", "Running");
	case EFLStatus::Idle: return LOCTEXT("StatusIdle", "Idle");
	case EFLStatus::Paused: return LOCTEXT("StatusPaused", "Paused");
	case EFLStatus::NoPower: return LOCTEXT("StatusNoPower", "No power");
	case EFLStatus::NoRecipe: return LOCTEXT("StatusNoRecipe", "No recipe");
	case EFLStatus::NoDemand: return LOCTEXT("StatusNoDemand", "No demand");
	case EFLStatus::Charging: return LOCTEXT("StatusCharging", "Charging");
	case EFLStatus::Discharging: return LOCTEXT("StatusDischarging", "Discharging");
	case EFLStatus::Full: return LOCTEXT("StatusFull", "Full");
	case EFLStatus::Empty: return LOCTEXT("StatusEmpty", "Empty");
	default: return FText::GetEmpty();
	}
}

FLinearColor FFLCatalog::GetStatusColor(EFLStatus Status)
{
	switch (Status)
	{
	case EFLStatus::Running: return FLinearColor(0.35f, 0.85f, 0.35f);
	case EFLStatus::Idle: return FLinearColor(1.f, 0.78f, 0.25f);
	case EFLStatus::Paused: return FLinearColor(0.6f, 0.6f, 0.65f);
	case EFLStatus::NoPower: return FLinearColor(1.f, 0.3f, 0.25f);
	case EFLStatus::NoRecipe: return FLinearColor(0.6f, 0.6f, 0.65f);
	case EFLStatus::NoDemand: return FLinearColor(0.45f, 0.7f, 1.f);
	case EFLStatus::Charging: return FLinearColor(0.35f, 0.85f, 0.35f);
	case EFLStatus::Discharging: return FLinearColor(1.f, 0.6f, 0.25f);
	case EFLStatus::Full: return FLinearColor(0.45f, 0.7f, 1.f);
	case EFLStatus::Empty: return FLinearColor(1.f, 0.3f, 0.25f);
	default: return FLinearColor(0.7f, 0.7f, 0.7f);
	}
}

FText FFLCatalog::GetCategoryName(EFLCategory Category)
{
	switch (Category)
	{
	case EFLCategory::All: return LOCTEXT("CatAll", "All");
	case EFLCategory::Production: return LOCTEXT("CatProduction", "Production");
	case EFLCategory::Extraction: return LOCTEXT("CatExtraction", "Extraction");
	case EFLCategory::Power: return LOCTEXT("CatPower", "Power");
	case EFLCategory::Storage: return LOCTEXT("CatStorage", "Storage");
	case EFLCategory::Logistics: return LOCTEXT("CatLogistics", "Stations");
	case EFLCategory::Other: return LOCTEXT("CatOther", "Other");
	default: return FText::GetEmpty();
	}
}

UTexture2D* FFLCatalog::GetSpecialIcon(EFLSpecial Special)
{
	const TCHAR* Path = nullptr;
	switch (Special)
	{
	case EFLSpecial::Hub: Path = TEXT("/Game/FactoryGame/Buildable/Factory/TradingPost/Desc_TradingPost.Desc_TradingPost_C"); break;
	case EFLSpecial::Mam: Path = TEXT("/Game/FactoryGame/Buildable/Factory/Mam/Desc_Mam.Desc_Mam_C"); break;
	case EFLSpecial::Shop: Path = TEXT("/Game/FactoryGame/Buildable/Factory/ResourceSinkShop/Desc_ResourceSinkShop.Desc_ResourceSinkShop_C"); break;
	case EFLSpecial::Sink: Path = TEXT("/Game/FactoryGame/Buildable/Factory/ResourceSink/Desc_ResourceSink.Desc_ResourceSink_C"); break;
	case EFLSpecial::SpaceElevator: Path = TEXT("/Game/FactoryGame/Buildable/Factory/SpaceElevator/Desc_SpaceElevator.Desc_SpaceElevator_C"); break;
	case EFLSpecial::CraftBench: Path = TEXT("/Game/FactoryGame/Buildable/Factory/WorkBench/Desc_WorkBench.Desc_WorkBench_C"); break;
	case EFLSpecial::Workshop: Path = TEXT("/Game/FactoryGame/Buildable/Factory/Workshop/Desc_Workshop.Desc_Workshop_C"); break;
	default: return nullptr;
	}
	UClass* Descriptor = LoadObject<UClass>(nullptr, Path);
	UTexture2D* Icon = Descriptor ? UFGItemDescriptor::GetSmallIcon(TSubclassOf<UFGItemDescriptor>(Descriptor)) : nullptr;
	if (!Icon)
	{
		UE_LOG(LogFactoryLink, Warning, TEXT("No shortcut icon at %s"), Path);
	}
	return Icon;
}

FText FFLCatalog::GetSpecialName(EFLSpecial Special)
{
	switch (Special)
	{
	case EFLSpecial::Hub: return LOCTEXT("SpecialHub", "HUB");
	case EFLSpecial::Mam: return LOCTEXT("SpecialMam", "MAM");
	case EFLSpecial::Shop: return LOCTEXT("SpecialShop", "AWESOME Shop");
	case EFLSpecial::Sink: return LOCTEXT("SpecialSink", "AWESOME Sink");
	case EFLSpecial::SpaceElevator: return LOCTEXT("SpecialElevator", "Space Elevator");
	case EFLSpecial::CraftBench: return LOCTEXT("SpecialBench", "Craft Bench");
	case EFLSpecial::Workshop: return LOCTEXT("SpecialWorkshop", "Equipment Workshop");
	default: return FText::GetEmpty();
	}
}

FText FFLCatalog::FormatRate(float Value)
{
	FNumberFormattingOptions Options;
	Options.MinimumFractionalDigits = 0;
	Options.MaximumFractionalDigits = Value < 10.f ? 2 : (Value < 100.f ? 1 : 0);
	return FText::AsNumber(Value, &Options);
}

#undef LOCTEXT_NAMESPACE
