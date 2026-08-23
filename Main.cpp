#include <plugin.h> // Plugin-SDK version 1002 from 2025-12-09 23:18:09

#include <vector>

#include <CHud.h>
#include <CMenuManager.h>
#include <CPickups.h>
#include <CRadar.h>
#include <CTheScripts.h>
#include <CTagManager.h>

#include "Settings.h"

using namespace plugin;
using namespace std;

// FECleoPlugin

HMODULE FECleoPlugin_Module;

enum
{
    COLLECTIBLETYPE_NARKO,
    COLLECTIBLETYPE_MONEY,
    COLLECTIBLETYPE_CHEST,
    COLLECTIBLETYPE_MAXCOUNT
};

/*

vector<CVector> FECCollectibles::positions[COLLECTIBLETYPE_NARKO]   : 0x103220E4 (offset : 0x3220E4 | size : 12)
vector<CVector> FECCollectibles::rotations[COLLECTIBLETYPE_NARKO]   : 0x10322108 (offset : 0x322108 | size : 12)
vector<int>     FECCollectibles::states[COLLECTIBLETYPE_NARKO]      : 0x1032212C (offset : 0x32212C | size : 4)

vector<CVector> FECCollectibles::positions[COLLECTIBLETYPE_MONEY]   : 0x103220F0 (offset : 0x3220F0 | size : 12)
vector<CVector> FECCollectibles::rotations[COLLECTIBLETYPE_MONEY]   : 0x10322114 (offset : 0x322114 | size : 12)
vector<int>     FECCollectibles::states[COLLECTIBLETYPE_MONEY]      : 0x10322130 (offset : 0x322130 | size : 4)

vector<CVector> FECCollectibles::positions[COLLECTIBLETYPE_CHEST]   : 0x103220FC (offset : 0x3220FC | size : 12)
vector<CVector> FECCollectibles::rotations[COLLECTIBLETYPE_CHEST]   : 0x10322120 (offset : 0x322120 | size : 12)
vector<int>     FECCollectibles::states[COLLECTIBLETYPE_CHEST]      : 0x10322134 (offset : 0x322134 | size : 4)

vector<CVector> FECCollectibles::positions[COLLECTIBLETYPE_MAXCOUNT]    size = 36 (12 * COLLECTIBLETYPE_MAXCOUNT)
vector<CVector> FECCollectibles::rotations[COLLECTIBLETYPE_MAXCOUNT]    size = 36 (12 * COLLECTIBLETYPE_MAXCOUNT)
vector<int>     FECCollectibles::states[COLLECTIBLETYPE_MAXCOUNT] 		size = 12 (4 * COLLECTIBLETYPE_MAXCOUNT)

MAIN.SCM

hNarko[128] 	 : 1180
hNarkoFoundCount : 1308
hNarkoCount 	 : 1309

hMoney[128] 	 : 1310
hMoneyFoundCount : 1438

hChest[64]  	 : 1439
hChestFoundCount : 1503

*/

constexpr uintptr FECCollectibles__StashesPositionsOffset = 0x3220E4;   // CVector
constexpr uintptr FECCollectibles__StashesRotationsOffset = 0x322108;   // CVector
constexpr uintptr FECCollectibles__StashesStatesOffset = 0x32212C;      // bool

constexpr uintptr FECCollectibles__MoneyPositionsOffset = 0x3220F0;  // CVector
constexpr uintptr FECCollectibles__MoneyRotationsOffset = 0x322114;  // CVector
constexpr uintptr FECCollectibles__MoneyStatesOffset = 0x322130;     // bool

constexpr uintptr FECCollectibles__ChestsPositionsOffset = 0x3220FC;  // CVector
constexpr uintptr FECCollectibles__ChestsRotationsOffset = 0x322120;  // CVector
constexpr uintptr FECCollectibles__ChestsStatesOffset = 0x322134;     // bool

// SCM
uint8* ScriptSpace;

constexpr uint16 nStash_SCMvarArrayNum = 1180;
constexpr uint16 nStashFoundCount_varNum = 1308;
constexpr uint16 nStashCount_varNum = 1309;

constexpr uint16 nMoney_SCMvarArrayNum = 1310;
constexpr uint16 nMoneyFoundCount_varNum = 1438;

constexpr uint16 nChest_SCMvarArrayNum = 1439;
constexpr uint16 nChestFoundCount_varNum = 1503;

static bool bModEnabled;
static int nKeyPressTime;

constexpr uint32 MI_VC_PACKAGE = 1276;

constexpr uint32 MI_BRIBE_MODEL = 1247;
constexpr uint32 MI_ARMOUR_MODEL = 1242;

constexpr uint32 MIN_WEAPON_MODEL = 330;
constexpr uint32 MAX_WEAPON_MODEL = 372;

// Food vendors
constexpr uint32 CHILLIDOGCART = 1340;
constexpr uint32 ICESCART_PROP = 1341;
constexpr uint32 NOODLECART_PROP = 1342;

// Vending machines
constexpr uint32 CJ_EXT_SPRUNK = 955;
constexpr uint32 CJ_EXT_CANDY = 956;
constexpr uint32 VENDMACH = 1209;
constexpr uint32 VENDMACHFD = 1302;
constexpr uint32 CJ_SPRUNK1 = 1775;
constexpr uint32 CJ_CANDYVENDOR = 1776;
constexpr uint32 VENDIN3 = 1977;

// ATM
constexpr uint32 KMB_ATM1 = 2942;

struct Main
{

    Main()
    {
        plugin::Events::initRwEvent += []
            {
                Settings::ReadConfiguration();
                bModEnabled = Settings::bModEnabledByDefault;

                FECleoPlugin_Module = GetModuleHandle("FECleoOpcodes.SA.cleo");

                // init ScriptSpace here
                ScriptSpace = (uint8*)plugin::patch::GetUInt(0x44CA42 + 2);
            };

        plugin::Events::gameProcessEvent += []
            {
                if (plugin::KeyPressed(Settings::nKeyCodeOnOff) && CTimer::m_snTimeInMillisecondsPauseMode - nKeyPressTime > 200)
                {
                    bModEnabled = !bModEnabled;
                    CHud::SetHelpMessage(bModEnabled ? "Collectibles on radar ON" : "Collectibles on radar OFF", true, false, false);
                    nKeyPressTime = CTimer::m_snTimeInMillisecondsPauseMode;

                    if (bModEnabled) Settings::ReadConfiguration();
                }
            };

        plugin::Events::drawBlipsEvent += []
            {
                CPlayerPed* pPlayerPed = FindPlayerPed();
                if (bModEnabled && pPlayerPed)
                {
                    const CVector& pPlayerPos = FindPlayerCentreOfWorld_NoSniperShift(0);
                    DrawFoodVendors(pPlayerPos);
                    DrawVendingMachines(pPlayerPos);
                    DrawATM(pPlayerPos);
                    DrawPickups(pPlayerPos);
                    DrawTags(pPlayerPos);
                    DrawScriptCollectables(pPlayerPos);
                }
            };
    }

    static void DrawFoodVendors(const CVector& pPlayerPos)
    {
        if (!Settings::bDrawFoodVendor)
            return;

        static CVector2D radarSpace, screenSpace;

        bool drawDummyObject = true; // draw the nearest Dummy Object outside range
        float nearestDummyObject = 9999999.f; // nearest Dummy Object distance
        CDummy* pNearestDummyObject = nullptr; // index of the nearest Dummy Object

        for (CDummy* pObject : CPools::ms_pDummyPool)
        {
            uint32 nObjectModel = pObject->m_nModelIndex;
            if (nObjectModel != CHILLIDOGCART
                && nObjectModel != ICESCART_PROP
                && nObjectModel != NOODLECART_PROP
                || pObject->m_nAreaCode > 0
                )
                continue;

            const CVector pPos = pObject->GetPosition();
            const float distance = DistanceBetweenPoints(CVector2D(pPlayerPos), CVector2D(pPos));

            if (distance < CRadar::m_radarRange || FrontEndMenuManager.m_bDrawRadarOrMap)
            {
                CRadar::TransformRealWorldPointToRadarSpace(radarSpace, CVector2D(pPos));
                CRadar::TransformRadarPointToScreenSpace(screenSpace, radarSpace);

                int mode = RADAR_TRACE_LOW;
                if (pPos.z - pPlayerPos.z <= 2.f)
                {
                    if (pPos.z - pPlayerPos.z < -4.f) mode = RADAR_TRACE_HIGH;
                    else mode = RADAR_TRACE_NORMAL;
                }

                drawDummyObject = false;

                CRadar::ShowRadarTraceWithHeight(screenSpace.x, screenSpace.y, 1,
                    Settings::RGBA_colorFoodVendor.r, Settings::RGBA_colorFoodVendor.g, Settings::RGBA_colorFoodVendor.b, Settings::RGBA_colorFoodVendor.a, mode);
            }
            else 
            {
                if (Settings::bDrawNearest)
                {
                    if (drawDummyObject && distance < nearestDummyObject)
                    {
                        nearestDummyObject = distance;
                        pNearestDummyObject = pObject;
                    }
                }
            }
        }

        if (!Settings::bDrawNearest || FrontEndMenuManager.m_bDrawRadarOrMap)
            return;

        if (drawDummyObject && pNearestDummyObject)
        {
            if (pNearestDummyObject == nullptr)
                return;

            const CVector& pDummyPos = pNearestDummyObject->GetPosition();// Util::s_tagList[indexTag].tag->pos;

            CRadar::TransformRealWorldPointToRadarSpace(radarSpace, CVector2D(pDummyPos));
            CRadar::LimitRadarPoint(radarSpace);
            CRadar::TransformRadarPointToScreenSpace(screenSpace, radarSpace);

            int mode = RADAR_TRACE_LOW;
            if (pDummyPos.z - pPlayerPos.z <= 2.f)
            {
                if (pDummyPos.z - pPlayerPos.z < -4.f) mode = RADAR_TRACE_HIGH;
                else mode = RADAR_TRACE_NORMAL;
            }

            CRadar::ShowRadarTraceWithHeight(screenSpace.x, screenSpace.y, 1,
                Settings::RGBA_colorFoodVendor.r, Settings::RGBA_colorFoodVendor.g, Settings::RGBA_colorFoodVendor.b, Settings::RGBA_colorFoodVendor.a, mode);
        }
    }

    static void DrawVendingMachines(const CVector& pPlayerPos)
    {
        if (!Settings::bDrawVendingMachine)
            return;

        static CVector2D radarSpace, screenSpace;

        bool drawDummyObject = true; // draw the nearest Dummy Object outside range
        float nearestDummyObject = 9999999.f; // nearest Dummy Object distance
        CDummy* pNearestDummyObject = nullptr; // index of the nearest Dummy Object

        for (CDummy* pDummy : CPools::ms_pDummyPool)
        {
            uint32 nDummyModel = pDummy->m_nModelIndex;
            if (nDummyModel != CJ_EXT_SPRUNK
                && nDummyModel != CJ_EXT_CANDY
                && nDummyModel != VENDMACH
                && nDummyModel != VENDMACHFD
                && nDummyModel != CJ_SPRUNK1
                && nDummyModel != CJ_CANDYVENDOR
                && nDummyModel != VENDIN3
                || pDummy->m_nAreaCode > 0
                )
                continue;

            const CVector pPos = pDummy->GetPosition();
            const float distance = DistanceBetweenPoints(CVector2D(pPlayerPos), CVector2D(pPos));

            if (distance < CRadar::m_radarRange || FrontEndMenuManager.m_bDrawRadarOrMap)
            {
                CRadar::TransformRealWorldPointToRadarSpace(radarSpace, CVector2D(pPos));
                CRadar::TransformRadarPointToScreenSpace(screenSpace, radarSpace);

                int mode = RADAR_TRACE_LOW;
                if (pPos.z - pPlayerPos.z <= 2.f)
                {
                    if (pPos.z - pPlayerPos.z < -4.f) mode = RADAR_TRACE_HIGH;
                    else mode = RADAR_TRACE_NORMAL;
                }

                drawDummyObject = false;

                CRadar::ShowRadarTraceWithHeight(screenSpace.x, screenSpace.y, 1,
                    Settings::RGBA_colorVendingMachine.r, Settings::RGBA_colorVendingMachine.g, Settings::RGBA_colorVendingMachine.b, Settings::RGBA_colorVendingMachine.a, mode);
            }
            else
            {
                if (Settings::bDrawNearest)
                {
                    if (drawDummyObject && distance < nearestDummyObject)
                    {
                        nearestDummyObject = distance;
                        pNearestDummyObject = pDummy;
                    }
                }
            }
        }

        if (!Settings::bDrawNearest || FrontEndMenuManager.m_bDrawRadarOrMap)
            return;

        if (drawDummyObject && pNearestDummyObject)
        {
            if (pNearestDummyObject == nullptr)
                return;

            const CVector& pDummyPos = pNearestDummyObject->GetPosition();// Util::s_tagList[indexTag].tag->pos;

            CRadar::TransformRealWorldPointToRadarSpace(radarSpace, CVector2D(pDummyPos));
            CRadar::LimitRadarPoint(radarSpace);
            CRadar::TransformRadarPointToScreenSpace(screenSpace, radarSpace);

            int mode = RADAR_TRACE_LOW;
            if (pDummyPos.z - pPlayerPos.z <= 2.f)
            {
                if (pDummyPos.z - pPlayerPos.z < -4.f) mode = RADAR_TRACE_HIGH;
                else mode = RADAR_TRACE_NORMAL;
            }

            CRadar::ShowRadarTraceWithHeight(screenSpace.x, screenSpace.y, 1,
                Settings::RGBA_colorVendingMachine.r, Settings::RGBA_colorVendingMachine.g, Settings::RGBA_colorVendingMachine.b, Settings::RGBA_colorVendingMachine.a, mode);
        }
    }

    static void DrawATM(const CVector& pPlayerPos)
    {
        if (!Settings::bDrawATM)
            return;

        static CVector2D radarSpace, screenSpace;

        bool drawDummyObject = true; // draw the nearest Dummy Object outside range
        float nearestDummyObject = 9999999.f; // nearest Dummy Object distance
        CDummy* pNearestDummyObject = nullptr; // index of the nearest Dummy Object

        for (CDummy* pObject : CPools::ms_pDummyPool)
        {
            uint32 nObjectModel = pObject->m_nModelIndex;
            if (nObjectModel != KMB_ATM1
                || pObject->m_nAreaCode > 0
                )
                continue;

            const CVector pPos = pObject->GetPosition();
            const float distance = DistanceBetweenPoints(CVector2D(pPlayerPos), CVector2D(pPos));

            if (distance < CRadar::m_radarRange || FrontEndMenuManager.m_bDrawRadarOrMap)
            {
                CRadar::TransformRealWorldPointToRadarSpace(radarSpace, CVector2D(pPos));
                CRadar::TransformRadarPointToScreenSpace(screenSpace, radarSpace);

                int mode = RADAR_TRACE_LOW;
                if (pPos.z - pPlayerPos.z <= 2.f)
                {
                    if (pPos.z - pPlayerPos.z < -4.f) mode = RADAR_TRACE_HIGH;
                    else mode = RADAR_TRACE_NORMAL;
                }

                drawDummyObject = false;

                CRadar::ShowRadarTraceWithHeight(screenSpace.x, screenSpace.y, 1,
                    Settings::RGBA_colorATM.r, Settings::RGBA_colorATM.g, Settings::RGBA_colorATM.b, Settings::RGBA_colorATM.a, mode);
            }
            else
            {
                if (Settings::bDrawNearest)
                {
                    if (drawDummyObject && distance < nearestDummyObject)
                    {
                        nearestDummyObject = distance;
                        pNearestDummyObject = pObject;
                    }
                }
            }
        }

        if (!Settings::bDrawNearest || FrontEndMenuManager.m_bDrawRadarOrMap)
            return;

        if (drawDummyObject && pNearestDummyObject)
        {
            if (pNearestDummyObject == nullptr)
                return;

            const CVector& pDummyPos = pNearestDummyObject->GetPosition();// Util::s_tagList[indexTag].tag->pos;

            CRadar::TransformRealWorldPointToRadarSpace(radarSpace, CVector2D(pDummyPos));
            CRadar::LimitRadarPoint(radarSpace);
            CRadar::TransformRadarPointToScreenSpace(screenSpace, radarSpace);

            int mode = RADAR_TRACE_LOW;
            if (pDummyPos.z - pPlayerPos.z <= 2.f)
            {
                if (pDummyPos.z - pPlayerPos.z < -4.f) mode = RADAR_TRACE_HIGH;
                else mode = RADAR_TRACE_NORMAL;
            }

            CRadar::ShowRadarTraceWithHeight(screenSpace.x, screenSpace.y, 1,
                Settings::RGBA_colorATM.r, Settings::RGBA_colorATM.g, Settings::RGBA_colorATM.b, Settings::RGBA_colorATM.a, mode);
        }
    }

    static void DrawPickups(const CVector& playaPos)
    {
        static CVector2D radarSpace, screenSpace;

        bool drawPackage = true; // draw the nearest pickup outside range

        float nearestPackage = 9999999.f; // nearest pickup distance

        int indexPackage = -1; // index of the nearest pickup

        for (int i = 0; i < static_cast<int>(MAX_NUM_PICKUPS); i++)
        {
            const short model = CPickups::aPickUps[i].m_nModelIndex;
            const unsigned char type = CPickups::aPickUps[i].m_nPickupType;
            const bool disabled = static_cast<bool>(CPickups::aPickUps[i].m_nFlags.bDisabled);

            if ((Settings::bDrawPackages && model == MI_VC_PACKAGE && type == PICKUP_ONCE)
                || ((type == PICKUP_ON_STREET || type == PICKUP_ON_STREET_SLOW) && !disabled
                    && (model == MI_BRIBE_MODEL && Settings::bDrawBribes
                        || model == MI_ARMOUR_MODEL && Settings::bDrawArmours
                        || (model >= MIN_WEAPON_MODEL || model <= MAX_WEAPON_MODEL) && Settings::bDrawWeapons)))
            {
                const CVector pickupPos(CPickups::aPickUps[i].m_vecPos.Uncompressed());
                if (pickupPos.z >= 960.f)
                    continue;

                const float distance = DistanceBetweenPoints(CVector2D(playaPos), CVector2D(pickupPos));
                if (distance < CRadar::m_radarRange || FrontEndMenuManager.m_bDrawRadarOrMap)
                {
                    CRadar::TransformRealWorldPointToRadarSpace(radarSpace, CVector2D(pickupPos));
                    CRadar::TransformRadarPointToScreenSpace(screenSpace, radarSpace);

                    int mode = RADAR_TRACE_LOW;
                    if (pickupPos.z - playaPos.z <= 2.0f)
                    {
                        if (pickupPos.z - playaPos.z < -4.0f) mode = RADAR_TRACE_HIGH;
                        else mode = RADAR_TRACE_NORMAL;
                    }

                    CRGBA color; // = Settings::COLOR_DEFAULT
                    switch (model)
                    {
                    case MI_VC_PACKAGE:
                        color = Settings::RGBA_colorPackage;
                        drawPackage = false;
                        break;
                    case MI_BRIBE_MODEL:
                        color = Settings::RGBA_colorBribe;
                        break;
                    case MI_ARMOUR_MODEL:
                        color = Settings::RGBA_colorArmour;
                        break;
                    default:
                        color = Settings::RGBA_colorWeapon;
                    }

                    CRadar::ShowRadarTraceWithHeight(screenSpace.x, screenSpace.y, 1, color.r, color.g, color.b, color.a, mode);
                }
                else
                {
                    if (Settings::bDrawNearest)
                    {
                        switch (model)
                        {
                        case MI_VC_PACKAGE: // oyster
                            if (drawPackage && distance < nearestPackage)
                            {
                                nearestPackage = distance;
                                indexPackage = i;
                            }
                            break;
                        }
                    }
                }
            }
        }

        if (!Settings::bDrawNearest)
            return;

        if (drawPackage && indexPackage >= 0)
        {
            const CVector pickupPos(CPickups::aPickUps[indexPackage].m_vecPos.Uncompressed());

            CRadar::TransformRealWorldPointToRadarSpace(radarSpace, CVector2D(pickupPos));
            CRadar::LimitRadarPoint(radarSpace);
            CRadar::TransformRadarPointToScreenSpace(screenSpace, radarSpace);

            int mode = RADAR_TRACE_LOW;
            if (pickupPos.z - playaPos.z <= 2.0f)
            {
                if (pickupPos.z - playaPos.z < -4.0f) mode = RADAR_TRACE_HIGH;
                else mode = RADAR_TRACE_NORMAL;
            }

            CRadar::ShowRadarTraceWithHeight(screenSpace.x, screenSpace.y, 1,
                Settings::RGBA_colorPackage.r, Settings::RGBA_colorPackage.g, Settings::RGBA_colorPackage.b, Settings::RGBA_colorPackage.a, mode);
        }
    }

    static void DrawTags(const CVector& pPlayerPos)
    {
        if (!Settings::bDrawTags)
            return;
        
        CVector2D radarSpace, screenSpace;

        bool drawTag = true;
        float nearestTag = 9999999.f;
        CEntity* pNearestTag = nullptr;

        for (CTagManager::TagDesc pTag : CTagManager::ms_tagDesc)
        {
            if (pTag.m_nAlpha > 228) continue;

            if(pTag.m_pEntity == nullptr)
                continue;

            const CVector& tagPos = pTag.m_pEntity->GetPosition();

            const float distance = DistanceBetweenPoints(CVector2D(pPlayerPos), CVector2D(tagPos));
            if (distance < CRadar::m_radarRange || FrontEndMenuManager.m_bDrawRadarOrMap)
            {
                CRadar::TransformRealWorldPointToRadarSpace(radarSpace, CVector2D(tagPos));
                CRadar::TransformRadarPointToScreenSpace(screenSpace, radarSpace);

                int mode = RADAR_TRACE_LOW;
                if (tagPos.z - pPlayerPos.z <= 2.f)
                {
                    if (tagPos.z - pPlayerPos.z < -4.f) mode = RADAR_TRACE_HIGH;
                    else mode = RADAR_TRACE_NORMAL;
                }

                drawTag = false;

                CRadar::ShowRadarTraceWithHeight(screenSpace.x, screenSpace.y, 1,
                    Settings::RGBA_colorTag.r, Settings::RGBA_colorTag.g, Settings::RGBA_colorTag.b, Settings::RGBA_colorTag.a, mode);
            }
            else
            {
                if (Settings::bDrawNearest)
                {
                    if (drawTag && distance < nearestTag)
                    {
                        nearestTag = distance;
                        pNearestTag = pTag.m_pEntity;
                    }
                }
            }
        }

        if (!Settings::bDrawNearest || FrontEndMenuManager.m_bDrawRadarOrMap)
            return;

        if (drawTag && pNearestTag)
        {
            if (pNearestTag == nullptr)
                return;

            const CVector& tagPos = pNearestTag->GetPosition();// Util::s_tagList[indexTag].tag->pos;

            CRadar::TransformRealWorldPointToRadarSpace(radarSpace, CVector2D(tagPos));
            CRadar::LimitRadarPoint(radarSpace);
            CRadar::TransformRadarPointToScreenSpace(screenSpace, radarSpace);

            int mode = RADAR_TRACE_LOW;
            if (tagPos.z - pPlayerPos.z <= 2.f)
            {
                if (tagPos.z - pPlayerPos.z < -4.f) mode = RADAR_TRACE_HIGH;
                else mode = RADAR_TRACE_NORMAL;
            }

            CRadar::ShowRadarTraceWithHeight(screenSpace.x, screenSpace.y, 1,
                Settings::RGBA_colorTag.r, Settings::RGBA_colorTag.g, Settings::RGBA_colorTag.b, Settings::RGBA_colorTag.a, mode);
        }
    }

    static void DrawScriptCollectables(CVector pPlayerPos)
    {
        static CVector2D radarSpace, screenSpace;

        bool drawStash = true;
        float nearestStash = 9999999.f;
        int indexStash = -1;

        bool drawMoney = true;
        float nearestMoney = 9999999.f;
        int indexMoney = -1;

        bool drawChest = true;
        float nearestChest = 9999999.f;
        int indexChest = -1;

        uintptr pStashArray = (uintptr)FECleoPlugin_Module + FECCollectibles__StashesPositionsOffset;
        uintptr pMoneyArray = (uintptr)FECleoPlugin_Module + FECCollectibles__MoneyPositionsOffset;
        uintptr pChestArray = (uintptr)FECleoPlugin_Module + FECCollectibles__ChestsPositionsOffset;
        
        for (int i = 0; i < GetSizeOfVectorDynamicArray(pStashArray, COLLECTIBLETYPE_MAXCOUNT); i++)
        {
            if (!Settings::bDrawStashes) break;

            if (ScriptSpace[(nStash_SCMvarArrayNum + i) * sizeof(uint32)])
                continue;

            CVector pStashPos = GetCollectiblePosition(COLLECTIBLETYPE_NARKO, i);

            const float distance = DistanceBetweenPoints(CVector2D(pPlayerPos), CVector2D(pStashPos));

            if (distance < CRadar::m_radarRange || FrontEndMenuManager.m_bDrawRadarOrMap)
            {
                CRadar::TransformRealWorldPointToRadarSpace(radarSpace, CVector2D(pStashPos));
                CRadar::TransformRadarPointToScreenSpace(screenSpace, radarSpace);

                int mode = RADAR_TRACE_LOW;
                if (pStashPos.z - pPlayerPos.z <= 2.f)
                {
                    if (pStashPos.z - pPlayerPos.z < -4.f) mode = RADAR_TRACE_HIGH;
                    else mode = RADAR_TRACE_NORMAL;
                }

                drawStash = false;

                CRadar::ShowRadarTraceWithHeight(screenSpace.x, screenSpace.y, 1,
                    Settings::RGBA_colorStash.r, Settings::RGBA_colorStash.g, Settings::RGBA_colorStash.b, Settings::RGBA_colorStash.a, mode);
            }
            else
            {
                if (Settings::bDrawNearest)
                {
                    if (drawStash && distance < nearestStash)
                    {
                        nearestStash = distance;
                        indexStash = i;
                    }
                }
            }
        }

        for (int i = 0; i < GetSizeOfVectorDynamicArray(pMoneyArray, COLLECTIBLETYPE_MAXCOUNT); i++)
        {
            if (!Settings::bDrawMoney) break;

            if (ScriptSpace[(nMoney_SCMvarArrayNum + i) * sizeof(uint32)])
                continue;

            CVector pMoneyPos = GetCollectiblePosition(COLLECTIBLETYPE_MONEY, i);

            const float distance = DistanceBetweenPoints(CVector2D(pPlayerPos), CVector2D(pMoneyPos));

            if (distance < CRadar::m_radarRange || FrontEndMenuManager.m_bDrawRadarOrMap)
            {
                CRadar::TransformRealWorldPointToRadarSpace(radarSpace, CVector2D(pMoneyPos));
                CRadar::TransformRadarPointToScreenSpace(screenSpace, radarSpace);

                int mode = RADAR_TRACE_LOW;
                if (pMoneyPos.z - pPlayerPos.z <= 2.f)
                {
                    if (pMoneyPos.z - pPlayerPos.z < -4.f) mode = RADAR_TRACE_HIGH;
                    else mode = RADAR_TRACE_NORMAL;
                }

                drawMoney = false;

                CRadar::ShowRadarTraceWithHeight(screenSpace.x, screenSpace.y, 1,
                    Settings::RGBA_colorMoney.r, Settings::RGBA_colorMoney.g, Settings::RGBA_colorMoney.b, Settings::RGBA_colorMoney.a, mode);
            }
            else
            {
                if (Settings::bDrawNearest)
                {
                    if (drawMoney && distance < nearestMoney)
                    {
                        nearestMoney = distance;
                        indexMoney = i;
                    }
                }
            }
        }

        for (int i = 0; i < GetSizeOfVectorDynamicArray(pChestArray, COLLECTIBLETYPE_MAXCOUNT); i++)
        {
            if (!Settings::bDrawChests) break;

            if (ScriptSpace[(nChest_SCMvarArrayNum + i) * sizeof(uint32)])
                continue;

            CVector pChestPos = GetCollectiblePosition(COLLECTIBLETYPE_CHEST, i);

            const float distance = DistanceBetweenPoints(CVector2D(pPlayerPos), CVector2D(pChestPos));

            if (distance < CRadar::m_radarRange || FrontEndMenuManager.m_bDrawRadarOrMap)
            {
                CRadar::TransformRealWorldPointToRadarSpace(radarSpace, CVector2D(pChestPos));
                CRadar::TransformRadarPointToScreenSpace(screenSpace, radarSpace);

                int mode = RADAR_TRACE_LOW;
                if (pChestPos.z - pPlayerPos.z <= 2.f)
                {
                    if (pChestPos.z - pPlayerPos.z < -4.f) mode = RADAR_TRACE_HIGH;
                    else mode = RADAR_TRACE_NORMAL;
                }

                drawChest = false;

                CRadar::ShowRadarTraceWithHeight(screenSpace.x, screenSpace.y, 1,
                    Settings::RGBA_colorChest.r, Settings::RGBA_colorChest.g, Settings::RGBA_colorChest.b, Settings::RGBA_colorChest.a, mode);
            }
            else
            {
                if (Settings::bDrawNearest)
                {
                    if (drawChest && distance < nearestChest)
                    {
                        nearestChest = distance;
                        indexChest = i;
                    }
                }
            }
        }

        if (!Settings::bDrawNearest || FrontEndMenuManager.m_bDrawRadarOrMap)
            return;

        if (drawStash && indexStash >= 0)
        {
            const CVector& pNearestStashPos = GetCollectiblePosition(COLLECTIBLETYPE_NARKO, indexStash);

            CRadar::TransformRealWorldPointToRadarSpace(radarSpace, CVector2D(pNearestStashPos));
            CRadar::LimitRadarPoint(radarSpace);
            CRadar::TransformRadarPointToScreenSpace(screenSpace, radarSpace);

            int mode = RADAR_TRACE_LOW;
            if (pNearestStashPos.z - pPlayerPos.z <= 2.f)
            {
                if (pNearestStashPos.z - pPlayerPos.z < -4.f) mode = RADAR_TRACE_HIGH;
                else mode = RADAR_TRACE_NORMAL;
            }

            CRadar::ShowRadarTraceWithHeight(screenSpace.x, screenSpace.y, 1,
                Settings::RGBA_colorStash.r, Settings::RGBA_colorStash.g, Settings::RGBA_colorStash.b, Settings::RGBA_colorStash.a, mode);
        }

        if (drawMoney && indexMoney >= 0)
        {
            const CVector& pNearestMoneyPos = GetCollectiblePosition(COLLECTIBLETYPE_MONEY, indexMoney);

            CRadar::TransformRealWorldPointToRadarSpace(radarSpace, CVector2D(pNearestMoneyPos));
            CRadar::LimitRadarPoint(radarSpace);
            CRadar::TransformRadarPointToScreenSpace(screenSpace, radarSpace);

            int mode = RADAR_TRACE_LOW;
            if (pNearestMoneyPos.z - pPlayerPos.z <= 2.f)
            {
                if (pNearestMoneyPos.z - pPlayerPos.z < -4.f) mode = RADAR_TRACE_HIGH;
                else mode = RADAR_TRACE_NORMAL;
            }

            CRadar::ShowRadarTraceWithHeight(screenSpace.x, screenSpace.y, 1,
                Settings::RGBA_colorMoney.r, Settings::RGBA_colorMoney.g, Settings::RGBA_colorMoney.b, Settings::RGBA_colorMoney.a, mode);
        }

        if (drawChest && indexChest >= 0)
        {
            const CVector& pNearestChestPos = GetCollectiblePosition(COLLECTIBLETYPE_CHEST, indexChest);

            CRadar::TransformRealWorldPointToRadarSpace(radarSpace, CVector2D(pNearestChestPos));
            CRadar::LimitRadarPoint(radarSpace);
            CRadar::TransformRadarPointToScreenSpace(screenSpace, radarSpace);

            int mode = RADAR_TRACE_LOW;
            if (pNearestChestPos.z - pPlayerPos.z <= 2.f)
            {
                if (pNearestChestPos.z - pPlayerPos.z < -4.f) mode = RADAR_TRACE_HIGH;
                else mode = RADAR_TRACE_NORMAL;
            }

            CRadar::ShowRadarTraceWithHeight(screenSpace.x, screenSpace.y, 1,
                Settings::RGBA_colorChest.r, Settings::RGBA_colorChest.g, Settings::RGBA_colorChest.b, Settings::RGBA_colorChest.a, mode);
        }
    }

    // GET_NEXT_COLLECTIBLE (w/o rotation)
    static CVector GetCollectiblePosition(int type, int index)
    {
        uintptr pRequiredDynArray = (uintptr_t)FECleoPlugin_Module + FECCollectibles__StashesPositionsOffset + (type * sizeof(CVector));
        CVector* start = *reinterpret_cast<CVector**>(pRequiredDynArray);

        return start[index];
    }

    // GET_COLLECTIBLE_COUNT
    static int32 GetSizeOfVectorDynamicArray(uintptr pPtr, uint8 uSizeOfArray)
    {
        uintptr_t* dataStart = (uintptr_t*)patch::GetPointer(pPtr);
        uintptr_t* dataEnd = (uintptr_t*)patch::GetPointer(pPtr + sizeof(uintptr_t));
        uintptr_t* capacityEnd = (uintptr_t*)patch::GetPointer(pPtr + 2 * sizeof(uintptr_t));

        return (dataEnd - dataStart) / uSizeOfArray;
    }
} gInstance;
