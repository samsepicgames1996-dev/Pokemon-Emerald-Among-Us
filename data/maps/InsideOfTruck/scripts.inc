InsideOfTruck_MapScripts::
# 2 "data/maps/InsideOfTruck/scripts.pory"
	map_script MAP_SCRIPT_ON_LOAD, InsideOfTruck_MapScripts_MAP_SCRIPT_ON_LOAD
# 7 "data/maps/InsideOfTruck/scripts.pory"
	map_script MAP_SCRIPT_ON_RESUME, InsideOfTruck_MapScripts_MAP_SCRIPT_ON_RESUME
# 10 "data/maps/InsideOfTruck/scripts.pory"
	map_script MAP_SCRIPT_ON_FRAME_TABLE, InsideOfTruck_MapScripts_MAP_SCRIPT_ON_FRAME_TABLE
	.byte 0

InsideOfTruck_MapScripts_MAP_SCRIPT_ON_LOAD:
# 3 "data/maps/InsideOfTruck/scripts.pory"
	setmetatile 4, 1, METATILE_InsideOfTruck_ExitLight_Top, FALSE
# 4 "data/maps/InsideOfTruck/scripts.pory"
	setmetatile 4, 2, METATILE_InsideOfTruck_ExitLight_Mid, FALSE
# 5 "data/maps/InsideOfTruck/scripts.pory"
	setmetatile 4, 3, METATILE_InsideOfTruck_ExitLight_Bottom, FALSE
	return

InsideOfTruck_MapScripts_MAP_SCRIPT_ON_RESUME:
# 8 "data/maps/InsideOfTruck/scripts.pory"
	setstepcallback STEP_CB_TRUCK
	return

InsideOfTruck_MapScripts_MAP_SCRIPT_ON_FRAME_TABLE:
# 11 "data/maps/InsideOfTruck/scripts.pory"
	map_script_2 VAR_TEMP_0, 0, EventScript_GiveStartingStuff
	.2byte 0


EventScript_GiveStartingStuff::
# 16 "data/maps/InsideOfTruck/scripts.pory"
	lockall
# 18 "data/maps/InsideOfTruck/scripts.pory"
	additem ITEM_MEGA_RING
# 19 "data/maps/InsideOfTruck/scripts.pory"
	additem ITEM_BLAZIKENITE
# 20 "data/maps/InsideOfTruck/scripts.pory"
	additem ITEM_SWAMPERTITE
# 21 "data/maps/InsideOfTruck/scripts.pory"
	additem ITEM_SCEPTILITE
# 22 "data/maps/InsideOfTruck/scripts.pory"
	additem ITEM_SUS_MODE
# 23 "data/maps/InsideOfTruck/scripts.pory"
	additem ITEM_MEOW_MODE
# 24 "data/maps/InsideOfTruck/scripts.pory"
	additem ITEM_QUICK_BALL, 800
# 25 "data/maps/InsideOfTruck/scripts.pory"
	additem ITEM_ULTRA_BALL, 800
# 26 "data/maps/InsideOfTruck/scripts.pory"
	additem ITEM_TIMER_BALL, 800
# 27 "data/maps/InsideOfTruck/scripts.pory"
	additem ITEM_LINKING_CORD, 800
# 28 "data/maps/InsideOfTruck/scripts.pory"
	additem ITEM_ABILITY_CAPSULE, 800
# 29 "data/maps/InsideOfTruck/scripts.pory"
	additem ITEM_ABILITY_PATCH, 800
# 30 "data/maps/InsideOfTruck/scripts.pory"
	additem ITEM_SERIOUS_MINT, 800
# 31 "data/maps/InsideOfTruck/scripts.pory"
	additem ITEM_MODEST_MINT, 800
# 32 "data/maps/InsideOfTruck/scripts.pory"
	additem ITEM_ADAMANT_MINT, 800
# 33 "data/maps/InsideOfTruck/scripts.pory"
	additem ITEM_JOLLY_MINT, 800
# 34 "data/maps/InsideOfTruck/scripts.pory"
	additem ITEM_TIMID_MINT, 800
# 35 "data/maps/InsideOfTruck/scripts.pory"
	additem ITEM_METAL_ALLOY, 800
# 36 "data/maps/InsideOfTruck/scripts.pory"
	additem ITEM_SCROLL_OF_WATERS
# 37 "data/maps/InsideOfTruck/scripts.pory"
	additem ITEM_SCROLL_OF_DARKNESS
# 38 "data/maps/InsideOfTruck/scripts.pory"
	additem ITEM_DNA_SPLICERS
# 39 "data/maps/InsideOfTruck/scripts.pory"
	additem ITEM_REINS_OF_UNITY
# 40 "data/maps/InsideOfTruck/scripts.pory"
	additem ITEM_N_SOLARIZER
# 41 "data/maps/InsideOfTruck/scripts.pory"
	additem ITEM_N_LUNARIZER
# 42 "data/maps/InsideOfTruck/scripts.pory"
	additem ITEM_Z_POWER_RING
# 43 "data/maps/InsideOfTruck/scripts.pory"
	additem ITEM_ULTRANECROZIUM_Z
# 44 "data/maps/InsideOfTruck/scripts.pory"
	additem ITEM_RED_ORB
# 45 "data/maps/InsideOfTruck/scripts.pory"
	additem ITEM_BLUE_ORB
# 46 "data/maps/InsideOfTruck/scripts.pory"
	additem ITEM_OLD_SEA_MAP
# 47 "data/maps/InsideOfTruck/scripts.pory"
	additem ITEM_AURORA_TICKET
# 48 "data/maps/InsideOfTruck/scripts.pory"
	additem ITEM_MYSTIC_TICKET
# 51 "data/maps/InsideOfTruck/scripts.pory"
	setvar VAR_TEMP_0, 1
# 52 "data/maps/InsideOfTruck/scripts.pory"
	releaseall
	end


InsideOfTruck_EventScript_SetIntroFlags::
# 57 "data/maps/InsideOfTruck/scripts.pory"
	lockall
# 58 "data/maps/InsideOfTruck/scripts.pory"
	setflag FLAG_HIDE_MAP_NAME_POPUP
# 59 "data/maps/InsideOfTruck/scripts.pory"
	checkplayergender
# 60 "data/maps/InsideOfTruck/scripts.pory"
	compare VAR_RESULT, MALE
	goto_if_eq InsideOfTruck_EventScript_SetIntroFlags_2
# 71 "data/maps/InsideOfTruck/scripts.pory"
	setrespawn HEAL_LOCATION_LITTLEROOT_TOWN_MAYS_HOUSE_2F
# 72 "data/maps/InsideOfTruck/scripts.pory"
	setvar VAR_LITTLEROOT_INTRO_STATE, 2
# 73 "data/maps/InsideOfTruck/scripts.pory"
	setflag FLAG_HIDE_LITTLEROOT_TOWN_BRENDANS_HOUSE_MOM
# 74 "data/maps/InsideOfTruck/scripts.pory"
	setflag FLAG_HIDE_LITTLEROOT_TOWN_BRENDANS_HOUSE_TRUCK
# 75 "data/maps/InsideOfTruck/scripts.pory"
	setflag FLAG_HIDE_LITTLEROOT_TOWN_MAYS_HOUSE_RIVAL_MOM
# 76 "data/maps/InsideOfTruck/scripts.pory"
	setflag FLAG_HIDE_LITTLEROOT_TOWN_MAYS_HOUSE_RIVAL_SIBLING
# 77 "data/maps/InsideOfTruck/scripts.pory"
	setflag FLAG_HIDE_LITTLEROOT_TOWN_MAYS_HOUSE_2F_POKE_BALL
# 78 "data/maps/InsideOfTruck/scripts.pory"
	setvar VAR_LITTLEROOT_HOUSES_STATE_MAY, 1
# 79 "data/maps/InsideOfTruck/scripts.pory"
	setdynamicwarp MAP_LITTLEROOT_TOWN, 12, 10
InsideOfTruck_EventScript_SetIntroFlags_1:
# 81 "data/maps/InsideOfTruck/scripts.pory"
	releaseall
	end

InsideOfTruck_EventScript_SetIntroFlags_2:
# 61 "data/maps/InsideOfTruck/scripts.pory"
	setrespawn HEAL_LOCATION_LITTLEROOT_TOWN_BRENDANS_HOUSE_2F
# 62 "data/maps/InsideOfTruck/scripts.pory"
	setvar VAR_LITTLEROOT_INTRO_STATE, 1
# 63 "data/maps/InsideOfTruck/scripts.pory"
	setflag FLAG_HIDE_LITTLEROOT_TOWN_MAYS_HOUSE_MOM
# 64 "data/maps/InsideOfTruck/scripts.pory"
	setflag FLAG_HIDE_LITTLEROOT_TOWN_MAYS_HOUSE_TRUCK
# 65 "data/maps/InsideOfTruck/scripts.pory"
	setflag FLAG_HIDE_LITTLEROOT_TOWN_BRENDANS_HOUSE_RIVAL_MOM
# 66 "data/maps/InsideOfTruck/scripts.pory"
	setflag FLAG_HIDE_LITTLEROOT_TOWN_BRENDANS_HOUSE_RIVAL_SIBLING
# 67 "data/maps/InsideOfTruck/scripts.pory"
	setflag FLAG_HIDE_LITTLEROOT_TOWN_BRENDANS_HOUSE_2F_POKE_BALL
# 68 "data/maps/InsideOfTruck/scripts.pory"
	setvar VAR_LITTLEROOT_HOUSES_STATE_BRENDAN, 1
# 69 "data/maps/InsideOfTruck/scripts.pory"
	setdynamicwarp MAP_LITTLEROOT_TOWN, 3, 10
	goto InsideOfTruck_EventScript_SetIntroFlags_1


InsideOfTruck_EventScript_MovingBox::
# 86 "data/maps/InsideOfTruck/scripts.pory"
	msgbox InsideOfTruck_Text_BoxPrintedWithMonLogo, MSGBOX_SIGN
	end


InsideOfTruck_Text_BoxPrintedWithMonLogo::
# 90 "data/maps/InsideOfTruck/scripts.pory"
	.string "The box is printed with a POKéMON logo.\p"
	.string "It's a POKéMON brand moving and\n"
	.string "delivery service.$"
