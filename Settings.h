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
	static bool bDrawFoodVendor;
	static bool bDrawVendingMachine;
	static bool bDrawATM;

	static bool bDrawNearest;

	static const CRGBA COLOR_PACKAGE;
	static const CRGBA COLOR_TAG;
	static const CRGBA COLOR_STASH;
	static const CRGBA COLOR_MONEY;
	static const CRGBA COLOR_CHEST;
	static const CRGBA COLOR_ATM;
	static const CRGBA COLOR_DEFAULT;
	static const CRGBA COLOR_RED;
	static const CRGBA COLOR_GREEN;
	static const CRGBA COLOR_BLUE;

	static CRGBA RGBA_colorPackage;

	static CRGBA RGBA_colorTag;

	static CRGBA RGBA_colorStash;
	static CRGBA RGBA_colorMoney;
	static CRGBA RGBA_colorChest;

	static CRGBA RGBA_colorBribe;
	static CRGBA RGBA_colorArmour;
	static CRGBA RGBA_colorWeapon;

	static CRGBA RGBA_colorFoodVendor;
	static CRGBA RGBA_colorVendingMachine;
	static CRGBA RGBA_colorATM;

public:
	static void ReadConfiguration();
	static uint32 ConvertStringValueToRGBA(const std::string& str, unsigned int defaultValue);
};