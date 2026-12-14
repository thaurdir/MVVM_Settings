// Fill out your copyright notice in the Description page of Project Settings.

#include "Misc/AutomationTest.h"
#include "Settings/SettingsGameUserSettings.h"
#include "UObject/StrongObjectPtr.h"
#include "ViewModels/KeyBindingSettingViewModel.h"
#include "ViewModels/KeyBindingsSettingsViewModel.h"
#include "ViewModels/SettingsViewModel.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace KeyBindingTests
{
	FKeyBindingKeys MakeKeys(const FKey& Keyboard, const FKey& Gamepad)
	{
		FKeyBindingKeys Keys;
		Keys.Keyboard = Keyboard;
		Keys.Gamepad = Gamepad;
		Keys.DefaultKeyboard = Keyboard;
		Keys.DefaultGamepad = Gamepad;
		return Keys;
	}

	// The keys IMC_UI starts with, so the tests read like the real menu
	void LoadDefaultKeys(UKeyBindingsSettingsViewModel& KeyBindings)
	{
		KeyBindings.FindBinding("UI_OpenSettings")->LoadKeys(MakeKeys(EKeys::P, EKeys::Gamepad_Special_Right));
		KeyBindings.FindBinding("UI_Apply")->LoadKeys(MakeKeys(EKeys::F, EKeys::Gamepad_FaceButton_Top));
		KeyBindings.FindBinding("UI_Revert")->LoadKeys(MakeKeys(EKeys::R, EKeys::Gamepad_FaceButton_Left));
		KeyBindings.FindBinding("UI_PreviousTab")->LoadKeys(MakeKeys(EKeys::Q, EKeys::Gamepad_LeftShoulder));
		KeyBindings.FindBinding("UI_NextTab")->LoadKeys(MakeKeys(EKeys::E, EKeys::Gamepad_RightShoulder));
	}
}

BEGIN_DEFINE_SPEC(FKeyBindingSettingViewModelSpec, "MVVM_Settings.Viewmodels.Rows.KeyBinding", EAutomationTestFlags::ProductFilter | EAutomationTestFlags_ApplicationContextMask)
	TStrongObjectPtr<UKeyBindingSettingViewModel> Binding;
END_DEFINE_SPEC(FKeyBindingSettingViewModelSpec)

void FKeyBindingSettingViewModelSpec::Define()
{
	BeforeEach([this]()
	{
		Binding.Reset(NewObject<UKeyBindingSettingViewModel>());
		Binding->Configure("UI_Apply");
		Binding->LoadKeys(KeyBindingTests::MakeKeys(EKeys::F, EKeys::Gamepad_FaceButton_Top));
	});

	AfterEach([this]()
	{
		Binding.Reset();
	});

	It("loads its keys as the baseline", [this]()
	{
		TestFalse(TEXT("Dirty after loading"), Binding->IsDirty());
		TestEqual(TEXT("Keyboard key"), Binding->GetKeyboardKey().ToString(), EKeys::F.ToString());
		TestEqual(TEXT("Gamepad key"), Binding->GetGamepadKey().ToString(), EKeys::Gamepad_FaceButton_Top.ToString());
	});

	It("tracks changes to either key and reverts them", [this]()
	{
		Binding->SetKey(EKeyBindingDevice::Gamepad, EKeys::Gamepad_RightTrigger);
		TestTrue(TEXT("Dirty after a change"), Binding->IsDirty());

		Binding->SetKey(EKeyBindingDevice::Gamepad, EKeys::Gamepad_FaceButton_Top);
		TestFalse(TEXT("Clean after changing back"), Binding->IsDirty());

		Binding->SetKey(EKeyBindingDevice::Keyboard, EKeys::G);
		Binding->RevertToBaseline();
		TestEqual(TEXT("Keyboard key after Revert"), Binding->GetKeyboardKey().ToString(), EKeys::F.ToString());
	});

	It("resets to its default keys", [this]()
	{
		FKeyBindingKeys Keys = KeyBindingTests::MakeKeys(EKeys::G, EKeys::Gamepad_RightTrigger);
		Keys.DefaultKeyboard = EKeys::F;
		Keys.DefaultGamepad = EKeys::Gamepad_FaceButton_Top;
		Binding->LoadKeys(Keys);

		Binding->ResetToDefaults();
		TestEqual(TEXT("Keyboard key"), Binding->GetKeyboardKey().ToString(), EKeys::F.ToString());
		TestEqual(TEXT("Gamepad key"), Binding->GetGamepadKey().ToString(), EKeys::Gamepad_FaceButton_Top.ToString());
		TestTrue(TEXT("Dirty until applied"), Binding->IsDirty());
	});

	It("only asks for a new key while editable", [this]()
	{
		int32 Requests = 0;
		EKeyBindingDevice RequestedDevice = EKeyBindingDevice::Keyboard;
		Binding->OnRebindRequested.AddLambda([&Requests, &RequestedDevice](UKeyBindingSettingViewModel*, EKeyBindingDevice Device)
		{
			++Requests;
			RequestedDevice = Device;
		});

		Binding->RequestRebind(EKeyBindingDevice::Gamepad);
		TestEqual(TEXT("Requests while editable"), Requests, 1);
		TestEqual(TEXT("Requested device"), static_cast<int32>(RequestedDevice), static_cast<int32>(EKeyBindingDevice::Gamepad));

		Binding->SetIsEditable(false);
		Binding->RequestRebind(EKeyBindingDevice::Gamepad);
		TestEqual(TEXT("Requests while not editable"), Requests, 1);
	});
}

BEGIN_DEFINE_SPEC(FKeyBindingsSettingsViewModelSpec, "MVVM_Settings.Viewmodels.Tabs.KeyBindings", EAutomationTestFlags::ProductFilter | EAutomationTestFlags_ApplicationContextMask)
	TStrongObjectPtr<UKeyBindingsSettingsViewModel> KeyBindings;
	UKeyBindingSettingViewModel* Apply() const { return KeyBindings->FindBinding("UI_Apply"); }
	UKeyBindingSettingViewModel* Revert() const { return KeyBindings->FindBinding("UI_Revert"); }
END_DEFINE_SPEC(FKeyBindingsSettingsViewModelSpec)

void FKeyBindingsSettingsViewModelSpec::Define()
{
	BeforeEach([this]()
	{
		KeyBindings.Reset(NewObject<UKeyBindingsSettingsViewModel>());
		KeyBindings->Initialize();
		KeyBindings->SetReservedKeys({ EKeys::Enter, EKeys::Escape, EKeys::Gamepad_FaceButton_Bottom, EKeys::Gamepad_DPad_Up });
		KeyBindingTests::LoadDefaultKeys(*KeyBindings);
	});

	AfterEach([this]()
	{
		KeyBindings.Reset();
	});

	It("has a binding for each remappable action, none previewing live", [this]()
	{
		for (const FName MappingName : { "UI_OpenSettings", "UI_QuickSettings", "UI_Apply", "UI_Revert", "UI_Reset", "UI_PreviousTab", "UI_NextTab" })
		{
			const UKeyBindingSettingViewModel* Binding = KeyBindings->FindBinding(MappingName);
			if (TestNotNull(*MappingName.ToString(), Binding))
			{
				TestFalse(*FString::Printf(TEXT("%s previews live"), *MappingName.ToString()), Binding->HasLivePreview());
			}
		}
		TestEqual(TEXT("Binding count"), KeyBindings->GetBindings().Num(), 7);
		TestNull(TEXT("Back isn't remappable"), KeyBindings->FindBinding("UI_Back"));
	});

	It("assigns a free key", [this]()
	{
		TestEqual(TEXT("Result"), static_cast<int32>(KeyBindings->TryAssignKey(Apply(), EKeyBindingDevice::Keyboard, EKeys::G)), static_cast<int32>(EKeyBindingResult::Assigned));
		TestEqual(TEXT("Apply's keyboard key"), Apply()->GetKeyboardKey().ToString(), EKeys::G.ToString());
		TestEqual(TEXT("Apply's gamepad key is unchanged"), Apply()->GetGamepadKey().ToString(), EKeys::Gamepad_FaceButton_Top.ToString());
	});

	It("swaps keys with the binding that had the key", [this]()
	{
		TestEqual(TEXT("Result"), static_cast<int32>(KeyBindings->TryAssignKey(Apply(), EKeyBindingDevice::Gamepad, EKeys::Gamepad_FaceButton_Left)), static_cast<int32>(EKeyBindingResult::Assigned));
		TestEqual(TEXT("Apply took Revert's button"), Apply()->GetGamepadKey().ToString(), EKeys::Gamepad_FaceButton_Left.ToString());
		TestEqual(TEXT("Revert took Apply's old button"), Revert()->GetGamepadKey().ToString(), EKeys::Gamepad_FaceButton_Top.ToString());
		TestEqual(TEXT("Revert's keyboard key is unchanged"), Revert()->GetKeyboardKey().ToString(), EKeys::R.ToString());
	});

	It("reports a key the binding already has as unchanged", [this]()
	{
		TestEqual(TEXT("Result"), static_cast<int32>(KeyBindings->TryAssignKey(Apply(), EKeyBindingDevice::Keyboard, EKeys::F)), static_cast<int32>(EKeyBindingResult::Unchanged));
		TestFalse(TEXT("Dirty"), Apply()->IsDirty());
	});

	It("rejects reserved keys", [this]()
	{
		TestEqual(TEXT("Enter"), static_cast<int32>(KeyBindings->TryAssignKey(Apply(), EKeyBindingDevice::Keyboard, EKeys::Enter)), static_cast<int32>(EKeyBindingResult::Reserved));
		TestEqual(TEXT("Gamepad Accept"), static_cast<int32>(KeyBindings->TryAssignKey(Apply(), EKeyBindingDevice::Gamepad, EKeys::Gamepad_FaceButton_Bottom)), static_cast<int32>(EKeyBindingResult::Reserved));
		TestEqual(TEXT("D-pad"), static_cast<int32>(KeyBindings->TryAssignKey(Apply(), EKeyBindingDevice::Gamepad, EKeys::Gamepad_DPad_Up)), static_cast<int32>(EKeyBindingResult::Reserved));
		TestFalse(TEXT("Dirty"), Apply()->IsDirty());
	});

	It("only takes keys from the binding's own device", [this]()
	{
		TestEqual(TEXT("Gamepad button for the keyboard"), static_cast<int32>(KeyBindings->TryAssignKey(Apply(), EKeyBindingDevice::Keyboard, EKeys::Gamepad_RightTrigger)), static_cast<int32>(EKeyBindingResult::WrongDevice));
		TestEqual(TEXT("Keyboard key for the gamepad"), static_cast<int32>(KeyBindings->TryAssignKey(Apply(), EKeyBindingDevice::Gamepad, EKeys::G)), static_cast<int32>(EKeyBindingResult::WrongDevice));
		TestEqual(TEXT("Mouse button"), static_cast<int32>(KeyBindings->TryAssignKey(Apply(), EKeyBindingDevice::Keyboard, EKeys::LeftMouseButton)), static_cast<int32>(EKeyBindingResult::WrongDevice));
		TestEqual(TEXT("Analog axis"), static_cast<int32>(KeyBindings->TryAssignKey(Apply(), EKeyBindingDevice::Gamepad, EKeys::Gamepad_LeftTriggerAxis)), static_cast<int32>(EKeyBindingResult::WrongDevice));
		TestEqual(TEXT("Digital trigger"), static_cast<int32>(KeyBindings->TryAssignKey(Apply(), EKeyBindingDevice::Gamepad, EKeys::Gamepad_LeftTrigger)), static_cast<int32>(EKeyBindingResult::Assigned));
	});

	It("resets every binding to its default keys", [this]()
	{
		KeyBindings->TryAssignKey(Apply(), EKeyBindingDevice::Keyboard, EKeys::G);
		KeyBindings->TryAssignKey(Revert(), EKeyBindingDevice::Gamepad, EKeys::Gamepad_RightTrigger);

		KeyBindings->ResetToDefaults(*NewObject<USettingsGameUserSettings>(GetTransientPackage()));
		TestEqual(TEXT("Apply's keyboard key"), Apply()->GetKeyboardKey().ToString(), EKeys::F.ToString());
		TestEqual(TEXT("Revert's gamepad key"), Revert()->GetGamepadKey().ToString(), EKeys::Gamepad_FaceButton_Left.ToString());
	});

	It("passes on a binding's request for a new key", [this]()
	{
		const UKeyBindingSettingViewModel* RequestedBinding = nullptr;
		KeyBindings->OnRebindRequested.AddLambda([&RequestedBinding](UKeyBindingSettingViewModel* Binding, EKeyBindingDevice)
		{
			RequestedBinding = Binding;
		});

		Revert()->RequestRebind(EKeyBindingDevice::Keyboard);
		TestTrue(TEXT("Requested binding"), RequestedBinding == Revert());
	});
}

BEGIN_DEFINE_SPEC(FKeyBindingsRootSpec, "MVVM_Settings.Viewmodels.Root.KeyBindings", EAutomationTestFlags::ProductFilter | EAutomationTestFlags_ApplicationContextMask)
	TStrongObjectPtr<USettingsViewModel> Root;
END_DEFINE_SPEC(FKeyBindingsRootSpec)

void FKeyBindingsRootSpec::Define()
{
	BeforeEach([this]()
	{
		Root.Reset(NewObject<USettingsViewModel>());
		Root->Initialize();
		KeyBindingTests::LoadDefaultKeys(*Root->GetKeyBindings());
	});

	AfterEach([this]()
	{
		Root.Reset();
	});

	It("counts a changed key as an unsaved change, and Reset to defaults restores it", [this]()
	{
		UKeyBindingsSettingsViewModel* KeyBindings = Root->GetKeyBindings();
		UKeyBindingSettingViewModel* NextTab = KeyBindings->FindBinding("UI_NextTab");
		TestFalse(TEXT("Unsaved changes after loading"), Root->HasUnsavedChanges());

		KeyBindings->TryAssignKey(NextTab, EKeyBindingDevice::Keyboard, EKeys::T);
		TestTrue(TEXT("Unsaved changes after a new key"), Root->HasUnsavedChanges());
		TestTrue(TEXT("Listed as changed"), Root->GetChangedSettings().Contains(NextTab));

		Root->ResetToDefaults();
		TestEqual(TEXT("Next Tab's key after Reset"), NextTab->GetKeyboardKey().ToString(), EKeys::E.ToString());
		TestFalse(TEXT("Next Tab changed after Reset"), NextTab->IsDirty());
	});

	It("finds the Key Bindings tab by name ID", [this]()
	{
		TestTrue(TEXT("Key Bindings"), Root->FindTabByNameId("KeyBindingsSettings") == Root->GetKeyBindings());
	});
}

#endif
