// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "Internationalization/StringTableRegistry.h"

// ID of the string table loaded from Content/Localization/StringTables/SettingsStrings.csv
#define SETTINGS_STRING_TABLE_ID "SettingsStrings"

// Looks up a key in the settings string table
#define SETTINGS_TEXT(Key) LOCTABLE(SETTINGS_STRING_TABLE_ID, Key)
