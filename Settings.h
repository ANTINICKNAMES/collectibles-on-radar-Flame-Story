#pragma once

#include <CRGBA.h>

class Settings
{
public:
	static const uint32 KEY_CODE_ON_OFF;

	static uint32 nKeyCodeOnOff;
	static bool bModEnabledByDefault;

	// Pickup Pool
	static bool bDrawPackages;

	// Tag Pool
	static bool bDrawTags;

	// Script Collectables
	static bool bDrawStashes;
	static bool bDrawMoney;
	static bool bDrawChests;

	static bool bDrawBribes;
	static bool bDrawArmours;
	static bool bDrawWeapons;

	static bool bDrawNearest;

	static const CRGBA COLOR_PACKAGE;
	static const CRGBA COLOR_TAG;
	static const CRGBA COLOR_STASH;
	static const CRGBA COLOR_MONEY;
	static const CRGBA COLOR_CHEST;
	static const CRGBA COLOR_DEFAULT;

	static CRGBA RGBA_colorPackage;

	static CRGBA RGBA_colorTag;

	static CRGBA RGBA_colorStash;
	static CRGBA RGBA_colorMoney;
	static CRGBA RGBA_colorChest;

	static CRGBA RGBA_colorBribe;
	static CRGBA RGBA_colorArmour;
	static CRGBA RGBA_colorWeapon;

public:
	static void ReadConfiguration();
	static uint32 ConvertStringValueToRGBA(const std::string& str, unsigned int defaultValue);
};