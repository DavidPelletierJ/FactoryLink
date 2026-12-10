#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "InputCoreTypes.h"
#include "FLPanel.generated.h"

class AFGBuildable;
class SFLPanel;
class UTexture2D;
struct FFLSnapshot;

/**
 * Hosts the panel on screen and gives it the mouse and keyboard. The panel itself is plain Slate built in C++ (see
 * FLPanel.cpp): its list only makes widgets for the rows on screen, so a factory of any size opens just as fast.
 */
UCLASS()
class FACTORYLINK_API UFLPanelWidget : public UUserWidget
{
	GENERATED_BODY()
public:
	void Open(const TSharedRef<FFLSnapshot>& Snapshot, FKey InCloseKey);
	void Close();
	bool IsOpen() const { return bIsOpen; }

	/** Shows a new list (Refresh), keeping the open groups open. */
	void SetSnapshot(const TSharedRef<FFLSnapshot>& Snapshot);

	/** Keeps an icon loaded while the panel shows it. */
	void KeepIcon(UTexture2D* Icon);

	FKey GetCloseKey() const { return CloseKey; }

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

private:
	TSharedPtr<SFLPanel> SlatePanel;

	UPROPERTY(Transient)
	TSet<TObjectPtr<UTexture2D>> KeptIcons;

	FKey CloseKey;
	bool bIsOpen = false;
};
