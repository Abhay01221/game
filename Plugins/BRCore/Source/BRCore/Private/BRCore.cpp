#include "BRCore.h"
#include "Modules/ModuleManager.h"
#include "Types/BRNetTypes.h"
#include "GameplayTagsManager.h"

// Define all gameplay tags used across the project
UE_DEFINE_GAMEPLAY_TAG(TAG_Event_Damage_Apply,     "Event.Damage.Apply")
UE_DEFINE_GAMEPLAY_TAG(TAG_Event_Damage_Zone,      "Event.Damage.Zone")
UE_DEFINE_GAMEPLAY_TAG(TAG_Damage_Zone,            "Damage.Zone")
UE_DEFINE_GAMEPLAY_TAG(TAG_Damage_Collision,       "Damage.Collision")
UE_DEFINE_GAMEPLAY_TAG(TAG_Damage_Weapon,          "Damage.Weapon")
UE_DEFINE_GAMEPLAY_TAG(TAG_Ability_Fire,           "Ability.Combat.Fire")
UE_DEFINE_GAMEPLAY_TAG(TAG_Ability_Reload,         "Ability.Combat.Reload")
UE_DEFINE_GAMEPLAY_TAG(TAG_Ability_ADS,            "Ability.Combat.ADS")
UE_DEFINE_GAMEPLAY_TAG(TAG_Ability_Vault,          "Ability.Movement.Vault")
UE_DEFINE_GAMEPLAY_TAG(TAG_Ability_Parachute,      "Ability.Movement.Parachute")
UE_DEFINE_GAMEPLAY_TAG(TAG_State_Dead,             "State.Dead")
UE_DEFINE_GAMEPLAY_TAG(TAG_State_Prone,            "State.Prone")
UE_DEFINE_GAMEPLAY_TAG(TAG_State_Sliding,          "State.Sliding")
UE_DEFINE_GAMEPLAY_TAG(TAG_State_InVehicle,        "State.InVehicle")

void FBRCoreModule::StartupModule() {}
void FBRCoreModule::ShutdownModule() {}

IMPLEMENT_MODULE(FBRCoreModule, BRCore)
