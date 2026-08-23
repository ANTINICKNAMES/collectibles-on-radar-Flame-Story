#include "Settings.h"
#include "IniReader.h"

const uint32 Settings::KEY_CODE_ON_OFF = VK_F12;

uint32 Settings::nKeyCodeOnOff = Settings::KEY_CODE_ON_OFF;
bool Settings::bModEnabledByDefault = false;

bool Settings::bDrawPackages = true;
bool Settings::bDrawTags = true;
bool Settings::bDrawStashes = true;
bool Settings::bDrawMoney = true;
bool Settings::bDrawChests = true;
bool Settings::bDrawBribes = true;
bool Settings::bDrawArmours = true;
bool Settings::bDrawWeapons = true;
bool Settings::bDrawFoodVendor = true;
bool Settings::bDrawVendingMachine = true;
bool Settings::bDrawATM = true;
bool Settings::bDrawNearest = true;

const CRGBA Settings::COLOR_PACKAGE(255, 0, 220);
const CRGBA Settings::COLOR_TAG(85, 255, 85);
const CRGBA Settings::COLOR_STASH(200, 200, 200);
const CRGBA Settings::COLOR_MONEY(20, 150, 20);
const CRGBA Settings::COLOR_CHEST(127, 106, 0);
const CRGBA Settings::COLOR_ATM(182, 255, 0);
const CRGBA Settings::COLOR_DEFAULT(255, 255, 255);
const CRGBA Settings::COLOR_RED(255, 0, 0);
const CRGBA Settings::COLOR_GREEN(0, 255, 0);
const CRGBA Settings::COLOR_BLUE(0, 0, 255);

CRGBA Settings::RGBA_colorPackage(Settings::COLOR_PACKAGE);
CRGBA Settings::RGBA_colorTag(Settings::COLOR_TAG);
CRGBA Settings::RGBA_colorStash(Settings::COLOR_STASH);
CRGBA Settings::RGBA_colorMoney(Settings::COLOR_MONEY);
CRGBA Settings::RGBA_colorChest(Settings::COLOR_CHEST);
CRGBA Settings::RGBA_colorATM(Settings::COLOR_ATM);

CRGBA Settings::RGBA_colorBribe(Settings::COLOR_DEFAULT);
CRGBA Settings::RGBA_colorArmour(Settings::COLOR_DEFAULT);
CRGBA Settings::RGBA_colorWeapon(Settings::COLOR_DEFAULT);
CRGBA Settings::RGBA_colorFoodVendor(Settings::COLOR_RED);
CRGBA Settings::RGBA_colorVendingMachine(Settings::COLOR_BLUE);

void Settings::ReadConfiguration() {
    CIniReader iniReader("");

    // [MAIN]

    nKeyCodeOnOff = static_cast<uint32>(iniReader.ReadInteger("MAIN", "on_off_key", static_cast<int>(KEY_CODE_ON_OFF)));
    bModEnabledByDefault = iniReader.ReadBoolean("MAIN", "activated_by_default", false);

    bDrawPackages = iniReader.ReadBoolean("MAIN", "show_packages", true);

    bDrawTags = iniReader.ReadBoolean("MAIN", "show_tags", true);

    bDrawStashes = iniReader.ReadBoolean("MAIN", "show_stashes", true);
    bDrawMoney = iniReader.ReadBoolean("MAIN", "show_money", true);
    bDrawChests = iniReader.ReadBoolean("MAIN", "show_chests", true);

    bDrawBribes = iniReader.ReadBoolean("EXTRA", "show_bribes", false);
    bDrawArmours = iniReader.ReadBoolean("EXTRA", "show_armours", false);
    bDrawWeapons = iniReader.ReadBoolean("EXTRA", "show_weapons", false);

    bDrawFoodVendor = iniReader.ReadBoolean("EXTRA", "show_food_vendor", true);
    bDrawVendingMachine = iniReader.ReadBoolean("EXTRA", "show_vending_machine", true);
    bDrawATM = iniReader.ReadBoolean("EXTRA", "show_atm", true);

    bDrawNearest = iniReader.ReadBoolean("MAIN", "show_nearest", true);

    // [COLORS]

    RGBA_colorPackage.Set(ConvertStringValueToRGBA(iniReader.ReadString("COLORS", "color_package", ""), COLOR_PACKAGE.ToInt()));

    RGBA_colorTag.Set(ConvertStringValueToRGBA(iniReader.ReadString("COLORS", "color_tag", ""), COLOR_TAG.ToInt()));

    RGBA_colorStash.Set(ConvertStringValueToRGBA(iniReader.ReadString("COLORS", "color_stash", ""), COLOR_STASH.ToInt()));
    RGBA_colorMoney.Set(ConvertStringValueToRGBA(iniReader.ReadString("COLORS", "color_money", ""), COLOR_MONEY.ToInt()));
    RGBA_colorChest.Set(ConvertStringValueToRGBA(iniReader.ReadString("COLORS", "color_chest", ""), COLOR_CHEST.ToInt()));

    RGBA_colorBribe.Set(ConvertStringValueToRGBA(iniReader.ReadString("EXTRA", "color_bribe", ""), COLOR_DEFAULT.ToInt()));
    RGBA_colorArmour.Set(ConvertStringValueToRGBA(iniReader.ReadString("EXTRA", "color_armour", ""), COLOR_DEFAULT.ToInt()));
    RGBA_colorWeapon.Set(ConvertStringValueToRGBA(iniReader.ReadString("EXTRA", "color_weapon", ""), COLOR_DEFAULT.ToInt()));
    RGBA_colorFoodVendor.Set(ConvertStringValueToRGBA(iniReader.ReadString("EXTRA", "color_food_vendor", ""), COLOR_RED.ToInt()));
    RGBA_colorVendingMachine.Set(ConvertStringValueToRGBA(iniReader.ReadString("EXTRA", "color_vending_machine", ""), COLOR_BLUE.ToInt()));
    RGBA_colorATM.Set(ConvertStringValueToRGBA(iniReader.ReadString("EXTRA", "color_atm", ""), COLOR_ATM.ToInt()));
}

uint32 Settings::ConvertStringValueToRGBA(const std::string& str, unsigned int defaultValue)
{
    try
    {
        char color[9] = "ffffffff";
        str.copy(color, str.size() - 1, 1);
        return static_cast<unsigned int>(std::stoul(color, nullptr, 16));
    }
    catch (...)
    {
    }

    return defaultValue;
}