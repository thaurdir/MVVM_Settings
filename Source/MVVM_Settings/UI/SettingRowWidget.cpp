// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/SettingRowWidget.h"

#include "Components/PanelWidget.h"
#include "Framework/Application/SlateApplication.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(SettingRowWidget)

DEFINE_LOG_CATEGORY_STATIC(LogSettingRow, Log, All);

void USettingRowWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	// Row instances placed in a tab widget can keep a stale Desired Focus Widget from before the row was edited,
	// and the instance doesn't expose it in the Details panel. Fall back to the row class's own setting
	if (!GetDesiredFocusWidget())
	{
		const FName DefaultFocusName = GetClass()->GetDefaultObject<UUserWidget>()->GetDesiredFocusWidgetName();
		if (!DefaultFocusName.IsNone())
		{
			SetDesiredFocusWidget(DefaultFocusName);
		}
	}
}

void USettingRowWidget::NativeOnAddedToFocusPath(const FFocusEvent& InFocusEvent)
{
	Super::NativeOnAddedToFocusPath(InFocusEvent);
	bInFocusPath = true;
	UpdateHighlight(InFocusEvent.GetCause() == EFocusCause::Navigation, InFocusEvent.GetUser());
}

void USettingRowWidget::NativeOnRemovedFromFocusPath(const FFocusEvent& InFocusEvent)
{
	Super::NativeOnRemovedFromFocusPath(InFocusEvent);
	bInFocusPath = false;
	UpdateHighlight();
}

void USettingRowWidget::NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseEnter(InGeometry, InMouseEvent);
	bHovered = true;
	UpdateHighlight(true, InMouseEvent.GetUserIndex());
}

void USettingRowWidget::NativeOnMouseLeave(const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseLeave(InMouseEvent);
	bHovered = false;
	UpdateHighlight();
}

FNavigationReply USettingRowWidget::NativeOnNavigation(const FGeometry& MyGeometry, const FNavigationEvent& InNavigationEvent, const FNavigationReply& InDefaultReply)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(USettingRowWidget::NativeOnNavigation);
	// Navigation bubbles up from the focused button or slider, so every row sees up and down first.
	// Slate's default picks the nearest widget by screen position, which skips rows whose controls don't overlap
	const EUINavigation Direction = InNavigationEvent.GetNavigationType();
	if (Direction == EUINavigation::Up || Direction == EUINavigation::Down)
	{
		if (const TSharedPtr<SWidget> Target = FindAdjacentRowTarget(Direction == EUINavigation::Down ? 1 : -1))
		{
			return FNavigationReply::Explicit(Target);
		}
	}

	return Super::NativeOnNavigation(MyGeometry, InNavigationEvent, InDefaultReply);
}

TSharedPtr<SWidget> USettingRowWidget::GetNavigationTarget() const
{
	if (!IsVisible() || !GetIsEnabled())
	{
		return nullptr;
	}

	// Same target the row forwards focus to on a tab switch
	const UWidget* Target = GetDesiredFocusWidget();
	if (!Target)
	{
		UE_LOG(LogSettingRow, Warning, TEXT("%s: no Desired Focus Widget set, so navigation skips this row. Set it in the row widget's Details."),
			*GetName());
		return nullptr;
	}

	if (!Target->IsVisible() || !Target->GetIsEnabled())
	{
		return nullptr;
	}

	const TSharedPtr<SWidget> SlateWidget = Target->GetCachedWidget();
	return SlateWidget.IsValid() && SlateWidget->SupportsKeyboardFocus() ? SlateWidget : nullptr;
}

TSharedPtr<SWidget> USettingRowWidget::FindAdjacentRowTarget(int32 Step) const
{
	const UPanelWidget* Parent = GetParent();
	if (!Parent)
	{
		return nullptr;
	}

	const int32 NumChildren = Parent->GetChildrenCount();
	const int32 MyIndex = Parent->GetChildIndex(this);
	if (MyIndex == INDEX_NONE)
	{
		return nullptr;
	}

	// Walk the siblings in the navigation direction, wrapping at the ends, and stop before coming back to this row
	for (int32 Offset = 1; Offset < NumChildren; ++Offset)
	{
		const int32 Index = (MyIndex + Step * Offset + NumChildren) % NumChildren;
		if (const USettingRowWidget* Row = Cast<USettingRowWidget>(Parent->GetChildAt(Index)))
		{
			if (TSharedPtr<SWidget> Target = Row->GetNavigationTarget())
			{
				return Target;
			}
		}
	}

	return nullptr;
}

void USettingRowWidget::UpdateHighlight(bool bPlaySound, int32 UserIndex)
{
	const bool bShouldHighlight = bInFocusPath || bHovered;
	if (bHighlighted != bShouldHighlight)
	{
		bHighlighted = bShouldHighlight;
		OnHighlightChanged(bHighlighted);

		if (bHighlighted && bPlaySound && HighlightSound.GetResourceObject())
		{
			FSlateApplication::Get().PlaySound(HighlightSound, UserIndex);
		}
	}
}
