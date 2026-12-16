// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/SettingRowWidget.h"

#include "Blueprint/WidgetTree.h"
#include "CommonButtonBase.h"
#include "Components/PanelWidget.h"
#include "Framework/Application/SlateApplication.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(SettingRowWidget)

DEFINE_LOG_CATEGORY_STATIC(LogSettingRow, Log, All);

void USettingRowWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	// Row instances placed in a tab widget can keep a stale Desired Focus Widget from before the row was edited,
	// and the instance doesn't expose it in the Details panel. Always use the row class's own setting,
	// including None for a row that takes focus itself
	const FName DefaultFocusName = GetClass()->GetDefaultObject<UUserWidget>()->GetDesiredFocusWidgetName();
	if (GetDesiredFocusWidgetName() != DefaultFocusName)
	{
		SetDesiredFocusWidget(DefaultFocusName);
	}

	// Buttons placed in the row can keep a stale one too. A CommonUI button with a Desired Focus Widget makes
	// its inner button unfocusable when it initializes, which is before this, so that has to be set again
	WidgetTree->ForEachWidget([](UWidget* Widget)
	{
		UCommonButtonBase* Button = Cast<UCommonButtonBase>(Widget);
		if (!Button)
		{
			return;
		}

		const FName ButtonFocusName = Button->GetClass()->GetDefaultObject<UUserWidget>()->GetDesiredFocusWidgetName();
		if (Button->GetDesiredFocusWidgetName() != ButtonFocusName)
		{
			Button->SetDesiredFocusWidget(ButtonFocusName);
			if (ButtonFocusName.IsNone())
			{
				Button->SetIsFocusable(Button->GetIsFocusable());
			}
		}
	});
}

void USettingRowWidget::NativeConstruct()
{
	Super::NativeConstruct();

	// Slate gives focus to the nearest focusable parent instead, so the row keeps focus without an error:
	// highlighted, but Accept does nothing and up and down skip the row
	const UWidget* Target = GetDesiredFocusWidget();
	const TSharedPtr<SWidget> TargetWidget = Target ? Target->GetCachedWidget() : nullptr;
	if (TargetWidget.IsValid() && !TargetWidget->SupportsKeyboardFocus())
	{
		UE_LOG(LogSettingRow, Warning, TEXT("%s: Desired Focus Widget %s can't take focus, so focus stays on the row. Tick Is Focusable on it, in its own widget's Class Defaults and on this instance."),
			*GetName(), *Target->GetName());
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
	else if ((Direction == EUINavigation::Left || Direction == EUINavigation::Right) && ImplementsStepValue())
	{
		if (StepValue(Direction == EUINavigation::Right ? 1 : -1) && ValueStepSound.GetResourceObject())
		{
			FSlateApplication::Get().PlaySound(ValueStepSound, InNavigationEvent.GetUserIndex());
		}

		// Stop even when nothing changed, like on a locked row, so focus doesn't move to another widget
		return FNavigationReply::Stop();
	}

	return Super::NativeOnNavigation(MyGeometry, InNavigationEvent, InDefaultReply);
}

FReply USettingRowWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	// One step per press. Slate turns held keys into navigation events without their repeat flag,
	// so repeats of left and right are swallowed here before they become navigation
	if (InKeyEvent.IsRepeat() && ImplementsStepValue())
	{
		const EUINavigation Direction = FSlateApplication::Get().GetNavigationDirectionFromKey(InKeyEvent);
		if (Direction == EUINavigation::Left || Direction == EUINavigation::Right)
		{
			return FReply::Handled();
		}
	}

	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

bool USettingRowWidget::ImplementsStepValue() const
{
	return GetClass()->IsFunctionImplementedInScript(GET_FUNCTION_NAME_CHECKED(USettingRowWidget, StepValue));
}

TSharedPtr<SWidget> USettingRowWidget::GetNavigationTarget() const
{
	if (!bNavigable || !IsVisible() || !GetIsEnabled())
	{
		return nullptr;
	}

	// Same target the row forwards focus to on a tab switch
	const UWidget* Target = GetDesiredFocusWidget();

	// A focusable row with no Desired Focus Widget takes focus itself, like the option row,
	// so Accept has no button to press and left and right reach Step Value directly
	if (!Target && IsFocusable())
	{
		const TSharedPtr<SWidget> RowWidget = GetCachedWidget();
		return RowWidget.IsValid() && RowWidget->SupportsKeyboardFocus() ? RowWidget : nullptr;
	}

	if (!Target)
	{
		UE_LOG(LogSettingRow, Warning, TEXT("%s: no Desired Focus Widget set and the row isn't focusable, so navigation skips this row. Set one in the row widget's Details, or tick Is Focusable."),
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
