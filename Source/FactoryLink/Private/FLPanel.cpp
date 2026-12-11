#include "FLPanel.h"
#include "FactoryLinkModule.h"
#include "FLCatalog.h"
#include "FLClient.h"
#include "FLRemote.h"
#include "FLSubsystem.h"
#include "Buildables/FGBuildable.h"
#include "Brushes/SlateColorBrush.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Engine/Texture2D.h"
#include "Resources/FGItemDescriptor.h"
#include "Buildables/FGBuildablePowerStorage.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/SInlineEditableTextBlock.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Views/STableRow.h"
#include "Widgets/Views/STreeView.h"

#define LOCTEXT_NAMESPACE "FactoryLink"

// ---------------------------------------------------------------------------------------------------------------------
// Look

namespace FLLook
{
	const FLinearColor Accent(0.98f, 0.55f, 0.12f, 1.f);
	const FLinearColor TextColor(0.93f, 0.93f, 0.93f, 1.f);
	const FLinearColor Muted(0.58f, 0.6f, 0.64f, 1.f);
	const FLinearColor DetailColor(1.f, 0.74f, 0.42f, 1.f);

	constexpr float PanelWidth = 1400.f;
	constexpr float PanelHeight = 820.f;
	constexpr float GroupRowHeight = 40.f;
	constexpr float MachineRowHeight = 30.f;
	constexpr float MachineIndent = 46.f;
	constexpr float StatusWidth = 190.f;
	constexpr float ProductivityWidth = 100.f;
	constexpr float ClockWidth = 70.f;
	constexpr float ValueWidth = 190.f;
	constexpr float DistanceWidth = 80.f;
	constexpr float ActionsWidth = 300.f;

	/** Rows update their numbers this often (only rows on screen exist at all). */
	constexpr double RowUpdateSeconds = 0.5;
	/** Typing in the search box filters after this pause. */
	constexpr double SearchDelaySeconds = 0.2;

	FButtonStyle MakeButton(const FLinearColor& Normal, const FLinearColor& Hovered, const FLinearColor& Pressed)
	{
		FButtonStyle Style = FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("Button");
		Style.SetNormal(FSlateRoundedBoxBrush(Normal, 3.f));
		Style.SetHovered(FSlateRoundedBoxBrush(Hovered, 3.f));
		Style.SetPressed(FSlateRoundedBoxBrush(Pressed, 3.f));
		Style.SetDisabled(FSlateRoundedBoxBrush(FLinearColor(0.07f, 0.07f, 0.08f, 1.f), 3.f));
		Style.SetNormalPadding(FMargin(10.f, 3.f));
		Style.SetPressedPadding(FMargin(10.f, 4.f, 10.f, 2.f));
		return Style;
	}

	FTableRowStyle MakeRow(const FLinearColor& Even, const FLinearColor& Odd, const FLinearColor& Hovered)
	{
		FTableRowStyle Style = FCoreStyle::Get().GetWidgetStyle<FTableRowStyle>("TableView.Row");
		Style.SetEvenRowBackgroundBrush(FSlateColorBrush(Even));
		Style.SetOddRowBackgroundBrush(FSlateColorBrush(Odd));
		Style.SetEvenRowBackgroundHoveredBrush(FSlateColorBrush(Hovered));
		Style.SetOddRowBackgroundHoveredBrush(FSlateColorBrush(Hovered));
		Style.SetActiveBrush(FSlateColorBrush(Hovered));
		Style.SetActiveHoveredBrush(FSlateColorBrush(Hovered));
		Style.SetInactiveBrush(FSlateColorBrush(Hovered));
		Style.SetInactiveHoveredBrush(FSlateColorBrush(Hovered));
		Style.SetSelectorFocusedBrush(FSlateNoResource());
		return Style;
	}

	struct FStyles
	{
		FSlateBrush Dim = FSlateColorBrush(FLinearColor(0.f, 0.f, 0.f, 0.45f));
		FSlateBrush Panel = FSlateRoundedBoxBrush(FLinearColor(0.022f, 0.024f, 0.029f, 0.97f), 6.f);
		FSlateBrush Bar = FSlateColorBrush(FLinearColor(0.05f, 0.054f, 0.063f, 1.f));
		FSlateBrush AccentLine = FSlateColorBrush(Accent);
		FSlateBrush None = FSlateNoResource();
		FButtonStyle Button = MakeButton(FLinearColor(0.11f, 0.115f, 0.13f), FLinearColor(0.19f, 0.2f, 0.23f), FLinearColor(0.08f, 0.08f, 0.09f));
		FButtonStyle AccentButton = MakeButton(FLinearColor(0.75f, 0.38f, 0.06f), Accent, FLinearColor(0.55f, 0.27f, 0.04f));
		/** White, tinted by the tab's color (so one style serves both selected and not). */
		FButtonStyle Tab = MakeButton(FLinearColor(0.82f, 0.82f, 0.82f), FLinearColor::White, FLinearColor(0.65f, 0.65f, 0.65f));
		FTableRowStyle GroupRow = MakeRow(FLinearColor(0.055f, 0.06f, 0.07f), FLinearColor(0.045f, 0.049f, 0.058f), FLinearColor(0.09f, 0.095f, 0.11f));
		FTableRowStyle MachineRow = MakeRow(FLinearColor(0.028f, 0.03f, 0.036f), FLinearColor(0.034f, 0.036f, 0.043f), FLinearColor(0.07f, 0.075f, 0.09f));
		FEditableTextBoxStyle Search;
		FSlateFontInfo TitleFont = FCoreStyle::GetDefaultFontStyle("Bold", 17);
		FSlateFontInfo BoldFont = FCoreStyle::GetDefaultFontStyle("Bold", 11);
		FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle("Regular", 10);
		FSlateFontInfo SmallFont = FCoreStyle::GetDefaultFontStyle("Regular", 9);

		FStyles()
		{
			Search = FCoreStyle::Get().GetWidgetStyle<FEditableTextBoxStyle>("NormalEditableTextBox");
			const FSlateRoundedBoxBrush Field(FLinearColor(0.08f, 0.085f, 0.1f), 3.f, FLinearColor(0.25f, 0.26f, 0.3f), 1.f);
			const FSlateRoundedBoxBrush FieldFocused(FLinearColor(0.1f, 0.105f, 0.12f), 3.f, Accent, 1.f);
			Search.SetBackgroundImageNormal(Field);
			Search.SetBackgroundImageHovered(Field);
			Search.SetBackgroundImageFocused(FieldFocused);
			Search.SetBackgroundImageReadOnly(Field);
			Search.SetFont(Font);
			Search.SetPadding(FMargin(8.f, 5.f));
		}
	};

	const FStyles& Get()
	{
		static FStyles Styles;
		return Styles;
	}

	TSharedRef<STextBlock> Text(const FText& Value, const FSlateFontInfo& Font, const FLinearColor& Color)
	{
		return SNew(STextBlock).Text(Value).Font(Font).ColorAndOpacity(FSlateColor(Color));
	}

	FText FormatDistance(double Centimeters)
	{
		const double Meters = Centimeters / 100.0;
		if (Meters < 1000.0)
		{
			return FText::Format(LOCTEXT("Meters", "{0} m"), FText::AsNumber(FMath::RoundToInt(Meters)));
		}
		FNumberFormattingOptions Options;
		Options.MinimumFractionalDigits = 1;
		Options.MaximumFractionalDigits = 1;
		return FText::Format(LOCTEXT("Kilometers", "{0} km"), FText::AsNumber(Meters / 1000.0, &Options));
	}

	FText FormatPercent(float Fraction)
	{
		return Fraction < 0.f ? FText::GetEmpty() : FText::Format(LOCTEXT("Percent", "{0}%"), FText::AsNumber(FMath::RoundToInt(Fraction * 100.f)));
	}
}

// ---------------------------------------------------------------------------------------------------------------------
// The panel

/** One line of the list: a group, or one building of an open group. */
struct FFLRow
{
	TSharedPtr<FFLGroup> Group;
	bool bIsGroup = false;

	/** Building rows: the building. */
	TWeakObjectPtr<AFGBuildable> Machine;
	/** Building rows: "Constructor #3958", made when first shown. */
	mutable FString DefaultName;

	/** Group rows: the buildings that pass the filter, and their rows (made when the group is opened). */
	TArray<TWeakObjectPtr<AFGBuildable>> FilteredMembers;
	TArray<TSharedPtr<FFLRow>> Children;
	bool bChildrenBuilt = false;
};
using FFLRowPtr = TSharedPtr<FFLRow>;

class SFLPanel : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SFLPanel) {}
		SLATE_ARGUMENT(TWeakObjectPtr<UFLPanelWidget>, Owner)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override;

	void SetSnapshot(const TSharedRef<FFLSnapshot>& InSnapshot);
	/** True while the player types in the search box or a name. */
	bool IsEditingText() const;

	// Used by the rows
	UWorld* GetWorld() const;
	FVector GetViewerLocation() const;
	FString GetMachineName(const FFLRow& Row) const;
	const FSlateBrush* GetIconBrush(const TWeakObjectPtr<UTexture2D>& Texture);
	void ToggleExpansion(const FFLRowPtr& Row);
	bool IsExpanded(const FFLRowPtr& Row) const;
	void OpenWindow(AFGBuildable* Building);
	void Teleport(AFGBuildable* Building);
	void SetPaused(const TArray<TWeakObjectPtr<AFGBuildable>>& Buildings, bool bPaused);
	void Rename(AFGBuildable* Building, const FString& Name);
	void RequestClose();

private:
	TSharedRef<SWidget> MakeHeader();
	TSharedRef<SWidget> MakeShortcuts();
	TSharedRef<SWidget> MakeTabs();
	TSharedRef<SWidget> MakeColumnHeader();
	TSharedRef<SWidget> MakeFooter();

	TSharedRef<ITableRow> OnGenerateRow(FFLRowPtr Row, const TSharedRef<STableViewBase>& OwnerTable);
	void OnGetChildren(FFLRowPtr Row, TArray<FFLRowPtr>& OutChildren);
	void RefreshFilter();
	bool IsProblem(const AFGBuildable* Building) const;
	/** Whether a container holds an item whose name contains the search text. */
	bool HoldsMatchingItem(const AFGBuildable* Building) const;
	static FString GroupKey(const FFLGroup& Group);

	TWeakObjectPtr<UFLPanelWidget> Owner;
	TSharedPtr<FFLSnapshot> Snapshot;
	TArray<FFLRowPtr> RootRows;
	TMap<const FFLGroup*, FFLRowPtr> GroupRows;
	TSharedPtr<STreeView<FFLRowPtr>> Tree;
	TSharedPtr<SEditableTextBox> SearchBox;
	TMap<TWeakObjectPtr<UTexture2D>, TSharedPtr<FSlateBrush>> IconBrushes;

	EFLCategory Category = EFLCategory::All;
	FString SearchText;
	bool bProblemsOnly = false;
	double FilterDueTime = -1.0;
	int32 ShownBuildings = 0;
};

namespace FLLook
{
	/** Storage groups add up every container's slots, so they update less often than other rows. */
	constexpr double GroupContentsSeconds = 2.0;
	/** Width kept for "123 / 4,800 slots" at the end of a storage row. */
	constexpr float SlotsTextWidth = 140.f;
	/** Space between the slot count and the distance column. */
	constexpr float ColumnGap = 24.f;

	/** "1,234", "99.5k", "3.92M" (exact numbers are in the tooltip). */
	FText FormatCompact(float Value)
	{
		FNumberFormattingOptions Options;
		Options.MinimumFractionalDigits = 0;
		if (Value >= 1000000.f)
		{
			Options.MaximumFractionalDigits = Value >= 100000000.f ? 0 : (Value >= 10000000.f ? 1 : 2);
			return FText::Format(LOCTEXT("Millions", "{0}M"), FText::AsNumber(Value / 1000000.f, &Options));
		}
		if (Value >= 10000.f)
		{
			Options.MaximumFractionalDigits = Value >= 100000.f ? 0 : 1;
			return FText::Format(LOCTEXT("Thousands", "{0}k"), FText::AsNumber(Value / 1000.f, &Options));
		}
		Options.MaximumFractionalDigits = Value < 10.f ? 1 : 0;
		return FText::AsNumber(Value, &Options);
	}
}

/**
 * What a container (or a group of them) holds: the biggest items as icon + amount. Its widgets are made once and only
 * their icon and text change, so the numbers update without the row being rebuilt.
 */
class SFLContents : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SFLContents) : _MaxShown(5) {}
		SLATE_ARGUMENT(int32, MaxShown)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs)
	{
		const FLLook::FStyles& S = FLLook::Get();
		Entries.SetNum(FMath::Max(InArgs._MaxShown, 1));
		TSharedRef<SHorizontalBox> Box = SNew(SHorizontalBox);
		for (int32 Index = 0; Index < Entries.Num(); ++Index)
		{
			Box->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 12.f, 0.f)
			[
				SNew(SHorizontalBox)
				.Visibility_Lambda([this, Index]() { return Index < NumShown ? EVisibility::Visible : EVisibility::Collapsed; })
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					SNew(SBox).WidthOverride(22.f).HeightOverride(22.f)
					[
						SNew(SImage).Image_Lambda([this, Index]() { return Entries[Index].Brush; })
					]
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(4.f, 0.f, 0.f, 0.f)
				[
					SNew(STextBlock).Font(S.SmallFont).ColorAndOpacity(FSlateColor(FLLook::TextColor))
					.Text_Lambda([this, Index]() { return Entries[Index].Amount; })
				]
			];
		}
		Box->AddSlot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(STextBlock).Font(S.SmallFont).ColorAndOpacity(FSlateColor(FLLook::Muted))
			.Text_Lambda([this]() { return ExtraText; })
		];

		ChildSlot
		[
			Box
		];
		// Never draw past its column, whatever the numbers.
		SetClipping(EWidgetClipping::ClipToBounds);
		SetToolTipText(TAttribute<FText>::CreateSP(this, &SFLContents::GetTip));
	}

	void SetItems(const TArray<FFLItemCount>& Items, SFLPanel& Panel);

	FText GetTip() const { return Tip; }

private:
	struct FEntry
	{
		const FSlateBrush* Brush = nullptr;
		FText Amount;
	};
	TArray<FEntry> Entries;
	int32 NumShown = 0;
	FText ExtraText;
	FText Tip;
	FString Signature;
	bool bFilled = false;
};

void SFLContents::SetItems(const TArray<FFLItemCount>& Items, SFLPanel& Panel)
{
	FString NewSignature;
	for (const FFLItemCount& Entry : Items)
	{
		NewSignature += FString::Printf(TEXT("%p:%d|"), Entry.Item, FMath::RoundToInt(Entry.Count * 10.f));
	}
	if (bFilled && NewSignature == Signature)
	{
		return;
	}
	bFilled = true;
	Signature = NewSignature;

	NumShown = FMath::Min(Items.Num(), Entries.Num());
	TArray<FString> Lines;
	Lines.Reserve(Items.Num());
	for (int32 Index = 0; Index < Items.Num(); ++Index)
	{
		const TSubclassOf<UFGItemDescriptor> Item(Items[Index].Item);
		const float Count = Items[Index].Count;
		const bool bFluid = FFLCatalog::IsFluidItem(Items[Index].Item);
		if (Index < NumShown)
		{
			Entries[Index].Brush = Panel.GetIconBrush(UFGItemDescriptor::GetSmallIcon(Item));
			Entries[Index].Amount = bFluid
				? FText::Format(LOCTEXT("FluidAmountShort", "{0} m³"), FLLook::FormatCompact(Count))
				: FLLook::FormatCompact(Count);
		}
		const FText Exact = bFluid
			? FText::Format(LOCTEXT("FluidAmount", "{0} m³"), FFLCatalog::FormatRate(Count))
			: FText::AsNumber(FMath::RoundToInt(Count));
		Lines.Add(FString::Printf(TEXT("%s: %s"), *UFGItemDescriptor::GetItemName(Item).ToString(), *Exact.ToString()));
	}
	if (Items.Num() == 0)
	{
		ExtraText = LOCTEXT("Empty", "Empty");
	}
	else if (Items.Num() > NumShown)
	{
		ExtraText = FText::Format(LOCTEXT("MoreItems", "+{0} more"), FText::AsNumber(Items.Num() - NumShown));
	}
	else
	{
		ExtraText = FText::GetEmpty();
	}
	Tip = FText::FromString(FString::Join(Lines, TEXT("\n")));
}

// ---------------------------------------------------------------------------------------------------------------------
// Group row: "Constructor  Iron Plate  x24 | 20 running, 4 idle | 91% | 274 of 300 / min | [Pause all]"

class SFLGroupRow : public STableRow<FFLRowPtr>
{
public:
	SLATE_BEGIN_ARGS(SFLGroupRow) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs, const TSharedRef<STableViewBase>& OwnerTable, FFLRowPtr InRow, TSharedPtr<SFLPanel> InPanel)
	{
		Row = InRow;
		Panel = InPanel;
		const FLLook::FStyles& S = FLLook::Get();
		const FFLGroup& Group = *Row->Group;
		SetCanTick(true);
		bStorage = Group.Category == EFLCategory::Storage;
		const EVisibility NotStorage = bStorage ? EVisibility::Collapsed : EVisibility::Visible;

		STableRow<FFLRowPtr>::Construct(
			STableRow<FFLRowPtr>::FArguments()
			.Style(&S.GroupRow)
			.ShowSelection(false)
			.Padding(FMargin(0.f))
			[
				SNew(SBox)
				.HeightOverride(FLLook::GroupRowHeight)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(10.f, 0.f, 6.f, 0.f)
					[
						SNew(SBox).WidthOverride(14.f).HAlign(HAlign_Center)
						[
							SNew(STextBlock).Font(S.BoldFont).ColorAndOpacity(FSlateColor(FLLook::Accent))
							.Text_Lambda([this]()
							{
								const TSharedPtr<SFLPanel> PanelPtr = Panel.Pin();
								return FText::FromString(PanelPtr && PanelPtr->IsExpanded(Row) ? TEXT("-") : TEXT("+"));
							})
						]
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(4.f, 0.f)
					[
						SNew(SBox).WidthOverride(30.f).HeightOverride(30.f)
						[
							SNew(SImage).Image(InPanel->GetIconBrush(Group.Icon))
						]
					]
					+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).Padding(8.f, 0.f)
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
						[
							FLLook::Text(Group.Title, S.BoldFont, FLLook::TextColor)
						]
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(10.f, 0.f, 0.f, 0.f)
						[
							FLLook::Text(Group.Detail, S.Font, FLLook::DetailColor)
						]
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(10.f, 0.f, 0.f, 0.f)
						[
							SNew(STextBlock).Font(S.Font).ColorAndOpacity(FSlateColor(FLLook::Muted))
							.Text_Lambda([this]() { return CountText; })
						]
					]
					// Storage groups: what all the containers hold together.
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
					[
						SNew(SBox)
						.Visibility(bStorage ? EVisibility::Visible : EVisibility::Collapsed)
						.WidthOverride(FLLook::StatusWidth + FLLook::ProductivityWidth + FLLook::ClockWidth + FLLook::ValueWidth + FLLook::DistanceWidth)
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
							[
								SAssignNew(Contents, SFLContents).MaxShown(6)
							]
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(8.f, 0.f, 0.f, 0.f)
							[
								SNew(SBox).WidthOverride(FLLook::SlotsTextWidth).HAlign(HAlign_Right).Padding(0.f, 0.f, FLLook::ColumnGap, 0.f)
								[
									SNew(STextBlock).Font(S.SmallFont).ColorAndOpacity(FSlateColor(FLLook::Muted))
								.Text_Lambda([this]() { return ValueText; })
								]
							]
						]
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
					[
						SNew(SBox).WidthOverride(FLLook::StatusWidth).Visibility(NotStorage)
						[
							SNew(STextBlock).Font(S.Font)
							.Text_Lambda([this]() { return SummaryText; })
							.ColorAndOpacity_Lambda([this]() { return FSlateColor(SummaryColor); })
						]
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
					[
						SNew(SBox).WidthOverride(FLLook::ProductivityWidth).Visibility(NotStorage)
						[
							SNew(STextBlock).Font(S.Font).ColorAndOpacity(FSlateColor(FLLook::TextColor))
							.Text_Lambda([this]() { return ProductivityText; })
						]
					]
					+ SHorizontalBox::Slot().AutoWidth()
					[
						SNew(SSpacer).Size(FVector2D(FLLook::ClockWidth, 1.f)).Visibility(NotStorage)
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
					[
						SNew(SBox).WidthOverride(FLLook::ValueWidth + FLLook::DistanceWidth).Visibility(NotStorage)
						[
							SNew(STextBlock).Font(S.Font).ColorAndOpacity(FSlateColor(FLLook::TextColor))
							.Text_Lambda([this]() { return ValueText; })
						]
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
					[
						SNew(SBox).WidthOverride(FLLook::ActionsWidth).HAlign(HAlign_Right).Padding(0.f, 0.f, 10.f, 0.f)
						[
							SNew(SButton)
							.ButtonStyle(&S.Button)
							.Visibility(Group.bPausable ? EVisibility::Visible : EVisibility::Collapsed)
							.ToolTipText(LOCTEXT("PauseAllTip", "Pause or resume every building in this group"))
							.OnClicked_Lambda([this]()
							{
								if (const TSharedPtr<SFLPanel> PanelPtr = Panel.Pin())
								{
									PanelPtr->SetPaused(Row->Group->Members, !bAllPaused);
									NextUpdate = 0.0;
								}
								return FReply::Handled();
							})
							[
								SNew(STextBlock).Font(S.SmallFont).ColorAndOpacity(FSlateColor(FLLook::TextColor))
								.Text_Lambda([this]() { return bAllPaused ? LOCTEXT("ResumeAll", "Resume all") : LOCTEXT("PauseAll", "Pause all"); })
							]
						]
					]
				]
			],
			OwnerTable);
		UpdateStats();
	}

	virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override
	{
		STableRow<FFLRowPtr>::Tick(AllottedGeometry, InCurrentTime, InDeltaTime);
		if (InCurrentTime >= NextUpdate)
		{
			NextUpdate = InCurrentTime + FLLook::RowUpdateSeconds;
			UpdateStats();
		}
	}

	virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override
	{
		if (MouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
		{
			if (const TSharedPtr<SFLPanel> PanelPtr = Panel.Pin())
			{
				PanelPtr->ToggleExpansion(Row);
			}
			return FReply::Handled();
		}
		return STableRow<FFLRowPtr>::OnMouseButtonDown(MyGeometry, MouseEvent);
	}

private:
	/** Counts the group's buildings by state. Runs twice a second, only for groups on screen. */
	/** Adds up what all the group's containers hold. Every 2 seconds, only for storage groups on screen. */
	void UpdateContents()
	{
		const double Now = FPlatformTime::Seconds();
		if (Now < NextContentsUpdate)
		{
			return;
		}
		NextContentsUpdate = Now + FLLook::GroupContentsSeconds;

		TMap<UClass*, float> Totals;
		int32 Used = 0, Slots = 0, Alive = 0;
		for (const TWeakObjectPtr<AFGBuildable>& Member : Row->Group->Members)
		{
			if (const AFGBuildable* Building = Member.Get())
			{
				++Alive;
				FFLCatalog::AddContents(Building, Totals, Used, Slots);
			}
		}
		TArray<FFLItemCount> Items;
		FFLCatalog::SortContents(Totals, Items);
		CountText = FText::Format(LOCTEXT("GroupCount", "x{0}"), FText::AsNumber(Alive));
		ValueText = Slots > 0
			? FText::Format(LOCTEXT("GroupSlots", "{0} / {1} slots"), FText::AsNumber(Used), FText::AsNumber(Slots))
			: FText::GetEmpty();

		const TSharedPtr<SFLPanel> PanelPtr = Panel.Pin();
		if (Contents.IsValid() && PanelPtr.IsValid())
		{
			Contents->SetItems(Items, *PanelPtr);
		}
	}

	void UpdateStats()
	{
		if (bStorage)
		{
			UpdateContents();
			return;
		}
		const FFLGroup& Group = *Row->Group;
		int32 Alive = 0;
		int32 Counts[(int32)EFLStatus::None + 1] = {};
		float MaxRate = 0.f, ActualRate = 0.f, Produced = 0.f, Capacity = 0.f, ProductivitySum = 0.f;
		int32 ProductivityCount = 0;
		const bool bRates = Group.Category == EFLCategory::Production || Group.Category == EFLCategory::Extraction;
		bool bPower = false;
		bool bBattery = false;
		float Stored = 0.f, StoreCapacity = 0.f;

		for (const TWeakObjectPtr<AFGBuildable>& Member : Group.Members)
		{
			const AFGBuildable* Building = Member.Get();
			if (!Building)
			{
				continue;
			}
			++Alive;
			const EFLStatus Status = FFLCatalog::GetStatus(Building);
			Counts[(int32)Status]++;
			if (Status == EFLStatus::None)
			{
				continue;
			}
			const float Productivity = FFLCatalog::GetProductivity(Building);
			if (Productivity >= 0.f && Status != EFLStatus::Paused)
			{
				ProductivitySum += Productivity;
				++ProductivityCount;
			}
			if (bRates && Status != EFLStatus::Paused)
			{
				const float Rate = FFLCatalog::GetRatePerMinute(Building);
				if (Rate > 0.f)
				{
					MaxRate += Rate;
					ActualRate += Rate * FMath::Max(Productivity, 0.f);
				}
			}
			float BuildingProduced = 0.f, BuildingCapacity = 0.f;
			if (FFLCatalog::GetGeneratorPower(Building, BuildingProduced, BuildingCapacity))
			{
				bPower = true;
				Produced += BuildingProduced;
				Capacity += BuildingCapacity;
			}
			else if (FFLCatalog::GetBatteryCharge(Building, BuildingProduced, BuildingCapacity))
			{
				bBattery = true;
				Stored += BuildingProduced;
				StoreCapacity += BuildingCapacity;
			}
		}

		CountText = FText::Format(LOCTEXT("GroupCount", "x{0}"), FText::AsNumber(Alive));
		const int32 Producing = Alive - Counts[(int32)EFLStatus::None];
		bAllPaused = Producing > 0 && Counts[(int32)EFLStatus::Paused] == Producing;

		if (Producing == 0)
		{
			SummaryText = FText::GetEmpty();
			SummaryColor = FLLook::Muted;
		}
		else
		{
			TArray<FString> Parts;
			const EFLStatus Order[] = { EFLStatus::Running, EFLStatus::NoDemand, EFLStatus::Charging, EFLStatus::Discharging, EFLStatus::Full,
				EFLStatus::Empty, EFLStatus::Idle, EFLStatus::NoPower, EFLStatus::NoRecipe, EFLStatus::Paused };
			for (const EFLStatus Status : Order)
			{
				if (Counts[(int32)Status] > 0)
				{
					Parts.Add(FString::Printf(TEXT("%d %s"), Counts[(int32)Status], *FFLCatalog::GetStatusText(Status).ToString().ToLower()));
				}
			}
			SummaryText = FText::FromString(FString::Join(Parts, TEXT(", ")));
			SummaryColor = Counts[(int32)EFLStatus::NoPower] > 0 ? FFLCatalog::GetStatusColor(EFLStatus::NoPower)
				: (Counts[(int32)EFLStatus::Idle] > 0 ? FFLCatalog::GetStatusColor(EFLStatus::Idle)
				: (Counts[(int32)EFLStatus::Running] > 0 ? FFLCatalog::GetStatusColor(EFLStatus::Running) : FLLook::Muted));
		}

		ProductivityText = ProductivityCount > 0 ? FLLook::FormatPercent(ProductivitySum / ProductivityCount) : FText::GetEmpty();

		if (bRates && MaxRate > 0.f)
		{
			ValueText = FText::Format(LOCTEXT("GroupRate", "{0} of {1} / min"), FFLCatalog::FormatRate(ActualRate), FFLCatalog::FormatRate(MaxRate));
		}
		else if (bPower)
		{
			ValueText = FText::Format(LOCTEXT("GroupPower", "{0} of {1} MW"), FFLCatalog::FormatRate(Produced), FFLCatalog::FormatRate(Capacity));
		}
		else if (bBattery)
		{
			ValueText = FText::Format(LOCTEXT("GroupStored", "{0} / {1} MWh"), FFLCatalog::FormatRate(Stored), FFLCatalog::FormatRate(StoreCapacity));
		}
		else
		{
			ValueText = FText::GetEmpty();
		}
	}

	FFLRowPtr Row;
	TWeakPtr<SFLPanel> Panel;
	FText CountText, SummaryText, ProductivityText, ValueText;
	FLinearColor SummaryColor = FLLook::Muted;
	bool bAllPaused = false;
	double NextUpdate = 0.0;

	bool bStorage = false;
	TSharedPtr<SFLContents> Contents;
	double NextContentsUpdate = 0.0;
};

// ---------------------------------------------------------------------------------------------------------------------
// Building row: "Constructor #3958 | Running | 100% | 100% | 20 / min | 1.2 km | [Open] [Go to] [Pause] [Rename]"

class SFLMachineRow : public STableRow<FFLRowPtr>
{
public:
	SLATE_BEGIN_ARGS(SFLMachineRow) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs, const TSharedRef<STableViewBase>& OwnerTable, FFLRowPtr InRow, TSharedPtr<SFLPanel> InPanel)
	{
		Row = InRow;
		Panel = InPanel;
		const FLLook::FStyles& S = FLLook::Get();
		SetCanTick(true);
		bStorage = Row->Group->Category == EFLCategory::Storage;
		const EVisibility NotStorage = bStorage ? EVisibility::Collapsed : EVisibility::Visible;

		auto MakeButton = [&S](const FText& Label, const FText& Tip, TFunction<void()> Action, TAttribute<FText> DynamicLabel = TAttribute<FText>())
		{
			return SNew(SButton)
				.ButtonStyle(&S.Button)
				.ToolTipText(Tip)
				.OnClicked_Lambda([Action]() { Action(); return FReply::Handled(); })
				[
					SNew(STextBlock).Font(S.SmallFont).ColorAndOpacity(FSlateColor(FLLook::TextColor))
					.Text(DynamicLabel.IsSet() ? DynamicLabel : TAttribute<FText>(Label))
				];
		};

		TSharedRef<SHorizontalBox> Actions = SNew(SHorizontalBox);
		// The AWESOME Sink has no window: no Open button.
		if (Row->Group->bHasWindow)
		{
			Actions->AddSlot().AutoWidth().Padding(2.f, 0.f)
			[
				MakeButton(LOCTEXT("Open", "Open"), LOCTEXT("OpenTip", "Open this building's window from here"), [this]()
				{
					if (const TSharedPtr<SFLPanel> PanelPtr = Panel.Pin())
					{
						PanelPtr->OpenWindow(Row->Machine.Get());
					}
				})
			];
		}
		Actions->AddSlot().AutoWidth().Padding(2.f, 0.f)
		[
			MakeButton(LOCTEXT("GoTo", "Go to"), LOCTEXT("GoToTip", "Teleport next to this building"), [this]()
			{
				if (const TSharedPtr<SFLPanel> PanelPtr = Panel.Pin())
				{
					PanelPtr->Teleport(Row->Machine.Get());
				}
			})
		];
		if (Row->Group->bPausable)
		{
			Actions->AddSlot().AutoWidth().Padding(2.f, 0.f)
			[
				MakeButton(FText::GetEmpty(), LOCTEXT("PauseTip", "Pause or resume this building"), [this]()
				{
					if (const TSharedPtr<SFLPanel> PanelPtr = Panel.Pin())
					{
						PanelPtr->SetPaused({ Row->Machine }, Status != EFLStatus::Paused);
						NextUpdate = 0.0;
					}
				},
				TAttribute<FText>::CreateLambda([this]() { return Status == EFLStatus::Paused ? LOCTEXT("Resume", "Resume") : LOCTEXT("Pause", "Pause"); }))
			];
		}
		Actions->AddSlot().AutoWidth().Padding(2.f, 0.f)
		[
			MakeButton(LOCTEXT("RenameButton", "Rename"), LOCTEXT("RenameTip", "Give this building a name (empty for the default)"), [this]()
			{
				if (NameBlock.IsValid())
				{
					NameBlock->EnterEditingMode();
				}
			})
		];

		STableRow<FFLRowPtr>::Construct(
			STableRow<FFLRowPtr>::FArguments()
			.Style(&S.MachineRow)
			.ShowSelection(false)
			.Padding(FMargin(0.f))
			[
				SNew(SBox)
				.HeightOverride(FLLook::MachineRowHeight)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth()
					[
						SNew(SSpacer).Size(FVector2D(FLLook::MachineIndent, 1.f))
					]
					+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).Padding(8.f, 0.f)
					[
						SAssignNew(NameBlock, SInlineEditableTextBlock)
						.Font(S.Font)
						.ColorAndOpacity(FSlateColor(FLLook::TextColor))
						.Text_Lambda([this]()
						{
							const TSharedPtr<SFLPanel> PanelPtr = Panel.Pin();
							return PanelPtr ? FText::FromString(PanelPtr->GetMachineName(*Row)) : FText::GetEmpty();
						})
						.OnVerifyTextChanged_Lambda([](const FText& NewText, FText& OutError)
						{
							if (NewText.ToString().Len() > AFLSubsystem::MaxNameLength)
							{
								OutError = LOCTEXT("NameTooLong", "That name is too long");
								return false;
							}
							return true;
						})
						.OnTextCommitted_Lambda([this](const FText& NewText, ETextCommit::Type CommitType)
						{
							const TSharedPtr<SFLPanel> PanelPtr = Panel.Pin();
							if (!PanelPtr || CommitType == ETextCommit::OnCleared || !Row->Machine.IsValid())
							{
								return;
							}
							FString Name = NewText.ToString().TrimStartAndEnd();
							// Typing the default name back (or nothing) removes the custom name.
							if (Name == Row->DefaultName)
							{
								Name.Reset();
							}
							PanelPtr->Rename(Row->Machine.Get(), Name);
						})
					]
					// Storage: what the container holds.
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
					[
						SNew(SBox)
						.Visibility(bStorage ? EVisibility::Visible : EVisibility::Collapsed)
						.WidthOverride(FLLook::StatusWidth + FLLook::ProductivityWidth + FLLook::ClockWidth + FLLook::ValueWidth)
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
							[
								SAssignNew(Contents, SFLContents).MaxShown(5)
							]
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(8.f, 0.f, 0.f, 0.f)
							[
								SNew(SBox).WidthOverride(FLLook::SlotsTextWidth).HAlign(HAlign_Right).Padding(0.f, 0.f, FLLook::ColumnGap, 0.f)
								[
									SNew(STextBlock).Font(S.SmallFont).ColorAndOpacity(FSlateColor(FLLook::Muted))
								.Text_Lambda([this]() { return ValueText; })
								]
							]
						]
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
					[
						SNew(SBox).WidthOverride(FLLook::StatusWidth).Visibility(NotStorage)
						[
							SNew(STextBlock).Font(S.Font)
							.Text_Lambda([this]() { return FFLCatalog::GetStatusText(Status); })
							.ColorAndOpacity_Lambda([this]() { return FSlateColor(FFLCatalog::GetStatusColor(Status)); })
						]
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
					[
						SNew(SBox).WidthOverride(FLLook::ProductivityWidth).Visibility(NotStorage)
						[
							SNew(STextBlock).Font(S.Font).ColorAndOpacity(FSlateColor(FLLook::TextColor))
							.Text_Lambda([this]() { return ProductivityText; })
						]
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
					[
						SNew(SBox).WidthOverride(FLLook::ClockWidth).Visibility(NotStorage)
						[
							SNew(STextBlock).Font(S.Font).ColorAndOpacity(FSlateColor(FLLook::Muted))
							.Text_Lambda([this]() { return ClockText; })
						]
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
					[
						SNew(SBox).WidthOverride(FLLook::ValueWidth).Visibility(NotStorage)
						[
							SNew(STextBlock).Font(S.Font).ColorAndOpacity(FSlateColor(FLLook::TextColor))
							.Text_Lambda([this]() { return ValueText; })
						]
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
					[
						SNew(SBox).WidthOverride(FLLook::DistanceWidth)
						[
							SNew(STextBlock).Font(S.Font).ColorAndOpacity(FSlateColor(FLLook::Muted))
							.Text_Lambda([this]() { return DistanceText; })
						]
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
					[
						SNew(SBox).WidthOverride(FLLook::ActionsWidth).HAlign(HAlign_Right).Padding(0.f, 0.f, 8.f, 0.f)
						[
							Actions
						]
					]
				]
			],
			OwnerTable);
		UpdateStats();
	}

	virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override
	{
		STableRow<FFLRowPtr>::Tick(AllottedGeometry, InCurrentTime, InDeltaTime);
		if (InCurrentTime >= NextUpdate)
		{
			NextUpdate = InCurrentTime + FLLook::RowUpdateSeconds;
			UpdateStats();
		}
	}

private:
	void UpdateStats()
	{
		const AFGBuildable* Building = Row->Machine.Get();
		if (!Building)
		{
			Status = EFLStatus::None;
			ProductivityText = ClockText = FText::GetEmpty();
			ValueText = LOCTEXT("Dismantled", "(dismantled)");
			DistanceText = FText::GetEmpty();
			return;
		}
		Status = FFLCatalog::GetStatus(Building);
		ProductivityText = FLLook::FormatPercent(FFLCatalog::GetProductivity(Building));
		ClockText = FLLook::FormatPercent(FFLCatalog::GetClockSpeed(Building));
		ValueText = FFLCatalog::GetValueText(Building, Row->Group->Category);
		const TSharedPtr<SFLPanel> PanelPtr = Panel.Pin();
		if (PanelPtr.IsValid())
		{
			DistanceText = FLLook::FormatDistance(FVector::Dist(PanelPtr->GetViewerLocation(), Building->GetActorLocation()));
		}
		if (bStorage && Contents.IsValid() && PanelPtr.IsValid())
		{
			TMap<UClass*, float> Totals;
			int32 Used = 0, Slots = 0;
			FFLCatalog::AddContents(Building, Totals, Used, Slots);
			TArray<FFLItemCount> Items;
			FFLCatalog::SortContents(Totals, Items);
			Contents->SetItems(Items, *PanelPtr);
		}
	}

	FFLRowPtr Row;
	TWeakPtr<SFLPanel> Panel;
	TSharedPtr<SInlineEditableTextBlock> NameBlock;
	EFLStatus Status = EFLStatus::None;
	FText ProductivityText, ClockText, ValueText, DistanceText;
	double NextUpdate = 0.0;

	bool bStorage = false;
	TSharedPtr<SFLContents> Contents;
};

// ---------------------------------------------------------------------------------------------------------------------

void SFLPanel::Construct(const FArguments& InArgs)
{
	Owner = InArgs._Owner;
	const FLLook::FStyles& S = FLLook::Get();

	ChildSlot
	[
		SNew(SOverlay)
		// Darkens the game behind the panel; a click there closes it.
		+ SOverlay::Slot()
		[
			SNew(SBorder)
			.BorderImage(&S.Dim)
			.OnMouseButtonDown_Lambda([this](const FGeometry&, const FPointerEvent&)
			{
				RequestClose();
				return FReply::Handled();
			})
		]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(SBox)
			.WidthOverride(FLLook::PanelWidth)
			.HeightOverride(FLLook::PanelHeight)
			[
				SNew(SBorder)
				.BorderImage(&S.Panel)
				.Padding(0.f)
				// Clicks inside the panel stay there.
				.OnMouseButtonDown_Lambda([](const FGeometry&, const FPointerEvent&) { return FReply::Handled(); })
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[
						MakeHeader()
					]
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(SBox).HeightOverride(2.f)
						[
							SNew(SImage).Image(&S.AccentLine)
						]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(14.f, 10.f, 14.f, 0.f)
					[
						MakeShortcuts()
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(14.f, 10.f, 14.f, 0.f)
					[
						MakeTabs()
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(14.f, 10.f, 14.f, 0.f)
					[
						MakeColumnHeader()
					]
					+ SVerticalBox::Slot().FillHeight(1.f).Padding(14.f, 2.f, 14.f, 0.f)
					[
						SNew(SOverlay)
						+ SOverlay::Slot()
						[
							SAssignNew(Tree, STreeView<FFLRowPtr>)
							.TreeItemsSource(&RootRows)
							.OnGenerateRow(this, &SFLPanel::OnGenerateRow)
							.OnGetChildren(this, &SFLPanel::OnGetChildren)
							.SelectionMode(ESelectionMode::None)
						]
						+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
						[
							SNew(STextBlock)
							.Font(S.Font)
							.ColorAndOpacity(FSlateColor(FLLook::Muted))
							.Text(LOCTEXT("NothingMatches", "Nothing to show here. Try another tab, or clear the search."))
							.Visibility_Lambda([this]() { return RootRows.Num() == 0 ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
						]
					]
					+ SVerticalBox::Slot().AutoHeight()
					[
						MakeFooter()
					]
				]
			]
		]
	];
}

TSharedRef<SWidget> SFLPanel::MakeHeader()
{
	const FLLook::FStyles& S = FLLook::Get();
	return SNew(SBorder)
		.BorderImage(&S.Bar)
		.Padding(FMargin(16.f, 10.f))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				FLLook::Text(LOCTEXT("PanelTitle", "FACTORY LINK"), S.TitleFont, FLLook::Accent)
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(14.f, 3.f, 0.f, 0.f)
			[
				SNew(STextBlock).Font(S.Font).ColorAndOpacity(FSlateColor(FLLook::Muted))
				.Text_Lambda([this]()
				{
					if (!Snapshot.IsValid())
					{
						return FText::GetEmpty();
					}
					return FText::Format(LOCTEXT("HeaderCount", "{0} buildings in {1} groups"),
						FText::AsNumber(Snapshot->MachineCount), FText::AsNumber(Snapshot->Groups.Num()));
				})
			]
			+ SHorizontalBox::Slot().FillWidth(1.f)
			[
				SNew(SSpacer)
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 12.f, 0.f)
			[
				SNew(SBox).WidthOverride(340.f)
				[
					SAssignNew(SearchBox, SEditableTextBox)
					.Style(&S.Search)
					.ForegroundColor(FSlateColor(FLLook::TextColor))
					.HintText(LOCTEXT("SearchHint", "Search machines, recipes, names, stored items..."))
					.OnTextChanged_Lambda([this](const FText& NewText)
					{
						SearchText = NewText.ToString().TrimStartAndEnd().ToLower();
						FilterDueTime = FSlateApplication::Get().GetCurrentTime() + FLLook::SearchDelaySeconds;
					})
				]
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 12.f, 0.f)
			[
				SNew(SCheckBox)
				.ToolTipText(LOCTEXT("ProblemsTip", "Show only buildings that are idle, paused, unpowered or without a recipe"))
				.IsChecked_Lambda([this]() { return bProblemsOnly ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
				.OnCheckStateChanged_Lambda([this](ECheckBoxState State)
				{
					bProblemsOnly = State == ECheckBoxState::Checked;
					RefreshFilter();
				})
				[
					FLLook::Text(LOCTEXT("ProblemsOnly", "Problems only"), S.Font, FLLook::TextColor)
				]
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 8.f, 0.f)
			[
				SNew(SButton)
				.ButtonStyle(&S.Button)
				.ToolTipText(LOCTEXT("RefreshTip", "Read the factory again (new and dismantled buildings)"))
				.OnClicked_Lambda([this]()
				{
					if (UFLClient* Client = UFLClient::Get(GetWorld()))
					{
						Client->RefreshPanel();
					}
					return FReply::Handled();
				})
				[
					FLLook::Text(LOCTEXT("Refresh", "Refresh"), S.Font, FLLook::TextColor)
				]
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				SNew(SButton)
				.ButtonStyle(&S.AccentButton)
				.OnClicked_Lambda([this]() { RequestClose(); return FReply::Handled(); })
				[
					FLLook::Text(LOCTEXT("Close", "Close"), S.BoldFont, FLinearColor::Black)
				]
			]
		];
}

TSharedRef<SWidget> SFLPanel::MakeShortcuts()
{
	const FLLook::FStyles& S = FLLook::Get();
	TSharedRef<SHorizontalBox> Box = SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 10.f, 0.f)
		[
			FLLook::Text(LOCTEXT("ShortcutsLabel", "OPEN"), S.BoldFont, FLLook::Muted)
		];
	for (int32 Index = 0; Index < (int32)EFLSpecial::Count; ++Index)
	{
		const EFLSpecial Special = (EFLSpecial)Index;
		Box->AddSlot().AutoWidth().Padding(0.f, 0.f, 6.f, 0.f)
		[
			SNew(SButton)
			.ButtonStyle(&S.Button)
			.ToolTipText(FText::Format(LOCTEXT("ShortcutTip", "Open the nearest {0} from here"), FFLCatalog::GetSpecialName(Special)))
			.IsEnabled_Lambda([this, Index]() { return Snapshot.IsValid() && Snapshot->Specials[Index].IsValid(); })
			.OnClicked_Lambda([this, Index]()
			{
				if (Snapshot.IsValid())
				{
					OpenWindow(Snapshot->Specials[Index].Get());
				}
				return FReply::Handled();
			})
			[
				FLLook::Text(FFLCatalog::GetSpecialName(Special), S.Font, FLLook::TextColor)
			]
		];
	}
	return Box;
}

TSharedRef<SWidget> SFLPanel::MakeTabs()
{
	const FLLook::FStyles& S = FLLook::Get();
	TSharedRef<SHorizontalBox> Box = SNew(SHorizontalBox);
	for (int32 Index = 0; Index < (int32)EFLCategory::Count; ++Index)
	{
		const EFLCategory TabCategory = (EFLCategory)Index;
		Box->AddSlot().AutoWidth()
		[
			SNew(SBox)
			.Padding(0.f, 0.f, 6.f, 0.f)
			// Tabs with nothing in them are hidden (All always shows, and so does the open tab).
			.Visibility_Lambda([this, TabCategory]()
			{
				const bool bEmpty = Snapshot.IsValid() && Snapshot->CountByCategory[(int32)TabCategory] == 0;
				return bEmpty && TabCategory != EFLCategory::All && TabCategory != Category ? EVisibility::Collapsed : EVisibility::Visible;
			})
			[
			SNew(SButton)
			.ButtonStyle(&S.Tab)
			.ButtonColorAndOpacity_Lambda([this, TabCategory]()
			{
				return FSlateColor(Category == TabCategory ? FLLook::Accent : FLinearColor(0.13f, 0.135f, 0.155f, 1.f));
			})
			.OnClicked_Lambda([this, TabCategory]()
			{
				Category = TabCategory;
				RefreshFilter();
				return FReply::Handled();
			})
			[
				SNew(STextBlock).Font(S.BoldFont)
				.ColorAndOpacity_Lambda([this, TabCategory]()
				{
					return FSlateColor(Category == TabCategory ? FLinearColor::Black : FLLook::TextColor);
				})
				.Text_Lambda([this, TabCategory]()
				{
					const int32 Count = Snapshot.IsValid() ? Snapshot->CountByCategory[(int32)TabCategory] : 0;
					return FText::Format(LOCTEXT("TabLabel", "{0}  {1}"), FFLCatalog::GetCategoryName(TabCategory), FText::AsNumber(Count));
				})
			]
			]
		];
	}
	return Box;
}

TSharedRef<SWidget> SFLPanel::MakeColumnHeader()
{
	const FLLook::FStyles& S = FLLook::Get();
	auto Column = [&S](const FText& Label, float Width, const FText& Tip = FText::GetEmpty())
	{
		return SNew(SBox).WidthOverride(Width).ToolTipText(Tip)[FLLook::Text(Label, S.SmallFont, FLLook::Muted)];
	};
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1.f).Padding(FLLook::MachineIndent + 8.f, 0.f, 0.f, 0.f)
		[
			FLLook::Text(LOCTEXT("ColName", "NAME"), S.SmallFont, FLLook::Muted)
		]
		+ SHorizontalBox::Slot().AutoWidth()[Column(LOCTEXT("ColStatus", "STATUS"), FLLook::StatusWidth)]
		+ SHorizontalBox::Slot().AutoWidth()[Column(LOCTEXT("ColProductivity", "PRODUCTIVITY"), FLLook::ProductivityWidth,
			LOCTEXT("ColProductivityTip", "Machines and extractors: how much of the time they have been working lately (100% = never waiting on inputs or full outputs).\nGenerators: how much of their power the grid is using right now."))]
		+ SHorizontalBox::Slot().AutoWidth()[Column(LOCTEXT("ColClock", "CLOCK"), FLLook::ClockWidth, LOCTEXT("ColClockTip", "Clock speed (overclocking or underclocking)"))]
		+ SHorizontalBox::Slot().AutoWidth()[Column(LOCTEXT("ColValue", "OUTPUT / CONTENTS"), FLLook::ValueWidth)]
		+ SHorizontalBox::Slot().AutoWidth()[Column(LOCTEXT("ColDistance", "DISTANCE"), FLLook::DistanceWidth)]
		+ SHorizontalBox::Slot().AutoWidth()[SNew(SSpacer).Size(FVector2D(FLLook::ActionsWidth + 16.f, 1.f))];
}

TSharedRef<SWidget> SFLPanel::MakeFooter()
{
	const FLLook::FStyles& S = FLLook::Get();
	return SNew(SBorder)
		.BorderImage(&S.Bar)
		.Padding(FMargin(16.f, 8.f))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
			[
				SNew(STextBlock).Font(S.SmallFont).ColorAndOpacity(FSlateColor(FLLook::Muted))
				.Text_Lambda([this]()
				{
					const UFLPanelWidget* OwnerWidget = Owner.Get();
					const FKey Key = OwnerWidget ? OwnerWidget->GetCloseKey() : FKey();
					const FText Close = Key.IsValid()
						? FText::Format(LOCTEXT("CloseKeys", "{0} or Esc to close"), Key.GetDisplayName())
						: LOCTEXT("CloseEsc", "Esc to close");
					return FText::Format(LOCTEXT("FooterHint", "Click a group to open it  -  double-click a name to rename it  -  {0}  -  read {1} buildings in {2} ms"),
						Close, FText::AsNumber(Snapshot.IsValid() ? Snapshot->MachineCount : 0),
						FFLCatalog::FormatRate(Snapshot.IsValid() ? (float)Snapshot->BuildMilliseconds : 0.f));
				})
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				SNew(SCheckBox)
				.ToolTipText(LOCTEXT("ReturnTip", "After closing a building's window opened from this list, come back to the list"))
				.IsChecked_Lambda([]() { return UFLClient::GetReturnToPanel() ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
				.OnCheckStateChanged_Lambda([](ECheckBoxState State) { UFLClient::SetReturnToPanel(State == ECheckBoxState::Checked); })
				[
					FLLook::Text(LOCTEXT("ReturnLabel", "Come back here after closing a window"), S.SmallFont, FLLook::TextColor)
				]
			]
		];
}

void SFLPanel::Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime)
{
	SCompoundWidget::Tick(AllottedGeometry, InCurrentTime, InDeltaTime);
	if (FilterDueTime >= 0.0 && InCurrentTime >= FilterDueTime)
	{
		FilterDueTime = -1.0;
		RefreshFilter();
	}
}

FString SFLPanel::GroupKey(const FFLGroup& Group)
{
	return FString::Printf(TEXT("%s|%s|%s"),
		Group.BuildableClass.IsValid() ? *Group.BuildableClass->GetPathName() : TEXT(""),
		Group.Recipe.IsValid() ? *Group.Recipe->GetPathName() : TEXT(""),
		Group.Resource.IsValid() ? *Group.Resource->GetPathName() : TEXT(""));
}

void SFLPanel::SetSnapshot(const TSharedRef<FFLSnapshot>& InSnapshot)
{
	// Keep open the groups that were open.
	TSet<FString> Expanded;
	if (Tree.IsValid())
	{
		for (const TPair<const FFLGroup*, FFLRowPtr>& Pair : GroupRows)
		{
			if (Tree->IsItemExpanded(Pair.Value))
			{
				Expanded.Add(GroupKey(*Pair.Value->Group));
			}
		}
		Tree->ClearExpandedItems();
	}

	Snapshot = InSnapshot;
	GroupRows.Reset();
	for (const TSharedPtr<FFLGroup>& Group : Snapshot->Groups)
	{
		FFLRowPtr Row = MakeShared<FFLRow>();
		Row->Group = Group;
		Row->bIsGroup = true;
		GroupRows.Add(Group.Get(), Row);
		if (Expanded.Contains(GroupKey(*Group)))
		{
			Tree->SetItemExpansion(Row, true);
		}
	}
	RefreshFilter();
}

bool SFLPanel::HoldsMatchingItem(const AFGBuildable* Building) const
{
	TMap<UClass*, float> Totals;
	int32 Used = 0, Slots = 0;
	if (!FFLCatalog::AddContents(Building, Totals, Used, Slots))
	{
		return false;
	}
	for (const TPair<UClass*, float>& Pair : Totals)
	{
		if (FFLCatalog::GetSearchName(Pair.Key).Contains(SearchText))
		{
			return true;
		}
	}
	return false;
}

bool SFLPanel::IsProblem(const AFGBuildable* Building) const
{
	// A battery sitting idle is normal.
	if (Building->IsA<AFGBuildablePowerStorage>())
	{
		return false;
	}
	const EFLStatus Status = FFLCatalog::GetStatus(Building);
	return Status == EFLStatus::Idle || Status == EFLStatus::Paused || Status == EFLStatus::NoPower || Status == EFLStatus::NoRecipe;
}

void SFLPanel::RefreshFilter()
{
	RootRows.Reset();
	ShownBuildings = 0;
	if (!Snapshot.IsValid())
	{
		if (Tree.IsValid())
		{
			Tree->RequestTreeRefresh();
		}
		return;
	}

	for (const TSharedPtr<FFLGroup>& Group : Snapshot->Groups)
	{
		if (Category != EFLCategory::All && Group->Category != Category)
		{
			continue;
		}
		const FFLRowPtr* RowPtr = GroupRows.Find(Group.Get());
		if (!RowPtr)
		{
			continue;
		}
		const FFLRowPtr& Row = *RowPtr;
		Row->Children.Reset();
		Row->bChildrenBuilt = false;

		const bool bGroupMatches = SearchText.IsEmpty() || Group->SearchText.Contains(SearchText);
		if (bGroupMatches && !bProblemsOnly)
		{
			Row->FilteredMembers = Group->Members;
		}
		else
		{
			// Look at the buildings one by one: their state, or their names.
			Row->FilteredMembers.Reset();
			FFLRow Probe;
			Probe.Group = Group;
			for (const TWeakObjectPtr<AFGBuildable>& Member : Group->Members)
			{
				const AFGBuildable* Building = Member.Get();
				if (!Building || (bProblemsOnly && !IsProblem(Building)))
				{
					continue;
				}
				if (!bGroupMatches)
				{
					Probe.Machine = Member;
					Probe.DefaultName.Reset();
					if (!GetMachineName(Probe).ToLower().Contains(SearchText) && !HoldsMatchingItem(Building))
					{
						continue;
					}
				}
				Row->FilteredMembers.Add(Member);
			}
			if (Row->FilteredMembers.Num() == 0)
			{
				continue;
			}
		}
		// Found by a name or a stored item: open the group to show which ones.
		if (!bGroupMatches && Tree.IsValid())
		{
			Tree->SetItemExpansion(Row, true);
		}
		ShownBuildings += Row->FilteredMembers.Num();
		RootRows.Add(Row);
	}
	if (Tree.IsValid())
	{
		Tree->RequestTreeRefresh();
	}
}

TSharedRef<ITableRow> SFLPanel::OnGenerateRow(FFLRowPtr Row, const TSharedRef<STableViewBase>& OwnerTable)
{
	TSharedPtr<SFLPanel> Self = StaticCastSharedRef<SFLPanel>(AsShared());
	if (Row->bIsGroup)
	{
		return SNew(SFLGroupRow, OwnerTable, Row, Self);
	}
	return SNew(SFLMachineRow, OwnerTable, Row, Self);
}

void SFLPanel::OnGetChildren(FFLRowPtr Row, TArray<FFLRowPtr>& OutChildren)
{
	if (!Row.IsValid() || !Row->bIsGroup)
	{
		return;
	}
	if (!Row->bChildrenBuilt)
	{
		Row->bChildrenBuilt = true;
		Row->Children.Reset();
		// Nearest first.
		const FVector Viewer = GetViewerLocation();
		TArray<TPair<double, TWeakObjectPtr<AFGBuildable>>> Sorted;
		Sorted.Reserve(Row->FilteredMembers.Num());
		for (const TWeakObjectPtr<AFGBuildable>& Member : Row->FilteredMembers)
		{
			if (const AFGBuildable* Building = Member.Get())
			{
				Sorted.Emplace(FVector::DistSquared(Viewer, Building->GetActorLocation()), Member);
			}
		}
		Sorted.Sort([](const TPair<double, TWeakObjectPtr<AFGBuildable>>& A, const TPair<double, TWeakObjectPtr<AFGBuildable>>& B)
		{
			return A.Key < B.Key;
		});
		Row->Children.Reserve(Sorted.Num());
		for (const TPair<double, TWeakObjectPtr<AFGBuildable>>& Entry : Sorted)
		{
			FFLRowPtr Child = MakeShared<FFLRow>();
			Child->Group = Row->Group;
			Child->Machine = Entry.Value;
			Row->Children.Add(Child);
		}
	}
	OutChildren = Row->Children;
}

UWorld* SFLPanel::GetWorld() const
{
	const UFLPanelWidget* OwnerWidget = Owner.Get();
	return OwnerWidget ? OwnerWidget->GetWorld() : nullptr;
}

FVector SFLPanel::GetViewerLocation() const
{
	const UFLPanelWidget* OwnerWidget = Owner.Get();
	const APawn* Pawn = OwnerWidget ? OwnerWidget->GetOwningPlayerPawn() : nullptr;
	return Pawn ? Pawn->GetActorLocation() : FVector::ZeroVector;
}

FString SFLPanel::GetMachineName(const FFLRow& Row) const
{
	const AFGBuildable* Building = Row.Machine.Get();
	if (!Building)
	{
		return Row.DefaultName.IsEmpty() ? FString(TEXT("-")) : Row.DefaultName;
	}
	if (const AFLSubsystem* Subsystem = AFLSubsystem::Get(GetWorld()))
	{
		FString Custom = Subsystem->FindName(Building);
		if (!Custom.IsEmpty())
		{
			return Custom;
		}
	}
	if (Row.DefaultName.IsEmpty())
	{
		Row.DefaultName = FFLCatalog::GetDefaultName(Building, Row.Group.IsValid() ? Row.Group->Title : FText::GetEmpty());
	}
	return Row.DefaultName;
}

const FSlateBrush* SFLPanel::GetIconBrush(const TWeakObjectPtr<UTexture2D>& Texture)
{
	UTexture2D* Icon = Texture.Get();
	if (!Icon)
	{
		return &FLLook::Get().None;
	}
	if (const TSharedPtr<FSlateBrush>* Found = IconBrushes.Find(Texture))
	{
		return Found->Get();
	}
	TSharedPtr<FSlateBrush> Brush = MakeShared<FSlateBrush>();
	Brush->SetResourceObject(Icon);
	Brush->ImageSize = FVector2D(64.f, 64.f);
	Brush->DrawAs = ESlateBrushDrawType::Image;
	IconBrushes.Add(Texture, Brush);
	if (UFLPanelWidget* OwnerWidget = Owner.Get())
	{
		OwnerWidget->KeepIcon(Icon);
	}
	return Brush.Get();
}

void SFLPanel::ToggleExpansion(const FFLRowPtr& Row)
{
	if (Tree.IsValid() && Row.IsValid() && Row->bIsGroup)
	{
		Tree->SetItemExpansion(Row, !Tree->IsItemExpanded(Row));
	}
}

bool SFLPanel::IsExpanded(const FFLRowPtr& Row) const
{
	return Tree.IsValid() && Tree->IsItemExpanded(Row);
}

void SFLPanel::OpenWindow(AFGBuildable* Building)
{
	if (UFLClient* Client = UFLClient::Get(GetWorld()))
	{
		Client->OpenBuildingWindow(Building);
	}
}

void SFLPanel::Teleport(AFGBuildable* Building)
{
	UFLClient* Client = UFLClient::Get(GetWorld());
	if (!Client || !IsValid(Building))
	{
		return;
	}
	APlayerController* Controller = Client->GetLocalController();
	Client->ClosePanel();
	FFLActions::Teleport(Controller, Building);
}

void SFLPanel::SetPaused(const TArray<TWeakObjectPtr<AFGBuildable>>& Buildings, bool bPaused)
{
	UFLClient* Client = UFLClient::Get(GetWorld());
	if (!Client)
	{
		return;
	}
	TArray<AFGBuildable*> Targets;
	Targets.Reserve(Buildings.Num());
	for (const TWeakObjectPtr<AFGBuildable>& Building : Buildings)
	{
		if (AFGBuildable* Target = Building.Get())
		{
			Targets.Add(Target);
		}
	}
	FFLActions::SetPaused(Client->GetLocalController(), Targets, bPaused);
}

void SFLPanel::Rename(AFGBuildable* Building, const FString& Name)
{
	if (UFLClient* Client = UFLClient::Get(GetWorld()))
	{
		FFLActions::Rename(Client->GetLocalController(), Building, Name);
	}
}

void SFLPanel::RequestClose()
{
	if (UFLClient* Client = UFLClient::Get(GetWorld()))
	{
		Client->ClosePanel();
	}
	else if (UFLPanelWidget* OwnerWidget = Owner.Get())
	{
		OwnerWidget->Close();
	}
}

bool SFLPanel::IsEditingText() const
{
	const TSharedPtr<SWidget> Focused = FSlateApplication::Get().GetKeyboardFocusedWidget();
	return Focused.IsValid() && Focused->GetTypeAsString().Contains(TEXT("EditableText"));
}

// ---------------------------------------------------------------------------------------------------------------------
// UMG host

TSharedRef<SWidget> UFLPanelWidget::RebuildWidget()
{
	// The Slate panel is kept between openings, so the tab, search and open groups stay as they were.
	if (!SlatePanel.IsValid())
	{
		SAssignNew(SlatePanel, SFLPanel).Owner(this);
	}
	return SlatePanel.ToSharedRef();
}

void UFLPanelWidget::Open(const TSharedRef<FFLSnapshot>& Snapshot, FKey InCloseKey)
{
	CloseKey = InCloseKey;
	bIsOpen = true;
	SetIsFocusable(true);
	if (!IsInViewport())
	{
		AddToViewport(60);
	}
	const TSharedRef<SWidget> Widget = TakeWidget();
	if (SlatePanel.IsValid())
	{
		SlatePanel->SetSnapshot(Snapshot);
	}
	if (APlayerController* Controller = GetOwningPlayer())
	{
		FInputModeUIOnly InputMode;
		InputMode.SetWidgetToFocus(Widget);
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		Controller->SetInputMode(InputMode);
		Controller->SetShowMouseCursor(true);
	}
}

void UFLPanelWidget::SetSnapshot(const TSharedRef<FFLSnapshot>& Snapshot)
{
	if (SlatePanel.IsValid())
	{
		SlatePanel->SetSnapshot(Snapshot);
	}
}

void UFLPanelWidget::Close()
{
	if (!bIsOpen)
	{
		return;
	}
	bIsOpen = false;
	RemoveFromParent();
	if (APlayerController* Controller = GetOwningPlayer())
	{
		Controller->SetInputMode(FInputModeGameOnly());
		Controller->SetShowMouseCursor(false);
	}
}

void UFLPanelWidget::KeepIcon(UTexture2D* Icon)
{
	if (Icon)
	{
		KeptIcons.Add(Icon);
	}
}

FReply UFLPanelWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey Key = InKeyEvent.GetKey();
	const bool bTyping = SlatePanel.IsValid() && SlatePanel->IsEditingText();
	if (Key == EKeys::Escape || (Key == CloseKey && !bTyping))
	{
		if (UFLClient* Client = UFLClient::Get(GetWorld()))
		{
			Client->ClosePanel();
		}
		else
		{
			Close();
		}
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

#undef LOCTEXT_NAMESPACE
