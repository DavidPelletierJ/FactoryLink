#pragma once

#include "CoreMinimal.h"

class AFGBuildable;
class UTexture2D;
class UWorld;

/** The tabs of the panel. */
enum class EFLCategory : uint8
{
	All,
	Production,
	Extraction,
	Power,
	Storage,
	Logistics,
	Other,
	Count
};

/** Buildings the panel has a shortcut button for (the nearest one is opened). */
enum class EFLSpecial : uint8
{
	Hub,
	Mam,
	Shop,
	Sink,
	SpaceElevator,
	CraftBench,
	Workshop,
	Count,
	None = 255
};

/** What a machine is doing, as the panel shows it. */
enum class EFLStatus : uint8
{
	Running,
	Idle,
	Paused,
	NoPower,
	NoRecipe,
	/** A generator ready to run, but its grid asks nothing of it. */
	NoDemand,
	/** Power storage. */
	Charging,
	Discharging,
	Full,
	Empty,
	/** Storage, stations and other buildings that don't produce. */
	None
};

/** Buildings of one type doing the same thing: one row in the panel, which opens into one row per building. */
struct FFLGroup
{
	EFLCategory Category = EFLCategory::Other;
	TWeakObjectPtr<UClass> BuildableClass;
	/** The recipe (production) or the resource (extraction) the group is about, if any. */
	TWeakObjectPtr<UClass> Recipe;
	TWeakObjectPtr<UClass> Resource;
	/** "Constructor" */
	FText Title;
	/** "Iron Plate", "Iron Ore", or empty. */
	FText Detail;
	/** Title and detail in lower case, for the search box. */
	FString SearchText;
	TWeakObjectPtr<UTexture2D> Icon;
	TArray<TWeakObjectPtr<AFGBuildable>> Members;
	/** Whether the buildings can be paused (production, extraction, generators). */
	bool bPausable = false;
	/** Whether its buildings have a window to open. */
	bool bHasWindow = true;
};

/** An item in storage and how many (fluids in m3). */
struct FFLItemCount
{
	UClass* Item = nullptr;
	float Count = 0.f;
};

/** What the panel was built from when it opened. */
struct FFLSnapshot
{
	TArray<TSharedPtr<FFLGroup>> Groups;
	/** The nearest building for each shortcut button (null if there is none). */
	TWeakObjectPtr<AFGBuildable> Specials[(int32)EFLSpecial::Count];
	int32 MachineCount = 0;
	int32 CountByCategory[(int32)EFLCategory::Count] = {};
	double BuildMilliseconds = 0.0;
};

/**
 * Reads the factory. Nothing here runs on its own: the panel asks for a snapshot when it opens and for the state of
 * the few rows it shows, so the mod costs nothing while the panel is closed.
 */
class FACTORYLINK_API FFLCatalog
{
public:
	/** Sorts every building that has a window into groups. One pass over the buildable list (about 1 ms for 50k). */
	static void Build(UWorld* World, const FVector& ViewerLocation, FFLSnapshot& Out);

	static EFLStatus GetStatus(const AFGBuildable* Building);
	/** 0..1, or a negative value for buildings that don't produce. */
	static float GetProductivity(const AFGBuildable* Building);
	/** Clock speed 0..2.5, or a negative value. */
	static float GetClockSpeed(const AFGBuildable* Building);
	/** Main product or extracted resource per minute at the current clock speed (fluids in m3), or a negative value. */
	static float GetRatePerMinute(const AFGBuildable* Building);
	/** A generator's output and capacity in MW. False for other buildings. */
	static bool GetGeneratorPower(const AFGBuildable* Building, float& OutProduced, float& OutCapacity);
	/** Power storage: energy stored and its capacity in MWh. False for other buildings. */
	static bool GetBatteryCharge(const AFGBuildable* Building, float& OutStored, float& OutCapacity);
	/**
	 * Adds what a storage building or fluid buffer holds to Totals, and its slots to the slot counts. False for other
	 * buildings. (On a multiplayer client the game only sends a container's items while someone has it open.)
	 */
	static bool AddContents(const AFGBuildable* Building, TMap<UClass*, float>& Totals, int32& InOutUsedSlots, int32& InOutSlots);
	/** Totals as a list, most first. */
	static void SortContents(const TMap<UClass*, float>& Totals, TArray<FFLItemCount>& Out);
	static bool IsFluidItem(UClass* Item);
	/** The item's name in lower case, for the search box (cached). */
	static const FString& GetSearchName(UClass* Item);

	/** The value column: output rate, power, storage fill... */
	static FText GetValueText(const AFGBuildable* Building, EFLCategory Category);
	/** A station's name, a building tag, or "Constructor #3958" (from the building's saved name, so it doesn't change). */
	static FString GetDefaultName(const AFGBuildable* Building, const FText& Title);

	static FText GetStatusText(EFLStatus Status);
	static FLinearColor GetStatusColor(EFLStatus Status);
	static FText GetCategoryName(EFLCategory Category);
	static FText GetSpecialName(EFLSpecial Special);
	/** The building's own game icon for its shortcut button, also when none is built. */
	static UTexture2D* GetSpecialIcon(EFLSpecial Special);

	/** "1,234" or "12.5" */
	static FText FormatRate(float Value);

private:
	struct FClassInfo
	{
		EFLCategory Category = EFLCategory::Count;
		EFLSpecial Special = EFLSpecial::None;
	};
	/** Which tab a building class goes in (Count = not listed). Cached per class. */
	static FClassInfo Classify(UClass* Class);
	static bool HasInteractWidget(UClass* Class);
};
