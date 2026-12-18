# MVVM Settings Menu

A game settings menu for Unreal Engine 5.8, built with **CommonUI** and the **UMG Viewmodel (MVVM)** plugin. I'm building it as a hands-on way to learn Unreal's viewmodel workflow and data binding. The goal is a small, polished, fully navigable menu whose logic lives in C++ viewmodels instead of Blueprint.

<p align="center">
  <img src="Docs/Images/start-screen.png" alt="Start screen with the title and the Open Settings, Quick Settings, and Exit buttons" width="49%">
  <img src="Docs/Images/settings-graphics.png" alt="Graphics tab of the settings screen, with the Window Mode row highlighted" width="49%">
  <img src="Docs/Images/settings-key-bindings.png" alt="Key Bindings tab, with a keyboard key and a gamepad button for each action" width="49%">
  <img src="Docs/Images/quick-settings.png" alt="Quick Settings panel with volume, brightness, text size, and subtitles" width="49%">
</p>

> **Status:** complete. All six phases and every stretch goal are done (see [Roadmap](#roadmap)).

## Demo

The whole menu with a gamepad: live volume, a quality preset that turns to Custom when one of its settings changes, button prompts for each controller, Text Size reflowing the layout, and Revert. Then a key remap that swaps two buttons, the discard-changes prompt, and the same menu in German at the largest text size, ending with Quick Settings and the exit prompt.

https://github.com/user-attachments/assets/9060dce1-2818-444e-8353-056ad9d3ad2f

## Highlights

- **Settings:** all five tabs are built and bound to C++ viewmodels. Apply, Revert, and Reset to defaults work, settings are saved to `GameUserSettings.ini` and survive a restart, and backing out with unsaved changes asks for confirmation.
- **Input:** the menu is fully navigable with a gamepad, keyboard, or mouse, with button prompts for Xbox, PlayStation, Nintendo, and keyboard. The menu's actions use Enhanced Input through CommonUI's Enhanced Input support, and a Key Bindings tab remaps its shortcuts for keyboard and gamepad, saved through Enhanced Input's own user settings.
- **Localization:** all menu text comes from a string table, with German as a test language for longer text, and a Language setting switches between them on Apply.
- **Quick Settings:** a panel shows a few of the same settings bound to the same viewmodels, so a change made in one view shows in the other.
- **Brightness:** a Brightness setting adjusts the display gamma live, with a calibration screen that opens from the Graphics tab and on first launch.
- **Text Size:** a Text Size setting scales every label in the menu live, and the layout holds up in German at every text size.
- **Polish:** tabs slide in when switched, and the focused or hovered row is highlighted. Every button (tabs, actions, option arrows, and toggles) has its own button style with hover and selected states, and Apply and Revert only appear in the action bar when there are unsaved changes.
- **Sound:** rows, buttons, sliders, and dialogs play UI sounds routed through a sound class tree, and the volume sliders control that tree live through a sound mix.
- **Performance:** an Unreal Insights profiling pass found every case within one 60 fps frame, and a before-and-after profile measured the switch to Enhanced Input at about 10 µs per key event and per idle frame (see [Performance](#performance)).

## What it includes

A pause-menu style settings screen with five tabs:

| Tab | Settings | What it exercises |
| --- | --- | --- |
| Audio | Master, music, effects, and dialogue volume | Two-way slider binding with live preview |
| Graphics | Window mode, resolution, quality preset, frame-rate limit, VSync, brightness, brightness calibration | Option lists and dependent values (a preset changes the individual settings), and an action row that opens another screen |
| Controls | Look sensitivity, invert Y, vibration, button prompts | Bools, floats, and an option; gamepad-only settings |
| Accessibility | Language, text size, subtitles, subtitle background, colorblind mode | Switching the language on Apply, and text scaling that reflows the whole menu |
| Key Bindings | A keyboard key and a gamepad button for each menu shortcut (Open Settings, Quick Settings, Apply, Revert, Reset to defaults, previous and next tab) | Rows with two values, a modal key capture dialog, and saving through Enhanced Input instead of `GameUserSettings.ini` |

Plus:

- **Apply, Revert, and Reset to defaults** in a CommonUI action bar, with a "Discard changes?" prompt when backing out with unsaved edits
- **Quick Settings**, a second, compact view with five common settings, bound to the same viewmodel instance as the full screen and saved the same way
- **Brightness calibration** screen with reference squares, opened from the Graphics tab and shown once on first launch
- **Persistence** through a `UGameUserSettings` subclass: graphics use the engine's own fields, and the other tabs' settings are added as `Config` properties
- **Gamepad, keyboard, and mouse navigation**, with shoulder-button tab switching and input-aware button prompts, plus a Button Prompts option to pick the gamepad icons. Option rows change with left and right, one step per press
- **Localization** through string tables, with a German test language to prove the layout holds up with longer text, and a Language setting that lists every compiled translation
- **Key remapping** of the menu's shortcuts, with key swapping, reserved navigation keys, and prompts that update on Apply

## Architecture

The menu follows Model–View–ViewModel:

- **Model:** the saved settings (`USettingsGameUserSettings`, a `UGameUserSettings` subclass saved to `GameUserSettings.ini`).
- **Viewmodels:** C++ classes deriving from `UMVVMViewModelBase`, one per tab, owned by a parent `USettingsViewModel` that tracks unsaved changes. They load from the model and write back only on Apply.
- **Views:** CommonUI widgets that bind to viewmodel properties. Properties are marked `FieldNotify`, so the UI updates automatically when a value changes. Widgets call viewmodel setters when the player changes something and never touch save data directly.

Keeping the logic out of the widgets means the viewmodels can be tested without any UI (see [Running the tests](#running-the-tests)), and a second view can reuse the same viewmodels, which the Quick Settings panel does (see [Quick settings](#quick-settings)).

### How one setting flows

Master Volume passes through every layer: the save file, the model, a row viewmodel, a widget binding, unsaved-change tracking, and a live preview.

```mermaid
flowchart TD
    Ini["GameUserSettings.ini"] -->|"1. loaded at startup"| Model["USettingsGameUserSettings<br/>MasterVolume"]
    Model -->|"2. LoadFromSettings, CommitBaseline"| Row["USliderSettingViewModel<br/>Value and baseline"]
    Row -->|"3. FieldNotify bindings"| Slider["WBP_SliderSetting"]
    Slider -->|"4. two-way binding calls SetValue"| Row
    Row -->|"5. OnValueChanged"| Root["USettingsViewModel<br/>HasUnsavedChanges"]
    Root -->|"5. FieldNotify delegate"| Screen["USettingsScreenBase<br/>shows Apply and Revert"]
    Row -->|"6. OnValueChanged, live preview"| Menu["USettingsMenuSubsystem"]
    Menu -->|"6. ApplyVolumes"| Audio["USettingsAudioSubsystem<br/>SMX_Settings overrides"]
    Root -->|"7. Apply: SaveToSettings"| Model
    Model -->|"7. ApplySettings saves"| Ini
```

1. **Load:** the engine loads `GameUserSettings.ini` into `USettingsGameUserSettings`, where `MasterVolume` is a `Config` property. `USettingsAudioSubsystem` applies the saved volumes when each world begins play, before the menu exists.
2. **Viewmodel:** `USettingsMenuSubsystem` creates the root viewmodel, which creates the tabs. `UAudioSettingsViewModel::LoadFromSettings` sets the Master Volume row's value from the model, and `CommitBaseline` keeps it as the baseline that changes are compared against.
3. **Binding:** `WBP_SettingsScreen` passes the Audio tab viewmodel to `WBP_AudioSettings`, which passes the Master Volume row to its `WBP_SliderSetting`. The row's widgets bind to the viewmodel's `DisplayName`, `Value`, and `ValueText`.
4. **The player moves the slider:** the slider's two-way binding calls `SetValue`, which clamps the value, notifies the `Value` and `ValueText` bindings, and broadcasts `OnValueChanged`.
5. **Unsaved changes:** the root viewmodel compares every setting with its baseline and updates `HasUnsavedChanges`. The screen watches it through a FieldNotify delegate and adds Apply and Revert to the action bar. Moving the slider back to where it started removes them again.
6. **Live preview:** `USettingsMenuSubsystem` bound the row with `BindPreview`, so it calls `ApplyVolumes`, and the audio subsystem sets the class override on `SC_Master` in its sound mix. The volume changes while the slider moves.
7. **Apply:** `ApplyChanges` writes every tab back to the model with `SaveToSettings`, saves `GameUserSettings.ini` with `ApplySettings`, and commits the new baselines, so `HasUnsavedChanges` turns false. Revert sets the value back to the baseline instead, through the same `SetValue`, so the slider and the volume follow it.

### Viewmodels

The viewmodels form a three-level tree:

| Level | Classes | Responsibility |
| --- | --- | --- |
| Root | `USettingsViewModel` | Owns the five tab viewmodels and exposes `HasUnsavedChanges`, recomputed whenever any setting changes. One instance, owned by `USettingsMenuSubsystem` (a local player subsystem), is shared by every settings view |
| Tab | `UAudioSettingsViewModel`, `UGraphicsSettingsViewModel`, `UControlsSettingsViewModel`, `UAccessibilitySettingsViewModel`, `UKeyBindingsSettingsViewModel` (base: `USettingsTabViewModelBase`) | Creates the tab's settings, exposes its display name and tab ID, and handles dependencies between settings |
| Row | `USliderSettingViewModel`, `UToggleSettingViewModel`, `UOptionSettingViewModel`, `UActionSettingViewModel`, `UKeyBindingSettingViewModel` (base: `USettingViewModelBase`) | One setting: its value, display name, and whether it's editable, plus a baseline used for dirty tracking and revert, and whether changes preview live. An action row has no value: it shows a button label and broadcasts `OnActivated` when pressed. A key binding row has two values, its keyboard and gamepad keys |

Each tab exposes its settings as individual `FieldNotify` properties, so a tab widget can bind each row widget to one by name. Each row viewmodel compares its current value against its baseline, so moving a slider back to where it started clears the unsaved state again.

Settings that change something outside the menu (volume, brightness, text size, button prompts, language) are applied by `USettingsMenuSubsystem`, which connects each one to its handler with `BindPreview` when it creates the root viewmodel, so a change previews the same way whichever view made it. A setting previews live by default, so its handler runs on every change and Revert, Reset, and discarding changes undo it the same way. A tab viewmodel can turn that off with `SetLivePreview(false)`: the handler then runs only on Apply, from the root viewmodel's `OnSettingsApplied` event, which lists the settings that changed. Language works this way.

Examples of settings that depend on others:

- **Graphics quality preset:** picking a preset sets view distance, shadows, textures, and effects. Changing any one of them switches the preset to *Custom*, unless all four match a level again.
- **Resolution** is locked in Windowed Fullscreen mode. Resetting to defaults picks the desktop resolution, because the engine's own default is 0 x 0 (none chosen).
- **Subtitle background** is only editable while subtitles are on.

### Views

Screens open on `WBP_MenuRoot`'s stack, and dialogs open on each screen's own dialog stack:

```mermaid
flowchart TD
    subgraph MenuStack["WBP_MenuRoot stack"]
        Start["WBP_StartScreen"]
        FirstCalibration["Brightness calibration<br/>first launch"]
        Quick["WBP_QuickSettingsScreen"]
        Settings["WBP_SettingsScreen"]
    end
    subgraph DialogStack["Each screen's dialog stack, modal"]
        Exit["WBP_ExitDialog"]
        Discard["WBP_DiscardChangesDialog"]
        Calibration["WBP_BrightnessCalibrationScreen"]
        Capture["WBP_KeyCaptureDialog"]
    end
    Start -.->|"first launch"| FirstCalibration
    Start -->|"Exit"| Exit
    Start -->|"Quick Settings"| Quick
    Start -->|"Open Settings"| Settings
    Quick -->|"All Settings"| Settings
    Quick -->|"Back, unsaved changes"| Discard
    Settings -->|"Back, unsaved changes"| Discard
    Settings -->|"Calibrate"| Calibration
    Settings -->|"key button"| Capture
```

- **`WBP_MenuRoot`** holds a `UCommonActivatableWidgetStack` and starts it with **`WBP_StartScreen`**, a title and divider above a centered action bar with *Open Settings*, *Quick Settings*, and *Exit*.
  - Its C++ base, `UStartScreenWidget`, registers the `OpenSettings` action (P, or Start / Options on a gamepad) and the `QuickSettings` action in the bar, so they work from anywhere on the screen and show the matching button prompts.
  - Pressing or clicking one runs a Blueprint event (*On Open Settings Action* or *On Quick Settings Action*), which calls one of the start screen's event dispatchers, and the menu root, which binds to them when it adds the start screen, pushes `WBP_SettingsScreen` or `WBP_QuickSettingsScreen` onto the stack.
  - The start screen never references the menu root, so screen flow stays with the stack's owner. Back pops the settings screen and the start screen becomes active again.
- **`USettingsScreenBase`** is the C++ base of both settings views. It gets the shared root viewmodel from `USettingsMenuSubsystem` and hands it to the Blueprint's *Manual* viewmodel slot through `UMVVMView::SetViewModelByClass`. It also requests menu input mode, puts Apply and Revert in the action bar (see below), and on Back asks before discarding unsaved changes, on the screen's own dialog stack.
- **`USettingsScreenWidget`** (C++ base of `WBP_SettingsScreen`) adds what only the full screen has: Reset to defaults in the action bar, and opening the calibration screen from the Graphics tab.
- **`WBP_SettingsScreen`** registers each tab with `WBP_SettingsTabList` (a `UCommonTabListWidgetBase`), linked to a widget switcher that holds the five tab widgets. Its bindings pass each tab viewmodel down to its tab widget. Each tab's rows sit in a Scroll Box, so long tabs still fit at the larger text sizes, and *Scroll When Focus Changes* keeps the focused row in view. The scroll boxes share one scrollbar style.
- **Tab buttons** are created by the tab list. When each one is created, the screen looks up its viewmodel with `FindTabByNameId`, and the button's label binds to the tab's `DisplayName`.
  - Every tab uses the same font size and grows to fit its label, with padding from the `BS_TabButton` button style. The style also gives each state its own background and text style (`TS_TabButton*`), with an accent color marking the selected tab.
  - Button prompts on either side of the tabs (Common Action Widgets for the tab list's `IA_UI_PreviousTab` and `IA_UI_NextTab` actions) show Q/E or LB/RB.
- **Row widgets** (`WBP_SliderSetting`, `WBP_ToggleSetting`, `WBP_OptionSetting`, `WBP_ActionSetting`) each bind to a single row viewmodel. Every tab except Key Bindings is built from these four pieces.
  - The action row is a label and a button whose On Clicked calls the viewmodel's `Activate`; the settings screen decides what it opens.
  - The slider row has *Show Display Name* and *Show Value* switches, so the calibration screen can show the slider alone, without the row's background and highlight. Its filled section is a Progress Bar behind the slider, with its *Percent* bound through *Normalize To Range*, because a UMG slider only draws a bar and a handle.
  - Each row's label fills the space on the left and pushes its control to the right edge, all rows share one minimum height that grows with the text, and their text uses one style, `TS_SettingRow`.
  - All of them derive from `USettingRowWidget`, which highlights the row (see [Input and navigation](#input-and-navigation)).
- **Row buttons** (`WBP_SettingRowButton`, a `UCommonButtonBase`) are the option row's arrows, the toggle row's switch, and the action row's button.
  - Each instance sets a style and, if it needs one, an *Image* texture: `BS_ArrowLeftButton` and `BS_ArrowRightButton` for the arrows, whose sprites include the arrow so they need no *Image*, and `BS_ToggleSettingButton` for the toggle, whose Normal brushes show Off and Selected brushes show On. The action row's button uses the default, `BS_SettingRowButton`, which the key binding buttons share.
  - The toggle's selected state is bound to the toggle viewmodel's value, so it stays correct after Revert, Reset, and loading.
  - The button's size is a base width and height multiplied by `TextScale` through conversion functions, so it grows with the text and supports non-square art.
- **Action bar:** every screen's actions are in a Common Bound Action Bar, which lists the actions registered on the top screen, each with its prompt before its label, and can be clicked. Back comes from CommonUI's back handler.
  - **Buttons:** `WBP_BoundActionButton`, a `UCommonBoundActionButton`. The bar creates every button from this one class, so its C++ base, `USettingsActionButton`, picks the style from the action: those in *Primary Actions* (Apply) use `BS_ActionButtonPrimary`, and the rest use `BS_ActionButton`. The text styles (`TS_ActionButton*`) brighten the label on hover. The buttons keep one height at every text size, because the primary sprite only stretches sideways.
  - **Layout:** the settings screen and the Quick Settings panel use `USettingsActionBar`, which keeps its *Left Actions* (Reset to defaults, or Open Settings on the panel) at the left edge and the rest at the right, so they and Back stay put when Apply and Revert appear.
  - **Registering actions:** each screen with its own actions has a C++ base that registers them. `UMenuScreenWidget`, the base of every such screen, wraps registering and unregistering them, so a screen can't leave a stale binding behind (Blueprint's *Register UI Action* could register the same Input Actions).
  - **Apply, Revert, and Reset:** `USettingsScreenBase` registers Apply and Revert with `RegisterUIActionBinding`, using the Input Actions set under *Settings → Actions* in its Class Defaults, and calls the root viewmodel directly; the full screen adds Reset the same way. It watches the viewmodel's `HasUnsavedChanges` through the same FieldNotify delegate a widget binding uses, and registers Apply and Revert only while it's true, so they appear when there's something to apply or revert.
  - **Order and modal screens:** each action's *Nav Bar Priority* in `DA_UIInputMetadata` sets the order. The dialogs and the calibration screen are modal, so the actions of the screen underneath don't show or respond.
- **Exit:** the start screen shows CommonUI's Back action in its bar as *Exit* (*Override Back Action Display Name*), so it needs no Input Action of its own and Back always comes last. It asks before quitting, so pressing Escape once too often when leaving the settings doesn't close the game.
- **Dialogs:** the discard-changes, exit, and key capture dialogs share one look: a framed panel with a fixed width, and text that wraps, so the longest German prompts fit at Extra Large. The buttons are `WBP_DialogButton`s, which use the action bar's sprites through `BS_DialogButton` (a child of `BS_ActionButton`) and add a focus outline. Cancel shows the Back key's icon. Discard and Exit show none, because Accept presses whichever button has focus.

### Quick settings

- **A second view:** `WBP_QuickSettingsScreen` (C++ base: `UQuickSettingsWidget`) is a small panel over the start screen with Master Volume, Music Volume, Brightness, Text Size, and Subtitles. It reuses the same row widgets, bound through property paths on the same root viewmodel, and has no tabs.
- **Fixed size:** the panel is as wide as the settings screen and just tall enough for its rows at the largest text size, so the window stays still while Text Size previews live. The rows grow with the text from the top, as on the settings screen, and a spacer keeps the action bar at the bottom. The width also leaves room for all four action bar buttons in German at Extra Large.
- **One viewmodel instance:** both views bind to the root viewmodel owned by `USettingsMenuSubsystem`, so a change made in one shows in the other right away, and Apply, Revert, and unsaved-change tracking cover both.
- **Saved the same way:** the panel derives from `USettingsScreenBase` like the full screen, so it has Apply and Revert in its action bar and the discard-changes prompt on Back. Reset to defaults stays on the full screen, since it resets settings the panel doesn't show.
- **All Settings:** the panel's *All Settings* action (labeled *Open Settings* in the bar) uses the same `IA_UI_OpenSettings` action as the start screen, so it's on the same key and moves with it when Open Settings is remapped. The two screens are never active at the same time. The menu root pushes the full screen and then removes the panel from the stack underneath it, so Back from the full screen goes straight to the start screen. Removing the panel doesn't revert its changes, so they show on the full screen as unsaved.

### Input and navigation

- **Focus:** each tab returns its first row from *Get Desired Focus Target*, so focus lands there when the screen opens and when tabs switch. Slider and toggle rows forward focus to their inner slider or button through *Desired Focus Widget*. The option row has none and takes focus itself, and its arrow buttons aren't focusable, so they're only for the mouse.
- **Navigation:** up and down move one row at a time and wrap around each tab's settings list.
  - `USettingRowWidget` handles them in `NativeOnNavigation`: it finds the next row in the tab's panel that can take focus, skipping hidden or disabled rows, and sends focus to that row's *Desired Focus Widget*, or to the row itself if it has none. A row whose setting is locked sets *Navigable* to false so it's skipped.
  - Left and right go to the row's *Step Value* event if the Blueprint implements it, which the option row uses to pick the previous or next option. Held keys don't repeat it, and focus never leaves the row sideways. Rows without *Step Value* keep Slate's default.
  - The gamepad's A button does nothing on option rows and sliders (see below).
  - Tab buttons and the action bar's buttons aren't focusable, so gamepad focus always stays on the settings rows.
- **Focus state:** `USettingRowWidget`, the C++ base of every row widget, highlights a row while anything inside it has focus or the mouse is over it, and calls `OnHighlightChanged` only when that changes. Each row has two Common Borders behind its content: a faint background that's always visible (`BS_SettingRowBackground`) and the highlight, which fades in (`BS_SettingRowHighlight`). Every row shares the same two styles, so a reskin can change them in one place. Slate's own focus rectangle is turned off (*Render Focus Rule: Never*) since the highlight replaces it.
- **UI sounds:** `USettingRowWidget` plays its *Highlight Sound* when a row is highlighted by navigation or mouse hover, but not when focus is set directly (like the first row on a tab switch), so it never overlaps the tab sound.
  - Buttons play their style's *Pressed* sound, which covers clicks, gamepad Accept, and input action shortcuts; the toggle's style plays one sound for turning on (*Pressed*) and another for turning off (*Selected Pressed*).
  - Option rows play their *Value Step Sound* when left or right changes the value.
  - Sliders tick once per gamepad or keyboard step and once at the end of a mouse drag, and the discard-changes and exit dialogs play a sound when they open.
  - Every UI sound is in `SC_UI`, part of a sound class tree that mirrors the Audio tab's volume sliders (`SC_Master` → `SC_Music`, `SC_Effects` → `SC_UI`, `SC_Dialogue`).
- **Tab transitions:** the tab switcher slides between tabs horizontally with a short *Cubic Out* transition.
- **Shortcuts:** P (or Start / Options) opens the settings from the start screen. The shoulder buttons (or Q/E) switch tabs, with their prompts beside the tab buttons. Apply, Revert, and Reset have their own Input Actions, mapped in `IMC_UI`. These are the defaults: every shortcut can be remapped (see [Key remapping](#key-remapping)).
- **Input actions:** every menu action is an Input Action (`IA_UI_*` in `Content/UI/Input/Actions`), routed through CommonUI's Enhanced Input support (*Enable Enhanced Input Support* in Common Input Settings).
  - `IMC_UI` maps their keyboard and gamepad keys and is applied to every local player through Enhanced Input's *Default Mapping Contexts*, since CommonUI finds an action's keys in the active mapping contexts.
  - The action bar's label is each action's *Action Description*, taken from the string table so it's translated, and its order comes from `DA_UIInputMetadata`, linked through each action's *Player Mappable Key Settings*.
  - `BP_UIInputData` sets the Accept and Back actions.
  - The menu started with a CommonUI input action data table and switched to Enhanced Input as a stretch goal (see [Enhanced Input vs. data table actions](#enhanced-input-vs-commonuis-input-action-data-table)).
- **Button prompts:** one controller data asset per input type (keyboard and mouse, Xbox, PlayStation, Nintendo) maps each key to an icon, and CommonUI swaps the prompts when the active input changes. All four are registered for Windows in Common Input Settings, since a gamepad with no controller data on the platform shows blank prompts.
- **Button Prompts option:** the Controls tab picks the gamepad icons (Auto, Xbox, PlayStation, Nintendo).
  - `USettingsInputSubsystem` (a local player subsystem) applies the saved choice when the player is created, and `USettingsMenuSubsystem` calls it whenever the option changes, so the icons preview live and Revert, Reset, and discarding changes restore them.
  - It calls `UCommonInputSubsystem::SetGamepadInputType`, and switches back to the chosen gamepad if CommonUI detects a different controller; Auto uses whatever CommonUI detected last.
  - The gamepad names are set in *Project Settings → Game → Settings Input* (`USettingsInputConfig`), each a dropdown of the registered names.
  - CommonUI only detects a controller's type from each controller data's *Gamepad Hardware Id Mapping*, which these don't have yet, so Auto currently shows the default (Xbox).
- **Gamepad-only settings:** the screen listens for input method changes and tells the Controls viewmodel, which makes Vibration and Button Prompts editable only while a gamepad is in use.

### Key remapping

- **What can be remapped:** the menu's shortcuts, each with one keyboard key and one gamepad button: Open Settings, Quick Settings, Apply, Revert, Reset to defaults, and previous and next tab. The Quick Settings panel's *All Settings* uses the same Input Action as Open Settings, so it follows it. Accept, Back, and navigation stay fixed.
- **Viewmodels:** `UKeyBindingsSettingsViewModel` is a tab like the others, with one `UKeyBindingSettingViewModel` row per action. A row holds its keyboard and gamepad keys as `FieldNotify` properties, with baselines for dirty tracking, so Apply, Revert, Reset to defaults, and the discard-changes prompt work the same as on every other tab. Its rows don't preview live: a new key only takes effect on Apply.
- **Views:** `WBP_KeyBindingSetting` is a row with the action's name and two `WBP_KeyBindingButton`s (C++ base: `UKeyBindingButton`, a `UCommonButtonBase`), which show the key's icon from the controller data, or its name when there's no icon. The focused one shows an outline, since the row highlight can't tell the two apart. Pressing one asks the row viewmodel for a new key, and the settings screen opens `WBP_KeyCaptureDialog` (C++ base: `UKeyCaptureDialogWidget`) on its dialog stack.
- **Capturing a key:** the dialog is modal and takes focus itself, so every key press reaches its `NativeOnKeyDown` and none reaches the screen's actions or navigation. Escape or the gamepad's Back button cancels, and so does clicking the Cancel button, which can't take focus, so it never gets a key press. Any other key goes to the tab viewmodel's `TryAssignKey`, which rejects a key from the wrong device or a reserved key with a message and keeps the dialog open.
- **Conflicts swap:** assigning a key that another action already uses gives that action the old key, so no two actions share a key and none is left without one.
- **Reserved keys:** navigation, Accept, and Back (the arrows, Tab, Enter, Space, Escape, the D-pad, the left stick, A, and B) can't be bound, so the menu can always be used. They're listed in *Project Settings → Game → Settings Input* (`USettingsInputConfig`).
- **Saving:** on Apply, `USettingsInputSubsystem` maps each key with Enhanced Input's `MapPlayerKey`, then applies and saves its user settings to `Saved/SaveGames/EnhancedInputUserSettings.sav`. Enhanced Input rebuilds the player's mappings, and CommonUI reads the keys from them, so the shortcuts and their prompts change right away. `IMC_UI` has *Register With User Settings* on, and each action's *Player Mappable Key Settings* name identifies it.
- **One slot per device:** `USettingsEnhancedInputUserSettings` (set as the *User Settings Class* in Enhanced Input's project settings) puts every gamepad key under the default gamepad and every other key under the keyboard and mouse. The base class puts every key under no device, so an action's keyboard and gamepad keys would share slots in the order the mapping context lists them.

```mermaid
sequenceDiagram
    participant Screen as USettings<br/>ScreenWidget
    participant Dialog as WBP_Key<br/>CaptureDialog
    participant Tab as UKeyBindings<br/>SettingsViewModel
    participant Input as USettings<br/>InputSubsystem
    participant EI as Enhanced<br/>Input

    Screen->>Dialog: open for the row's key
    Dialog->>Tab: TryAssignKey
    Note over Tab: swaps on conflict
    Tab-->>Dialog: result
    Note over Dialog: closes, or says<br/>why it was rejected
    Tab->>Input: Apply, through the<br/>menu subsystem
    Input->>EI: MapPlayerKey,<br/>then save
    Note over EI: mappings rebuild<br/>on the next tick
    Note over EI: CommonUI reads the<br/>new keys for input<br/>and prompts
```

### Text scaling

- **Global viewmodel:** `UTextScaleViewModel` holds one `FieldNotify` value, `TextScale`. `USettingsUISubsystem` (a game instance subsystem) creates it from the saved Text Size and registers it in MVVM's global viewmodel collection as `TextScale`.
- **Scalable text:** `USettingsTextBlock` is a `UCommonTextBlock` that multiplies its font size by `TextScale`, leaving the designer's font as the base size. Every text block in the menu except the start screen's title has its *Text Scale* bound to the global viewmodel, so layouts reflow around larger text.
- **Live preview:** `USettingsMenuSubsystem` updates the global viewmodel whenever the Text Size option changes, so the menu resizes as you pick a size. Revert, Reset, and discarding changes all go through the same option, so they restore the scale too.
- **Scaled columns:** each row widget's value column sits in a Size Box whose *Width Override* is bound to `TextScale` through a conversion function that multiplies a base width by the scale, so it grows with the text. The row's *Min Desired Height* is bound the same way (`BaseRowHeight`), which keeps rows with and without buttons the same height. Spacing between rows is fixed padding inside each row widget, since the rows already grow with their text.
- **Scaled button prompts:** each prompt (on the action bar's buttons and beside the tabs) sits in a Scale Box set to *User Specified*, with its scale bound to `TextScale`, so the icons grow with their labels.

### Volume

- **Sound mix:** `USettingsAudioSubsystem` (a world subsystem for game and PIE worlds) pushes `SMX_Settings` and sets each volume as a class override on `SC_Master`, `SC_Music`, `SC_Effects`, and `SC_Dialogue`. Overrides include child classes and multiply down the tree, so Master scales every sound and Effects also scales the menu's own `SC_UI` sounds.
- **Saved volumes:** the subsystem applies the volumes from `GameUserSettings.ini` when each world begins play, and removes its mix when the world shuts down.
- **Live preview:** `USettingsMenuSubsystem` listens to the four volume sliders, like the Text Size option, and applies their current values with no fade, so the slider's own ticks get quieter while it's dragged. Revert, Reset, and discarding changes move the sliders back, so the volume follows.
- **Configuration:** the mix and sound classes are set in *Project Settings → Game → Settings Audio* (`USettingsAudioConfig`, a `UDeveloperSettings` saved to `DefaultGame.ini`) instead of asset paths in code. A missing entry logs a `LogSettingsAudio` warning.

### Brightness

- **Display gamma:** Brightness (0 to 1, shown as a percentage) is applied through `GEngine->DisplayGamma`, mapped from 1.7 to 2.7 with the middle at 2.2, the engine's default. `USettingsBrightnessSubsystem` (a game instance subsystem) applies the saved value at startup, and `USettingsMenuSubsystem` previews changes live like the volumes. Slate draws with the same gamma, so the menu brightens and darkens with the scene. The editor shares it too, so the subsystem restores the editor's own gamma when PIE ends.
- **Calibration screen:** `WBP_BrightnessCalibrationScreen` (C++ base: `UBrightnessCalibrationWidget`) shows three squares on black, from almost black to dark grey, with a hint to make the middle one barely visible and the left one invisible, and a slider row without its label and value.
  - Its window frame has a transparent center, so the squares sit on pure black: the other windows' texture is brighter than the middle square and would hide the difference.
  - The Graphics tab's *Calibrate* action row opens it on the settings screen's dialog stack. It always edits the shared Brightness setting, so opened from the settings screen, Apply and Revert cover it like any other change.
- **First launch:** `WBP_MenuRoot` pushes the calibration screen over the start screen while *Is Calibration Needed* is true. Opened that way, the screen calls `ApplyChanges` when it closes, which saves the brightness along with `bBrightnessCalibrated`. The console command `Settings.ResetBrightnessCalibration` clears the flag, so the screen shows again on the next launch or PIE session.

### Localization

- **String table:** every menu string lives in `Content/Localization/StringTables/SettingsStrings.csv`, registered from C++ when the game module starts. The viewmodels read it with `SETTINGS_TEXT("Key")`, and widgets reference it directly. Because it's a CSV, text changes show up as readable diffs.
- **Placeholder text isn't localized:** the text blocks in `WBP_SliderSetting`, `WBP_ToggleSetting`, and `WBP_OptionSetting` ("Setting", "Value", and so on) only fill the designer preview. At runtime their bindings replace them with text from the row viewmodels, which already comes from the string table. They're marked as not localizable so the gatherer skips them and translators never see them.
- **Language setting:** the option lists every culture with compiled game translations, each by its own name (Deutsch, English), so a player who switched by mistake can still find theirs. Unlike Text Size, it has no live preview, as in most games: changing the option only changes its own text, and the menu switches language when you press Apply. It's saved as `Language` in `GameUserSettings.ini`; until the player picks one it stays empty, meaning the system's language, which is also the default. A regional language like `en-US` falls back to its base language.
- **Switching the language:** `USettingsLanguageSubsystem` (a game instance subsystem) applies the saved language at startup and the previewed one on request. A packaged game uses `FInternationalization::SetCurrentLanguage`, and saving also writes the engine's own `[Internationalization] Language` key, so the first screen is already in the right language. In the editor it uses the same game localization preview as *Preview Game Language*, so only the game's text changes and the editor keeps its own language. Number formatting follows the system's region, since Unreal keeps language and locale separate.
- **German is a layout test:** it's there to check that the menu handles longer text. The translations were drafted with AI help, and I'm not fluent in German, so some may be inaccurate or unnatural. Corrections are welcome.

#### Updating translations after adding text

These steps apply to every translated language (German, culture code `de`, is the current test language). To add a new language, first add its culture in the Localization Dashboard's **Cultures** list, then follow the same steps.

1. **Add the text.** Add a row to `SettingsStrings.csv` and use it with `SETTINGS_TEXT("Key")` in C++, or pick the key from the string table in a widget's text field. Mark preview-only placeholder text as not localizable.
2. **Gather.** In Tools → Localization Dashboard, on the Game target, click **Gather Text**. This updates `Game.manifest` and each culture's `Game.archive` with the new strings.
3. **Export.** On each language's row, click **Export Text** to update `Content/Localization/Game/<culture>/Game.po`. New strings have an empty `msgstr`.
4. **Translate.** Fill in the empty `msgstr` entries in each `.po` file, or use the dashboard's Translation Editor instead of steps 3 and 5.
5. **Import.** Click **Import Text** on each language's row and pick its `.po` file.
6. **Compile.** Click **Compile Text**. This writes the `.locres` files the game actually loads; until you compile, the game keeps showing the old text.
7. **Check.** Set Editor Preferences → Region & Language → *Preview Game Language* to the language (or launch standalone with `-culture=<culture>`) and look for anything that clips. You can also switch with the Language setting in PIE.

Commit the CSV, the `.manifest`, `.archive`, `.po`, and `.locres` files together. Poedit also writes a `.mo` file beside each `.po`; Unreal doesn't use it, so it's ignored.

## Performance

The menu was profiled with Unreal Insights in a Development editor build run with `-game`, which is slower than a packaged build. Every case fits within one 60 fps frame (16.67 ms).

| Case | Frame (`FEngineLoop::Tick`) |
| --- | --- |
| Idle on the start screen (average of 951 frames) | 2.94 ms |
| First open of the settings screen | ~13.5 to 15.75 ms |
| Reopening the settings screen | 9.86 ms |
| Tab switch | 3.2 ms |
| Text Size change, to a size not used yet / used before | ~3.8 to 4.1 ms / 2.93 ms |
| Dragging the Master volume slider (average of 467 frames) | 2.72 ms |

- **First open:** about 10.5 to 12 ms of the frame is `AddWidget`. Most of that is the engine building the screen: about 750 UObjects for all four pages and their rows, and their Slate widgets.
  - The project's own code is about 2.6 ms of it: creating the viewmodels (`NativeOnInitialized`, 0.9 ms), the MVVM views connecting their bindings (0.9 ms), and registering the four tabs (0.8 ms).
  - About 1 ms of the viewmodel setup is one call, `GetSupportedFullscreenResolutions`, which asks the graphics driver for every display mode. It's kept where it is, so the list matches the monitor the game is on when the menu opens.
- **Reopen:** CommonUI's stack reuses the screen's UObjects but rebuilds its Slate widgets (see [Lessons learned](#commonui-screens-and-tabs)), so a reopen costs about 60% of the first open instead of almost nothing.
- **Text Size:** each change costs about 1 ms for the click and about 53 MVVM bindings updating. The first time a size is used, Slate also lays out and shapes the text again, about 0.7 ms more. Going back to a size used before reuses Slate's cached shaped text.
- **Volume:** `ApplyVolumes` takes about 11 µs per call while a slider is dragged, so the drag doesn't add a measurable cost.
- **Two optimizations that weren't made:**
  - **Keeping the sound classes in variables** instead of calling `LoadSynchronous` on every volume change. The trace showed that `LoadSynchronous` on a loaded asset only looks up the object, so this would save microseconds.
  - **Registering the tabs once** in On Initialized instead of Construct, to save about 0.8 ms per reopen. The engine source showed that `UCommonTabListWidgetBase::NativeDestruct` removes every tab, so the tabs have to be registered again on every Construct.

To capture a trace, launch the game with tracing enabled (the SlateInsights plugin is enabled for the `slate` channel):

```powershell
UnrealEditor.exe MVVM_Settings.uproject -game -windowed -resx=1920 -resy=1080 "-trace=default,slate" -statnamedevents
```

The settings screen adds bookmarks that show up in the Insights Log view (`Settings: build`, `open`, `tab <name>`, `text size changed`, `apply`, `revert`, and `reset to defaults`), and CPU trace scopes on the viewmodel and audio functions, so each case can be found without searching the timeline.

<details>
<summary>Trace screenshots</summary>

**First open:** the `Settings: build` frame. `AddWidget` creates the settings screen, and most of its time is the engine constructing about 750 UObjects.

![First open frame in Unreal Insights, with the callees of AddWidget expanded down to the settings screen's ConstructObject calls](Docs/Images/profiling-first-open.png)

**Resolution lookup:** in the same frame, `GetSupportedFullscreenResolutions` is 74% of the settings viewmodel's `Initialize`.

![Callees of USettingsViewModel::Initialize, with GetSupportedFullscreenResolutions at 987 µs](Docs/Images/profiling-resolution-lookup.png)

**Reopen:** no settings screen is created, but `Construct` registers the tabs again and creates new tab buttons, and 4.93 ms of `AddWidget` is Slate rebuilding the screen's widgets.

![Reopen frame, with the callees of AddWidget showing RegisterSettingsTab creating WBP_TabButton_C](Docs/Images/profiling-reopen.png)

**Text Size, first use of a size:** shaping the text takes 439 µs.

![Text size change to a new size, with Kerning Only Text Shaping at 439 µs](Docs/Images/profiling-text-size.png)

**Text Size, a size used before:** Slate's cache drops shaping to 55 µs.

![Text size change back to a size used before, with Kerning Only Text Shaping at 55 µs](Docs/Images/profiling-text-size-cached.png)

**Master volume drag:** 141 calls to `ApplyVolumes` take 1.6 ms in total, about 11 µs each. About a quarter of that is waking another thread to process the change.

![Callers and callees of ApplyVolumes over the whole drag, with a count of 141 and 1.6 ms in total](Docs/Images/profiling-volume-drag.png)

</details>

### Enhanced Input vs. CommonUI's input action data table

Moving the menu's actions from CommonUI's input action data table to Enhanced Input was profiled before and after, with the same script on keyboard and on gamepad: idle, open the settings, switch tabs, Apply, Revert, and Back. `USettingsGameViewportClient`, a subclass of CommonUI's viewport client, adds a trace scope on `InputKey` and an `Input: <key>` bookmark for each key press, so every key event is easy to find.

| Measure | Keyboard, before → after | Gamepad, before → after |
| --- | --- | --- |
| `InputKey` per key release (average) | 18 → 28 µs | 11 → 26 µs |
| `InputKey` per key press (average) | 44 → 54 µs | 41 → 52 µs |
| Enhanced Input player input per idle frame (`EnhPIS_*`) | 3.4 → 13.2 µs | 4.7 → 13.2 µs |

- **Routing:** each key event costs about 10 to 15 µs more. CommonUI's router still matches keys in the viewport and runs the action in the same frame, but for an Enhanced Input action it asks Enhanced Input which keys are mapped to it, and that lookup counts toward `InputKey`. Releases are the cleanest measure, since a press also includes whatever the action does.
- **Idle:** Enhanced Input now evaluates `IMC_UI` every frame, whether or not anything is pressed: once for each key mapping (18) and once for each action (9). With no mapping context before, those loops were empty, so this cost grows with the size of the mapping context.
- **Overall:** both are about 10 µs against a frame of about 2.9 ms, around 0.3%, too small to change the frame rate measurably. In exchange, the keys become player-mappable, which the Key Bindings tab uses.

## Lessons learned

### MVVM

- **Order of events:** a widget's MVVM view is created during `UUserWidget::NativeOnInitialized`, and its bindings first run at Construct. Anything in Blueprint that needs the viewmodel or bindings belongs in Event Construct, not On Initialized.
- **Late viewmodels are fine:** setting a *Manual* viewmodel after Construct still works, because MVVM runs that viewmodel's bindings as soon as it's set.
- **The global viewmodel collection shares one instance with every widget that asks for it.** `UMVVMGameSubsystem` (a game instance subsystem from the MVVM plugin) owns the collection, and instances are registered by class and name with `AddViewModelInstance`. A widget whose viewmodel uses *Creation Type: Global Viewmodel Collection* looks up that name when its view initializes, so one FieldNotify change (like `TextScale`) updates every bound widget without passing the viewmodel down the tree.
- **Register global viewmodels before any widget initializes.** `USettingsUISubsystem` registers them in its own `Initialize`, with `InitializeDependency<UMVVMGameSubsystem>()` so the collection exists first. The widget's *Global Viewmodel Identifier* is typed by hand and isn't checked, so a mismatch only shows up as a binding error in the Message Log.
- **Share a viewmodel instance by owning it outside the views:** the root viewmodel moved from the settings screen into a local player subsystem, and each view asks the subsystem for it. Anything that reacts to its changes outside the menu (the previews) moved with it, since a view that's closed or never opened can't apply them.
- **A shared viewmodel outlives the views:** CommonUI's stack pools a closed screen's UObject, so a screen listens to the shared viewmodel (FieldNotify delegates, the Calibrate action) only between Construct and Destruct, or a closed screen would still react.
- **A C++ `BindWidget` that a view binding writes to also needs `BlueprintReadOnly`:** `BindWidget` alone fills the C++ variable from the Widget Blueprint, but Blueprint can't read it, so binding the key button's text to `TextScale` failed with "source is not available at runtime". Widgets added in the designer don't need this, since *Is Variable* already makes them readable. Read-only is enough, because the binding changes the widget's properties, not the variable.
- **A view binding can target the wrong function without an error:** any function that takes the right type compiles. The toggle's value was bound to *Set Is Interactable When Selected* instead of `SetIsOn`, so the switch ignored the saved value and only changed when clicked. `SetIsOn` is a small wrapper, because CommonUI's own *Set Is Selected* has a second parameter and a view binding can only call functions with one.
- **Use global viewmodels for app-wide state, not per-screen or per-player data.** UI-wide settings, a wallet, or connection status fit; settings rows belong on Manual or Property Path viewmodels, and per-player data in split-screen needs a per-player source because the collection is shared across local players.

### CommonUI screens and tabs

- **Open menus with a CommonUI action binding, not an Enhanced Input event, when there's no gameplay:** the binding's prompt comes from the same keys that trigger it, so they can't drift apart. And because only the active widget's actions respond, the start screen's action is inactive while settings is on top of it, so a second press can't open a second screen and no guard is needed.
- **CommonUI's widget stack pools the UObjects but not the Slate widgets:** when a screen is removed, the stack releases it with its Slate widgets, so the next `AddWidget` returns the same UObject (On Initialized doesn't run again) but rebuilds the Slate tree and runs Construct again. Anything set up in Construct, like registering tabs, runs on every open, and a reopen still costs about 60% of the first open.
- **`RegisterTab` doesn't place the button:** it creates the button and adds it to the tab list's selection group, but putting it on screen is up to you (in `HandleTabCreation`). Leave `TabIndex` at `-1` to append; any other value inserts the tab and rebuilds the list, which re-registers tabs in an unpredictable order.
- **The tab list clears its tabs on Destruct**, so guard registration with "tab count is 0" rather than a Do Once.
- **Every screen with *Is Back Handler* gets Back for free:** CommonUI registers it in `NativeConstruct`, so a screen needs no Back button.
- **Removing a screen that isn't on top:** a stack's *Remove Widget* on a widget below the active one drops it without activating anything, so pushing the next screen first and then removing the old one never shows the screen between them.
- **A Blueprint node's output keeps its last value:** reading a node's output from another event gets whatever it held when that node last ran, which may be stale or None. Keep the widget in a variable instead, and clear it once it's removed.
- **A screen's actions stay active under the screens on top of it:** the action router gives input to the top screen first, then to the ones below. A dialog has to be *Modal* (`bIsModal`) to block the settings screen's Apply and Reset.
- **Removing an action binding doesn't delete it:** `RemoveActionBinding` takes it off the widget, but the binding stays registered, so registering the same action again fails with "already bound". Calling `Unregister()` on the handle as well deletes it.
- **`FBindUIActionArgs` needs the GameplayTags module:** CommonUI's binding types use gameplay tags, so registering actions from C++ fails to link without it in `Build.cs`.

### Enhanced Input in CommonUI

- **Turning on Enhanced Input support needs an editor restart:** CommonUI reads the setting when it starts.
- **The mapping context has to be active:** CommonUI finds an Input Action's keys by asking Enhanced Input, so an action whose mapping context isn't applied never fires and shows no prompt. Adding `IMC_UI` to *Default Mapping Contexts* applies it to every local player without any code.
- **Leave *Is Generic Input Action* checked in the action metadata:** unchecked, CommonUI passes the input on to Enhanced Input instead of running its own binding, so the screen's handler never runs.
- **The data table fields become fallbacks:** with Enhanced Input support on, the input data's click and back actions, the tab list's actions, and a Common Action Widget's *Input Actions* are only used when the matching Enhanced Input action is empty, so they're safe to clear. Clear them with *Reset to Default*: clearing only the table leaves the row name, and asset validation warns "No DataTable for row" once the table is deleted.
- **Check the Designer for leftover references:** after the tab list's Class Defaults were cleared, its prompts' Common Action Widgets still held data table rows. The Reference Viewer and the validation warning named the widget but not the part of it, so every Common Action Widget needs checking.
- **Enhanced Input's deferred change notice needs a world:** with `bDeferOnSettingsChangedBroadcast`, `MapPlayerKey` sends its change notice on the next frame through a timer on the user settings' world. The user settings are a save game, so they have no world, and the notice was silently dropped. That notice is what rebuilds the player's mappings, so a new key only worked after a restart, while the key button, which reads our own viewmodel, already showed it. Leaving the option off is still cheap: each notice only marks a rebuild for Enhanced Input's next tick.

### Buttons and styles

- **Pad a CommonUI button through its style:** padding set on a `UCommonButtonBase`'s root widget resets on compile, because the root has no parent slot inside that widget. The button style's *Button Padding* holds, and keeps the padding as the button grows with its text.
- **A CommonButtonStyle's text styles aren't applied automatically:** the button only reports which text style is current. Each button widget handles *On Current Text Style Changed* and passes *Get Current Text Style Class* to its label's *Set Style*.
- **Button style brushes can be textures:** the toggle's Off and On images live in its style's Normal and Selected brushes, so toggling only changes the button's selected state and the style does the rest, including hover and pressed tints.
- **CommonUI runs a button's click before it changes the selected state:** when the click changes a viewmodel value that the selected state is bound to, the binding updates the button first, then the button flips itself back. *Trigger Clicked After Selection* reverses the order, so the two agree.
- **A triggering input action takes the key from the screen:** a button with *Back* as its *Triggering Input Action* registers its own binding, so B pressed the button instead of running the screen's back handler. *Triggered Input Action* only shows the prompt without binding the key, and a Common Bound Action Bar shows the screen's own Back with nothing extra.
- **A `CommonBoundActionButton` only works inside the action bar:** it shows the glyph of the binding the bar gives it and ignores its own triggering input action, so don't reparent a standalone button to it. A separate Blueprint that shares the button style keeps both working.
- **An action bar reuses its buttons:** each refresh hands the pooled buttons to whichever actions are showing, so a style set for one action has to be put back for the next. `USettingsActionButton` sets the style every time it's given an action, not just for Apply.

### Input and navigation

- **Slate's default navigation goes by screen position, not by row:** it moves to the nearest focusable widget whose position overlaps the focused one in that direction. From an option row's right arrow, the toggle below sat outside that column and was skipped (from a wide slider it wasn't). Handling up and down in the row base class makes navigation follow the rows instead of the layout.
- **Navigation skips widgets that aren't hit-testable:** setting focus directly ignores hit-testability, but up, down, left, and right only move to widgets that are both focusable and hit-testable. The row buttons need *Visible*, while the action bar's buttons stay *Not Hit-Testable (Self Only)* to keep them out of navigation.
- **Keeping buttons out of gamepad focus beat tuning the layout:** making the tab and action bar buttons non-focusable fixed focus jumping to the wrong place, and *Wrap* navigation on each tab's list handles looping.
- **Sliders need *Requires Controller Lock* turned off** to change value with left and right on a gamepad. Otherwise they wait for an Accept press first, which CommonUI consumes.
- **A row instance can keep a stale *Desired Focus Widget*:** the property is saved on each row placed in a tab, but the instance doesn't show it in the Details panel, so after the toggle's button was replaced its instances still pointed at nothing. `USettingRowWidget` always uses the row class's own setting, including none for the option row, and logs a warning if a row has none and isn't focusable. It does the same for the buttons inside a row: the toggle and Calibrate buttons kept an old setting that pointed at their image, and a CommonUI button with a *Desired Focus Widget* makes its inner button unfocusable, so Enter did nothing.
- **A *Desired Focus Widget* that can't take focus fails silently:** Slate gives focus to the nearest focusable parent instead, which was the row itself. The key binding row looked highlighted, but Enter did nothing and up and down skipped it, until *Is Focusable* was ticked on the key button's Class Defaults and on both instances. Slate's event logger found it (`SlateDebugger.Event.LogFocusEvent 1`, `SlateDebugger.Event.LogInputEvent 1`, then `SlateDebugger.Event.Start` and `Stop`), and `USettingRowWidget` now logs a warning on construct for this case too.
- **If a *Desired Focus Widget* change reverts on compile,** close and reopen the widget. The editor's preview can go stale and write the value to an old class.
- **Slate's focus rectangle only shows after navigation:** with the default *Render Focus Rule* (*Navigation Only*), a row focused by a tab switch had no outline but a row reached with the D-pad did, and only the slider drew one. With a custom focus state in place, *Never* removes the mismatch.
- **CommonUI's button styles have no focus brush:** they cover normal, hovered, pressed, selected, and disabled, so a button reached by keyboard or gamepad can look the same as any other. `WBP_KeyBindingButton` and `WBP_DialogButton` draw their own focus outline: an image that *On Focus Received* shows and *On Focus Lost* hides.
- **Changing the gamepad type moves focus:** CommonUI treats `SetGamepadInputType` as an input method change, and the active screen refocuses its desired focus target right away, so changing Button Prompts sent focus to the first row. `USettingsInputSubsystem` remembers the focused widget before the change and restores it afterwards.
- **CommonUI turns an unused gamepad A press into a mouse click:** if no input action handles it, the click lands at the center of the focused widget. On a slider that set the value to the middle, and on an option row that took focus itself, it clicked empty space and focus was lost. `USettingsActionRouter` subclasses CommonUI's action router (CommonUI creates a subclass instead of its own), and its analog cursor skips the click when a slider or a row has focus. The key capture dialog is on that list too: without it, A became a click on the dialog and never reached its key handling, so it was neither bound nor rejected.
- **Slate's navigation events don't say whether a key is held:** Slate turns a held key's repeats into navigation events without the repeat flag, so checking it in `NativeOnNavigation` never caught one. The row checks the key event in `NativeOnKeyDown` instead and swallows repeats of left and right.
- **A subsystem dependency sets the startup order, not the shutdown order:** `InitializeDependency` made CommonUI's input subsystem start first, but it had already shut down when `USettingsInputSubsystem::Deinitialize` ran, so unsubscribing from its gamepad-detection event crashed when PIE stopped. Listeners added with `AddUObject` are skipped once destroyed, so there's no need to unsubscribe.
- ***Default Gamepad Name* must match a controller data's *Gamepad Name*,** not its display name. The valid names are the ones in the controller data's *Gamepad Name* dropdown (`Generic` plus each platform with a dedicated gamepad, such as `XSX`, `PS5`, and `Switch2`). The Common Input Settings field is typed in by hand and isn't checked, so a typo just leaves the prompts blank.

### Layout and text scaling

- **Size Boxes can scale with the text too:** a conversion function (a pure, const widget function) turns the global `TextScale` into a *Width Override*, so fixed-width columns grow with the font instead of clipping or shrinking it.
- **A Common Action Widget's icon ignores a Size Box:** it draws the icon centered at the brush's image size, so a bigger box only adds empty space. A Scale Box set to *User Specified* scales it, and its own size grows so the layout makes room.
- **A Border's Render Opacity fades its children too,** so the row highlight sits behind the content as a sibling in an Overlay instead of wrapping it.
- **A Scroll Box doesn't follow focus by default:** *Scroll When Focus Changes* starts as *No Scroll*, so keyboard and gamepad focus can move to a row that's out of view.
- **A Scroll Box has two thickness settings:** its own *Scrollbar Thickness* (9 by default) overrides the *Thickness* inside *Bar Style*, so setting only the style's left the scrollbar sprites squashed to less than half their width.

### Brightness

- **Display gamma affects the UI and the editor:** `DisplayGamma` is applied when the final image is drawn, so Slate's UI changes with it, and in PIE it's the same value the editor uses. Restoring the editor's gamma when PIE ends keeps a test from leaving the editor too bright or too dark.
- **Pick the calibration squares in sRGB:** their colors are set in the color picker's *Hex sRGB* field, since the linear values for near-black are too small to set reliably.

### Audio

- **A sound class's parent is set from the parent:** a Sound Class has no editable Parent Class, so the tree is built by adding children to each parent's *Child Classes*.
- **The Sound Mix asset is listed as *Sound Class Mix* under *Audio → Legacy*:** Epic now points new projects to Audio Modulation's Control Bus Mixes, but class overrides on a sound mix are still supported and are all a volume menu needs.
- **Pressed vs. Clicked sounds:** *Pressed* plays as soon as the button goes down, while *Clicked* plays only when the press completes (a mouse press released off the button never clicks). Pressed feels more responsive, so every button style uses it.
- **CommonUI's Hovered sound only plays for the mouse:** gamepad and keyboard focus don't count as hovering, so the row focus sound comes from the row's own highlight logic instead of the button style.
- **A slider's On Value Changed fires for every step of a drag:** the slider tracks mouse capture and skips the tick while dragging, then plays one tick when the drag ends. It also only ticks while the slider has focus (see the next point).
- **A binding fires a slider's On Value Changed too:** the binding sets the value through `SetValue`, which broadcasts the event like a player's change does. Dragging the calibration screen's slider also moved the Graphics tab's Brightness slider behind it, since both share a viewmodel, and that one ticked for every step because nobody was dragging it. Checking *Has Any User Focus* limits the sound to the slider the player is using.

### Localization

- **`LOCTABLE_FROMFILE_GAME` needs literal arguments:** the localization gatherer reads that line as text to find the CSV, so passing the table ID or path through a macro or variable breaks the gather.
- **The editor ignores the saved language:** a packaged game reads `[Internationalization] Language` from `GameUserSettings.ini` at startup, but the editor and PIE skip it and use *Preview Game Language*. `USettingsLanguageSubsystem` applies the saved language itself when PIE starts, through the same preview, which PIE turns off again when it stops.
- **Packaged builds don't include the string table CSV by default:** it isn't an asset, so its folder is added to *Directories to Always Stage as UFS* in the packaging settings.

### Packaging

- **`GIsEditor` doesn't keep editor-only code out of a packaged game:** it's checked while the game runs, so the code inside it still has to compile. `SetLanguage` called `EnableGameLocalizationPreview`, which only exists in editor builds, so packaging failed until the block was wrapped in `#if WITH_EDITOR`. PIE and `-game` both run the editor build, so only compiling the game target (which packaging does) catches this.
- **Staging rejects folders named after consoles:** names like `Nintendo` and `PS5` usually mean confidential SDK files, so packaging stopped at the button icon folders even though the icons are CC0. `+AllowedDirectories` entries under `[Staging]` in `DefaultGame.ini` allow just those two folders, and the check still covers the rest of the project.
- **Key names stay in the editor's language in PIE:** they come from Unreal's own translations, and PIE's language preview only switches the game's text. With the menu in German, the key capture message said "Left" in PIE but "Links" in the packaged game, so check engine text in a packaged build before treating it as a missing translation.

### Profiling

- **Measure before optimizing:** both obvious fixes in the profiling pass (caching the sound classes and registering the tabs once) turned out not to be worth making, one from the trace and one from the engine source.
- **Report a whole frame, not one event:** in Insights, a selection that only covers an event cuts `FEngineLoop::Tick` off at the event's length. Select the frame with its *Frame* bar or the time ruler, and check that Tick shows Count 1. Bookmarks (`TRACE_BOOKMARK`) in the Log view make the frames easy to find.
- **Compare key releases, not presses:** a press includes everything its action does, so releases show the cost of routing input most clearly. Single presses vary a lot between runs.
- **Slate caches shaped text by font and size:** the first change to a new text size spends about 0.45 ms shaping the text, but going back to a size already used drops that to about 0.05 ms.

## Getting started

### Requirements

- Unreal Engine 5.8
- Visual Studio 2022 or later with the C++ game development workload (the included `.vsconfig` lists the required components), or JetBrains Rider
- [Git LFS](https://git-lfs.com/) (binary assets such as `.uasset` and `.umap` are stored in LFS)

### Build and run

1. Clone the repository, then run `git lfs pull` if your Git client didn't fetch LFS files automatically.
2. Right-click `MVVM_Settings.uproject` and choose **Generate Visual Studio project files**.
3. Open `MVVM_Settings.sln`, set the configuration to **Development Editor**, and build.
4. Launch the editor from Visual Studio, or open `MVVM_Settings.uproject` directly.
5. To see the menu in German, pick Deutsch in the Language setting and press Apply, or set Editor Preferences → Region & Language → *Preview Game Language* to German before playing (a language saved with the Language setting takes priority in PIE), or launch a standalone game with `-culture=de`.

### Running the tests

The viewmodels have automation tests in `Source/MVVM_SettingsTests`, an editor-only module, so they never ship with the game. They create viewmodels directly, without any widgets, and cover:

- **Rows:** clamping, dirty tracking, Revert and committing a baseline, option wrapping, action rows broadcasting only while editable, and that a change notifies MVVM bindings once (through the same FieldNotify delegates the bindings use)
- **Tabs:** the quality preset and its four settings, the settings that lock others (Resolution, Subtitle Background, Vibration, Button Prompts), language names and fallbacks, which settings preview live, the Calibrate action row, and loading and saving each tab, including Brightness
- **Root:** unsaved-change tracking, listing the settings that changed, Revert across tabs, Reset to defaults, and finding tabs by ID
- **Brightness:** mapping the setting to the engine's display gamma
- **Key bindings:** loading keys as the baseline, revert and reset, swapping, unchanged keys, reserved and wrong-device keys, and a changed key counting as an unsaved change

Loading and saving go through a temporary settings object, so the tests never change `GameUserSettings.ini`. `ApplyChanges` isn't tested for the same reason, and neither is loading or saving key bindings through Enhanced Input, which needs a local player.

To run them in the editor, open Tools → Session Frontend → Automation and run `MVVM_Settings`. From the command line:

```powershell
UnrealEditor-Cmd.exe MVVM_Settings.uproject -ExecCmds="Automation RunTests MVVM_Settings; Quit" -unattended -nullrhi -nosplash
```

## Project layout

| Folder | Contents |
| --- | --- |
| `Config/` | Engine, game, and editor settings |
| `Config/Localization/` | Localization Dashboard step configs (generated) |
| `Content/Audio/Classes/` | Sound class tree for the volume sliders |
| `Content/Audio/Mixes/` | Sound mix the volume settings are applied through |
| `Content/Audio/UI/` | Menu sound waves |
| `Content/Localization/StringTables/` | Settings string table (CSV) |
| `Content/Localization/Game/` | Gathered text, translations (.po), and compiled .locres per culture |
| `Content/Maps/` | MainMenu startup map |
| `Content/UI/Art/Cinder/` | Cinder UI sprites used by the menu |
| `Content/UI/Fonts/` | The menu's fonts |
| `Content/UI/Input/` | CommonUI input data, input mapping context, action metadata, and controller data |
| `Content/UI/Input/Actions/` | Input Actions for every menu action |
| `Content/UI/Input/Icons/` | Button prompt icons per input type |
| `Content/UI/Menu/` | Menu root, start screen, settings screen, quick settings, discard changes dialog, exit dialog, brightness calibration screen, and key capture dialog |
| `Content/UI/Tabs/` | Tab list and tab button, with their button and text styles |
| `Content/UI/Pages/` | One page widget per settings tab |
| `Content/UI/Rows/` | Option, slider, toggle, action, and key binding rows, the row and key buttons, and their styles |
| `Content/UI/ActionBar/` | The action bar's button, with its button and text styles |
| `Source/MVVM_Settings/Settings/` | User settings class (the model), UI, menu, audio, input, language, and brightness subsystems, audio and input project settings, Enhanced Input user settings, and the string table macro |
| `Source/MVVM_Settings/ViewModels/` | Root, tab, and row viewmodels |
| `Source/MVVM_Settings/UI/` | C++ base classes for widgets, the scalable text block, the action bar and its button, the action router, and the viewport client |
| `Source/MVVM_SettingsTests/` | Editor-only automation tests for the viewmodels |
| `SourceAssets/Audio/` | Original sound files the menu sounds were imported from |
| `SourceAssets/UI/Cinder/` | Original images the Cinder UI sprites were imported from |
| `SourceAssets/UI/Fonts/` | Original font files and their licenses |

Binary assets under `Content/` and the source audio and images are stored in Git LFS.

## Roadmap

- [x] **1. Setup:** enable the ModelViewViewModel and CommonUI plugins, add module dependencies, configure `CommonGameViewportClient` and CommonUI input data
- [x] **2. One working binding:** an audio viewmodel with one `FieldNotify` property, bound two-way to a slider
- [x] **3. All four tabs:** per-tab viewmodels, a CommonUI tabbed screen, reusable row widgets, graphics preset logic
- [x] **4. Apply, revert, and save:** persistence and an unsaved-changes confirmation dialog
- [x] **5. Input, localization, and accessibility:** full navigation, string tables, German test language, text scaling
- [x] **6. Polish and profile:** transitions, focus states, and UI sounds, an Unreal Insights profiling pass, and a short [demo video](#demo)

### Stretch goals

- [x] **Key remapping** with Enhanced Input (see [Key remapping](#key-remapping))
- [x] **Button Prompts option** to pick the gamepad icon style (Auto, Xbox, PlayStation, Nintendo)
- [x] **Tab switching prompts:** action widgets beside the tab buttons showing Q/E and LB/RB
- [x] **Language setting** to switch the game's language at runtime, listing every culture with compiled translations
- [x] **Enhanced Input comparison:** CommonUI's data-table input actions versus its Enhanced Input support (see [Enhanced Input vs. data table actions](#enhanced-input-vs-commonuis-input-action-data-table))
- [x] **Brightness calibration screen** with a Brightness setting, opened from the Graphics tab and on first launch
- [x] **Automated viewmodel tests** (see [Running the tests](#running-the-tests))
- [x] **A second compact view** bound to the same viewmodels (see [Quick settings](#quick-settings))

## Credits

- Input prompt icons from the [Input Prompts](https://kenney.nl/assets/input-prompts) pack by [Kenney](https://kenney.nl), released under CC0
- Menu sounds from the [Interface Sounds](https://kenney.nl/assets/interface-sounds) pack by [Kenney](https://kenney.nl), released under CC0
- UI sprites from [Cinder UI](https://ashbloomgames.itch.io/cinder-ui) by Ashbloom Games, used with permission
- Fonts: [Lora](https://github.com/cyrealtype/Lora-Cyrillic) by The Lora Project Authors and [Inter](https://github.com/rsms/inter) by The Inter Project Authors, both under the SIL Open Font License 1.1 (see `SourceAssets/UI/Fonts`)

## Resources

- [UMG Viewmodel for Unreal Engine](https://dev.epicgames.com/documentation/en-us/unreal-engine/umg-viewmodel-for-unreal-engine) (Epic documentation)
- [UMVVMViewModelBase API reference](https://dev.epicgames.com/documentation/unreal-engine/API/Plugins/ModelViewViewModel/UMVVMViewModelBase?lang=en-US)
- [Inside Unreal: Introduction to Common UI](https://forums.unrealengine.com/t/inside-unreal-introduction-to-common-ui/610301)
