#pragma once

#include <nbt_cpp/NBT_All.hpp>
#include <unordered_map>
#include <type_traits>
#include <memory>
#include "UUID_Tools.hpp"

template<typename ST>
requires(std::same_as<std::remove_cvref_t<ST>, NBT_Type::String>)
NBT_Type::String AttributeNameMap(ST &&strAttrName)
{
	const static std::unordered_map<NBT_Type::String, NBT_Type::String> mapAttributeName =
	{
		{ MU8STR("minecraft:armor"),							MU8STR("minecraft:generic.armor") },
		{ MU8STR("minecraft:armor_toughness"),					MU8STR("minecraft:generic.armor_toughness") },
		{ MU8STR("minecraft:attack_damage"),					MU8STR("minecraft:generic.attack_damage") },
		{ MU8STR("minecraft:attack_knockback"),					MU8STR("minecraft:generic.attack_knockback") },
		{ MU8STR("minecraft:attack_speed"),						MU8STR("minecraft:generic.attack_speed") },
		{ MU8STR("minecraft:flying_speed"),						MU8STR("minecraft:generic.flying_speed") },
		{ MU8STR("minecraft:follow_range"),						MU8STR("minecraft:generic.follow_range") },
		{ MU8STR("minecraft:jump_strength"),					MU8STR("minecraft:horse.jump_strength") },
		{ MU8STR("minecraft:generic.jump_strength"),			MU8STR("minecraft:horse.jump_strength") },
		{ MU8STR("minecraft:knockback_resistance"),				MU8STR("minecraft:generic.knockback_resistance") },
		{ MU8STR("minecraft:luck"),								MU8STR("minecraft:generic.luck") },
		{ MU8STR("minecraft:max_absorption"),					MU8STR("minecraft:generic.max_absorption") },
		{ MU8STR("minecraft:max_health"),						MU8STR("minecraft:generic.max_health") },
		{ MU8STR("minecraft:movement_speed"),					MU8STR("minecraft:generic.movement_speed") },
		{ MU8STR("minecraft:spawn_reinforcements"),				MU8STR("minecraft:zombie.spawn_reinforcements") },
		{ MU8STR("minecraft:block_break_speed"),				MU8STR("minecraft:player.block_break_speed") },
		{ MU8STR("minecraft:block_interaction_range"),			MU8STR("minecraft:player.block_interaction_range") },
		{ MU8STR("minecraft:burning_time"),						MU8STR("minecraft:generic.burning_time") },
		{ MU8STR("minecraft:explosion_knockback_resistance"),	MU8STR("minecraft:generic.explosion_knockback_resistance") },
		{ MU8STR("minecraft:entity_interaction_range"),			MU8STR("minecraft:player.entity_interaction_range") },
		{ MU8STR("minecraft:fall_damage_multiplier"),			MU8STR("minecraft:generic.fall_damage_multiplier") },
		{ MU8STR("minecraft:gravity"),							MU8STR("minecraft:generic.gravity") },
		{ MU8STR("minecraft:mining_efficiency"),				MU8STR("minecraft:player.mining_efficiency") },
		{ MU8STR("minecraft:movement_efficiency"),				MU8STR("minecraft:generic.movement_efficiency") },
		{ MU8STR("minecraft:oxygen_bonus"),						MU8STR("minecraft:generic.oxygen_bonus") },
		{ MU8STR("minecraft:safe_fall_distance"),				MU8STR("minecraft:generic.safe_fall_distance") },
		{ MU8STR("minecraft:scale"),							MU8STR("minecraft:generic.scale") },
		{ MU8STR("minecraft:sneaking_speed"),					MU8STR("minecraft:player.sneaking_speed") },
		{ MU8STR("minecraft:step_height"),						MU8STR("minecraft:generic.step_height") },
		{ MU8STR("minecraft:submerged_mining_speed"),			MU8STR("minecraft:player.submerged_mining_speed") },
		{ MU8STR("minecraft:sweeping_damage_ratio"),			MU8STR("minecraft:player.sweeping_damage_ratio") },
		{ MU8STR("minecraft:water_movement_efficiency"),		MU8STR("minecraft:generic.water_movement_efficiency") },
	};

	auto itFind = mapAttributeName.find(strAttrName);
	return itFind != mapAttributeName.end() ? itFind->second : std::forward<ST>(strAttrName);
}


struct AttributeInfo
{
public:
	const bool bIsRandomUuid;
	const union
	{
		UUID uuid;
		NBT_Type::String name;
	};
public:
	AttributeInfo(UUID _uuid)
		: bIsRandomUuid(false), uuid(std::move(_uuid))
	{}
	AttributeInfo(NBT_Type::String _name)
		: bIsRandomUuid(true), name(std::move(_name))
	{}

	AttributeInfo(const AttributeInfo &other)
		: bIsRandomUuid(other.bIsRandomUuid)
	{
		if (bIsRandomUuid)
		{
			std::construct_at(&name, other.name);
		}
		else
		{
			std::construct_at(&uuid, other.uuid);
		}
	}

	AttributeInfo(AttributeInfo &&other) noexcept
		: bIsRandomUuid(other.bIsRandomUuid)
	{
		if (bIsRandomUuid)
		{
			std::construct_at(&name, std::move(other.name));
		}
		else
		{
			std::construct_at(&uuid, std::move(other.uuid));
		}
	}

	AttributeInfo &operator=(const AttributeInfo &other) = delete;
	AttributeInfo &operator=(AttributeInfo &&other) noexcept = delete;

	~AttributeInfo(void)
	{
		if (bIsRandomUuid)
		{
			std::destroy_at(&name);
		}
		else
		{
			std::destroy_at(&uuid);
		}
	}
};

AttributeInfo AttributeInfoMap(const NBT_Type::String &strAttrId, const NBT_Type::String &strEntityId)
{
	const static std::unordered_map<NBT_Type::String, AttributeInfo> mapAttributeUUID =
	{
		//mapped uuid
		{ MU8STR("minecraft:creative_mode_block_range"),			String2Uuid<"736565D2-E1A7-403D-A3F8-1AEB3E302542">() },
		{ MU8STR("minecraft:creative_mode_entity_range"),			String2Uuid<"98491EF6-97B1-4584-AE82-71A8CC85CF73">() },
		{ MU8STR("minecraft:effect.speed"),							String2Uuid<"91AEAA56-376B-4498-935B-2F7F68070635">() },
		{ MU8STR("minecraft:effect.slowness"),						String2Uuid<"7107DE5E-7CE8-4030-940E-514C1F160890">() },
		{ MU8STR("minecraft:effect.haste"),							String2Uuid<"AF8B6E3F-3328-4C0A-AA36-5BA2BB9DBEF3">() },
		{ MU8STR("minecraft:effect.mining_fatigue"),				String2Uuid<"55FCED67-E92A-486E-9800-B47F202C4386">() },
		{ MU8STR("minecraft:effect.strength"),						String2Uuid<"648D7064-6A60-4F59-8ABE-C2C23A6DD7A9">() },
		{ MU8STR("minecraft:effect.jump_boost"),					String2Uuid<"C0105BF3-AEF8-46B0-9EBC-92943757CCBE">() },
		{ MU8STR("minecraft:effect.weakness"),						String2Uuid<"22653B89-116E-49DC-9B6B-9971489B5BE5">() },
		{ MU8STR("minecraft:effect.health_boost"),					String2Uuid<"5D6F0BA2-1186-46AC-B896-C61C5CEE99CC">() },
		{ MU8STR("minecraft:effect.absorption"),					String2Uuid<"EAE29CF0-701E-4ED6-883A-96F798F3DAB5">() },
		{ MU8STR("minecraft:effect.luck"),							String2Uuid<"03C3C89D-7037-4B42-869F-B146BCB64D2E">() },
		{ MU8STR("minecraft:effect.unluck"),						String2Uuid<"CC5AF142-2BD2-4215-B636-2605AED11727">() },
		{ MU8STR("minecraft:evil"),									String2Uuid<"6555BE74-63B3-41F1-A245-77833B3C2562">() },
		{ MU8STR("minecraft:powder_snow"),							String2Uuid<"1EAF83FF-7207-4596-B37A-D7A07B3EC4CE">() },
		{ MU8STR("minecraft:sprinting"),							String2Uuid<"662A6B8D-DA3E-4C1C-8813-96EA6097278D">() },
		{ MU8STR("minecraft:covered"),								String2Uuid<"7E0292F2-9434-48D5-A29F-9583AF7DF27F">() },
		{ MU8STR("minecraft:suffocating"),							String2Uuid<"9E362924-01DE-4DDD-A2B2-D0F7A405A174">() },
		{ MU8STR("minecraft:drinking"),								String2Uuid<"5CD17E52-A79A-43D3-A529-90FDE04B181E">() },
		{ MU8STR("minecraft:armor.boots"),							String2Uuid<"845DB27C-C624-495F-8C9F-6020A9A58B6B">() },
		{ MU8STR("minecraft:armor.leggings"),						String2Uuid<"D8499B04-0E66-4726-AB29-64469D734E0D">() },
		{ MU8STR("minecraft:armor.chestplate"),						String2Uuid<"9F3D476D-C118-4544-8365-64846904B48E">() },
		{ MU8STR("minecraft:armor.helmet"),							String2Uuid<"2AD3F246-FEE1-4E67-B886-69FD380BB150">() },
		{ MU8STR("minecraft:armor.body"),							String2Uuid<"C1C72771-8B8E-BA4A-ACE0-81A93C8928B2">() },
		{ MU8STR("minecraft:enchantment.fire_protection"),			String2Uuid<"B572ECD2-AC0C-4071-ABDE-9594AF072A37">() },
		{ MU8STR("minecraft:enchantment.blast_protection"),			String2Uuid<"40A9968F-5C66-4E2F-B7F4-2EC2F4B3E450">() },
		{ MU8STR("minecraft:enchantment.respiration"),				String2Uuid<"07A65791-F64D-4E79-86C7-F83932F007EC">() },
		{ MU8STR("minecraft:enchantment.aqua_affinity"),			String2Uuid<"60B1B7DB-FFFD-4AD0-817C-D6C6A93D8A45">() },
		{ MU8STR("minecraft:enchantment.depth_strider"),			String2Uuid<"11DC269A-4476-46C0-AFF3-9E17D7EB6801">() },
		{ MU8STR("minecraft:enchantment.soul_speed"),				String2Uuid<"87F46A96-686F-4796-B035-22E16EE9E038">() },
		{ MU8STR("minecraft:enchantment.swift_sneak"),				String2Uuid<"92437D00-C3A7-4F2E-8F6C-1F21585D5DD0">() },
		{ MU8STR("minecraft:enchantment.sweeping_edge"),			String2Uuid<"5D3D087B-DEBE-4037-B53E-D84F3FF51F17">() },
		{ MU8STR("minecraft:enchantment.efficiency"),				String2Uuid<"3CEB37C0-DB62-46B5-BD02-785457B01D96">() },
		{ MU8STR("minecraft:base_attack_damage"),					String2Uuid<"CB3F55D3-645C-4F38-A497-9C13A33DB5CF">() },
		{ MU8STR("minecraft:base_attack_speed"),					String2Uuid<"FA233E1C-4180-4865-B01B-BCCE9785ACA3">() },
		//{ MU8STR("minecraft:attacking"),							String2Uuid<"020E0DFB-87AE-4653-9556-831010E291A0">() },
		//{ MU8STR("minecraft:attacking"),							String2Uuid<"49455A49-7EC5-45BA-B886-3B90B23A1718">() },
		//{ MU8STR("minecraft:baby"),								String2Uuid<"B9766B59-9566-4402-BC1F-2EE2A276D836">() },
		//{ MU8STR("minecraft:baby"),								String2Uuid<"766BFA64-11F3-11EA-8D71-362B9E155667">() },

		//random uuid
		{ MU8STR("minecraft:random_spawn_bonus"),					MU8STR("Random spawn bonus") },
		{ MU8STR("minecraft:zombie_random_spawn_bonus"),			MU8STR("Random zombie-spawn bonus") },
		{ MU8STR("minecraft:leader_zombie_bonus"),					MU8STR("Leader zombie bonus") },
		{ MU8STR("minecraft:reinforcement_callee_charge"),			MU8STR("Zombie reinforcement callee charge") },
		{ MU8STR("minecraft:reinforcement_caller_charge"),			MU8STR("Zombie reinforcement caller charge") },
	};


	auto itFind = mapAttributeUUID.find(strAttrId);
	if (itFind != mapAttributeUUID.end())
	{
		return itFind->second;
	}
	
	//没找到，处理特殊情况
	if (strAttrId == MU8STR("minecraft:baby"))
	{
		const static std::unordered_map<NBT_Type::String, AttributeInfo> mapAttributeUUIDBaby =
		{
			{ MU8STR("minecraft:zombie"),			String2Uuid<"B9766B59-9566-4402-BC1F-2EE2A276D836">() },
			{ MU8STR("minecraft:husk"),				String2Uuid<"B9766B59-9566-4402-BC1F-2EE2A276D836">() },
			{ MU8STR("minecraft:drowned"),			String2Uuid<"B9766B59-9566-4402-BC1F-2EE2A276D836">() },
			{ MU8STR("minecraft:zombie_villager"),	String2Uuid<"B9766B59-9566-4402-BC1F-2EE2A276D836">() },
			{ MU8STR("minecraft:zombified_piglin"),	String2Uuid<"B9766B59-9566-4402-BC1F-2EE2A276D836">() },
			{ MU8STR("minecraft:piglin"),			String2Uuid<"766BFA64-11F3-11EA-8D71-362B9E155667">() },
		};

		auto itFind = mapAttributeUUIDBaby.find(strEntityId);
		return itFind != mapAttributeUUIDBaby.end() ? itFind->second : String2Uuid<"B9766B59-9566-4402-BC1F-2EE2A276D836">();//默认uuid
	}
	else if (strAttrId == MU8STR("minecraft:attacking"))
	{
		const static std::unordered_map<NBT_Type::String, AttributeInfo> mapAttributeUUIDAttacking =
		{

			{ MU8STR("minecraft:enderman"),			String2Uuid<"020E0DFB-87AE-4653-9556-831010E291A0">() },
			{ MU8STR("minecraft:zombified_piglin"),	String2Uuid<"49455A49-7EC5-45BA-B886-3B90B23A1718">() },
		};

		auto itFind = mapAttributeUUIDAttacking.find(strEntityId);
		return itFind != mapAttributeUUIDAttacking.end() ? itFind->second : String2Uuid<"020E0DFB-87AE-4653-9556-831010E291A0">();//默认uuid
	}
	else
	{
		if (strAttrId.starts_with(MU8STRV("minecraft:")))//try:minecraft:<UUID>
		{
			auto strv = NBT_Type::String::View{ strAttrId };
			constexpr auto szPrefixSize = MU8STRV("minecraft:").size();//msvc连续临时量求值导致 C1001: 内部编译器错误
			strv.remove_prefix(szPrefixSize);

			UUID uuid;
			if (String2Uuid(strv, uuid))
			{
				return uuid;
			}
		}
		
		return NameUuidFromBytes(strAttrId.data(), strAttrId.size());//fallback
	}
}

NBT_Type::Int AttributeOperationMap(const NBT_Type::String &strOperation)
{
	const static std::unordered_map<NBT_Type::String, NBT_Type::Int> mapOperation =
	{
		{ MU8STR("add_value"),				0 },
		{ MU8STR("add_multiplied_base"),	1 },
		{ MU8STR("add_multiplied_total"),	2 },
	};

	auto itFind = mapOperation.find(strOperation);
	return itFind != mapOperation.end() ? itFind->second : 0; // default
}


NBT_Type::Byte DecorationTypeMap(const NBT_Type::String &strType)
{
	const static std::unordered_map<NBT_Type::String, NBT_Type::Byte> mapDecorationType =
	{
		{ MU8STR("minecraft:player"),				 0 },
		{ MU8STR("minecraft:frame"),				 1 },
		{ MU8STR("minecraft:red_marker"),			 2 },
		{ MU8STR("minecraft:blue_marker"),			 3 },
		{ MU8STR("minecraft:target_x"),				 4 },
		{ MU8STR("minecraft:target_point"),			 5 },
		{ MU8STR("minecraft:player_off_map"),		 6 },
		{ MU8STR("minecraft:player_off_limits"),	 7 },
		{ MU8STR("minecraft:mansion"),				 8 },
		{ MU8STR("minecraft:monument"),				 9 },
		{ MU8STR("minecraft:banner_white"),			10 },
		{ MU8STR("minecraft:banner_orange"),		11 },
		{ MU8STR("minecraft:banner_magenta"),		12 },
		{ MU8STR("minecraft:banner_light_blue"),	13 },
		{ MU8STR("minecraft:banner_yellow"),		14 },
		{ MU8STR("minecraft:banner_lime"),			15 },
		{ MU8STR("minecraft:banner_pink"),			16 },
		{ MU8STR("minecraft:banner_gray"),			17 },
		{ MU8STR("minecraft:banner_light_gray"),	18 },
		{ MU8STR("minecraft:banner_cyan"),			19 },
		{ MU8STR("minecraft:banner_purple"),		20 },
		{ MU8STR("minecraft:banner_blue"),			21 },
		{ MU8STR("minecraft:banner_brown"),			22 },
		{ MU8STR("minecraft:banner_green"),			23 },
		{ MU8STR("minecraft:banner_red"),			24 },
		{ MU8STR("minecraft:banner_black"),			25 },
		{ MU8STR("minecraft:red_x"),				26 },
		{ MU8STR("minecraft:village_desert"),		27 },
		{ MU8STR("minecraft:village_plains"),		28 },
		{ MU8STR("minecraft:village_savanna"),		29 },
		{ MU8STR("minecraft:village_snowy"),		30 },
		{ MU8STR("minecraft:village_taiga"),		31 },
		{ MU8STR("minecraft:jungle_temple"),		32 },
		{ MU8STR("minecraft:swamp_hut"),			33 },
	};

	auto itFind = mapDecorationType.find(strType);
	return itFind != mapDecorationType.end() ? itFind->second : 0; // default
}

NBT_Type::Byte FireworkShapeMap(const NBT_Type::String &strShape)
{
	const static std::unordered_map<NBT_Type::String, NBT_Type::Byte> mapShape =
	{
		{ MU8STR("small_ball"),	0 },
		{ MU8STR("large_ball"),	1 },
		{ MU8STR("star"),		2 },
		{ MU8STR("creeper"),	3 },
		{ MU8STR("burst"),		4 },
	};

	auto itFind = mapShape.find(strShape);
	return itFind != mapShape.end() ? itFind->second : 0; // default
}

NBT_Type::Int DyeColorMap(const NBT_Type::String &strColor)
{
	const static std::unordered_map<NBT_Type::String, NBT_Type::Int> mapColor =
	{
		{MU8STR("white"),		0},		{MU8STR("orange"),	1},		{MU8STR("magenta"),	2},		{MU8STR("light_blue"),	3},
		{MU8STR("yellow"),		4},		{MU8STR("lime"),	5},		{MU8STR("pink"),	6},		{MU8STR("gray"),		7},
		{MU8STR("light_gray"),	8},		{MU8STR("cyan"),	9},		{MU8STR("purple"),	10},	{MU8STR("blue"),		11},
		{MU8STR("brown"),		12},	{MU8STR("green"),	13},	{MU8STR("red"),		14},	{MU8STR("black"),		15}
	};

	auto itFind = mapColor.find(strColor);
	return itFind != mapColor.end() ? itFind->second : 0; // default
}

template<typename ST>
requires(std::same_as<std::remove_cvref_t<ST>, NBT_Type::String>)
NBT_Type::String BannerPatternMap(ST &&strPattern)
{
	const static std::unordered_map<NBT_Type::String, NBT_Type::String> mapPattern =
	{
		{ MU8STRV("minecraft:base"),					MU8STRV("b") },
		{ MU8STRV("minecraft:square_bottom_left"),		MU8STRV("bl") },
		{ MU8STRV("minecraft:square_bottom_right"),		MU8STRV("br") },
		{ MU8STRV("minecraft:square_top_left"),			MU8STRV("tl") },
		{ MU8STRV("minecraft:square_top_right"),		MU8STRV("tr") },
		{ MU8STRV("minecraft:stripe_bottom"),			MU8STRV("bs") },
		{ MU8STRV("minecraft:stripe_top"),				MU8STRV("ts") },
		{ MU8STRV("minecraft:stripe_left"),				MU8STRV("ls") },
		{ MU8STRV("minecraft:stripe_right"),			MU8STRV("rs") },
		{ MU8STRV("minecraft:stripe_center"),			MU8STRV("cs") },
		{ MU8STRV("minecraft:stripe_middle"),			MU8STRV("ms") },
		{ MU8STRV("minecraft:stripe_downright"),		MU8STRV("drs") },
		{ MU8STRV("minecraft:stripe_downleft"),			MU8STRV("dls") },
		{ MU8STRV("minecraft:small_stripes"),			MU8STRV("ss") },
		{ MU8STRV("minecraft:cross"),					MU8STRV("cr") },
		{ MU8STRV("minecraft:straight_cross"),			MU8STRV("sc") },
		{ MU8STRV("minecraft:triangle_bottom"),			MU8STRV("bt") },
		{ MU8STRV("minecraft:triangle_top"),			MU8STRV("tt") },
		{ MU8STRV("minecraft:triangles_bottom"),		MU8STRV("bts") },
		{ MU8STRV("minecraft:triangles_top"),			MU8STRV("tts") },
		{ MU8STRV("minecraft:diagonal_left"),			MU8STRV("ld") },
		{ MU8STRV("minecraft:diagonal_up_right"),		MU8STRV("rd") },
		{ MU8STRV("minecraft:diagonal_up_left"),		MU8STRV("lud") },
		{ MU8STRV("minecraft:diagonal_right"),			MU8STRV("rud") },
		{ MU8STRV("minecraft:circle"),					MU8STRV("mc") },
		{ MU8STRV("minecraft:rhombus"),					MU8STRV("mr") },
		{ MU8STRV("minecraft:half_vertical"),			MU8STRV("vh") },
		{ MU8STRV("minecraft:half_horizontal"),			MU8STRV("hh") },
		{ MU8STRV("minecraft:half_vertical_right"),		MU8STRV("vhr") },
		{ MU8STRV("minecraft:half_horizontal_bottom"),	MU8STRV("hhb") },
		{ MU8STRV("minecraft:border"),					MU8STRV("bo") },
		{ MU8STRV("minecraft:curly_border"),			MU8STRV("cbo") },
		{ MU8STRV("minecraft:gradient"),				MU8STRV("gra") },
		{ MU8STRV("minecraft:gradient_up"),				MU8STRV("gru") },
		{ MU8STRV("minecraft:bricks"),					MU8STRV("bri") },
		{ MU8STRV("minecraft:globe"),					MU8STRV("glb") },
		{ MU8STRV("minecraft:creeper"),					MU8STRV("cre") },
		{ MU8STRV("minecraft:skull"),					MU8STRV("sku") },
		{ MU8STRV("minecraft:flower"),					MU8STRV("flo") },
		{ MU8STRV("minecraft:mojang"),					MU8STRV("moj") },
		{ MU8STRV("minecraft:piglin"),					MU8STRV("pig") },
	};

	auto itFind = mapPattern.find(strPattern);
	return itFind != mapPattern.end() ? itFind->second : std::forward<ST>(strPattern); // default -> str
}

NBT_Type::Int BeaconEffectMap(const NBT_Type::String &strEffect)
{
	const static std::unordered_map<NBT_Type::String, NBT_Type::Int> mapBeaconEffect =
	{
		{ MU8STR("minecraft:speed"),				1 },
		{ MU8STR("minecraft:haste"),				3 },
		{ MU8STR("minecraft:strength"),				5 },
		{ MU8STR("minecraft:jump_boost"),			8 },
		{ MU8STR("minecraft:regeneration"),			10 },
		{ MU8STR("minecraft:resistance"),			11 },
	};

	auto itFind = mapBeaconEffect.find(strEffect);
	return itFind != mapBeaconEffect.end() ? itFind->second : 1; // default speed
}

NBT_Type::Int AxolotlVariantMap(const NBT_Type::String &strVariant)
{
	const static std::unordered_map<NBT_Type::String, NBT_Type::Int> mapAxolotlVariant =
	{
		{ MU8STR("lucy"),	0 },
		{ MU8STR("wild"),	1 },
		{ MU8STR("gold"),	2 },
		{ MU8STR("cyan"),	3 },
		{ MU8STR("blue"),	4 },
	};

	auto itFind = mapAxolotlVariant.find(strVariant);
	return itFind != mapAxolotlVariant.end() ? itFind->second : 0; // default variant
}

consteval NBT_Type::Int MakeTropicalFishPattern(NBT_Type::Int iSize, NBT_Type::Int iMarking)
{
	using UINT = std::make_unsigned_t<NBT_Type::Int>;
	using UBYTE = std::make_unsigned_t<NBT_Type::Byte>;
	return (((UINT)(UBYTE)iMarking) << 8) | (((UINT)(UBYTE)iSize) << 0);//低8bit为0或1，代表体型，高8bit为0~5(包含)，代表花纹
}

NBT_Type::Int TropicalFishPatternMap(const NBT_Type::String &strPattern)
{
	const static std::unordered_map<NBT_Type::String, NBT_Type::Int> mapTropicalFishPattern =
	{
		{ MU8STR("kob"),		MakeTropicalFishPattern(0, 0) },
		{ MU8STR("sunstreak"),	MakeTropicalFishPattern(0, 1) },
		{ MU8STR("snooper"),	MakeTropicalFishPattern(0, 2) },
		{ MU8STR("dasher"),		MakeTropicalFishPattern(0, 3) },
		{ MU8STR("brinely"),	MakeTropicalFishPattern(0, 4) },
		{ MU8STR("spotty"),		MakeTropicalFishPattern(0, 5) },

		{ MU8STR("flopper"),	MakeTropicalFishPattern(1, 0) },
		{ MU8STR("stripey"),	MakeTropicalFishPattern(1, 1) },
		{ MU8STR("glitter"),	MakeTropicalFishPattern(1, 2) },
		{ MU8STR("blockfish"),	MakeTropicalFishPattern(1, 3) },
		{ MU8STR("betty"),		MakeTropicalFishPattern(1, 4) },
		{ MU8STR("clayfish"),	MakeTropicalFishPattern(1, 5) },
	};

	auto itFind = mapTropicalFishPattern.find(strPattern);
	return itFind != mapTropicalFishPattern.end() ? itFind->second : MakeTropicalFishPattern(0, 0); // default pattern: kob
}

enum class HandArmorSlot
{
	mainhand,
	offhand,
	feet,
	legs,
	chest,
	head,
	body,
	saddle,
	unknown,
};

HandArmorSlot GetHandArmorSlot(const NBT_Type::String &strSlot)
{
	const static std::unordered_map<NBT_Type::String, HandArmorSlot> mapSlot =
	{
		{ MU8STR("mainhand"),	HandArmorSlot::mainhand },
		{ MU8STR("offhand"),	HandArmorSlot::offhand },
		{ MU8STR("feet"),		HandArmorSlot::feet },
		{ MU8STR("legs"),		HandArmorSlot::legs },
		{ MU8STR("chest"),		HandArmorSlot::chest },
		{ MU8STR("head"),		HandArmorSlot::head },
		{ MU8STR("body"),		HandArmorSlot::body },
		{ MU8STR("saddle"),		HandArmorSlot::saddle },
	};

	auto it = mapSlot.find(strSlot);
	return it != mapSlot.end() ? it->second : HandArmorSlot::unknown;
}

enum class HideFlag : NBT_Type::Int
{
	NONE			= 0,		//无
	ENCHANTMENTS	= 1 << 0,	//附魔名
	MODIFIERS		= 1 << 1,	//属性修饰符
	UNBREAKABLE		= 1 << 2,	//无法破坏
	CAN_DESTROY		= 1 << 3,	//可破坏
	CAN_PLACE		= 1 << 4,	//可放置
	ADDITIONAL		= 1 << 5,	//物品自身附加提示
	DYED_COLOR		= 1 << 6,	//染色
	UPGRADES		= 1 << 7,	//盔甲纹饰
	ALL				= 255,		//所有
};


HideFlag HideFlagsMapping(const NBT_Type::String &strFlag)
{
	const static std::unordered_map<NBT_Type::String, HideFlag> mapFlag =
	{
		{ MU8STRV("minecraft:enchantments"),			HideFlag::ENCHANTMENTS },//附魔是这个，但是附魔书不是
		{ MU8STRV("minecraft:attribute_modifiers"),		HideFlag::MODIFIERS },
		{ MU8STRV("minecraft:unbreakable"),				HideFlag::UNBREAKABLE },
		{ MU8STRV("minecraft:can_break"),				HideFlag::CAN_DESTROY },
		{ MU8STRV("minecraft:can_place_on"),			HideFlag::CAN_PLACE },
		{ MU8STRV("minecraft:dyed_color"),				HideFlag::DYED_COLOR },
		{ MU8STRV("minecraft:trim"),					HideFlag::UPGRADES },

		{ MU8STRV("minecraft:stored_enchantments"),		HideFlag::ADDITIONAL },//附魔书的是例外，这东西属于工具提示，Mojang很神奇吧？
		{ MU8STRV("minecraft:banner_patterns"),			HideFlag::ADDITIONAL },
		{ MU8STRV("minecraft:block_state"),				HideFlag::ADDITIONAL },
		{ MU8STRV("minecraft:block_entity_data"),		HideFlag::ADDITIONAL },
		{ MU8STRV("minecraft:bundle_contents"),			HideFlag::ADDITIONAL },
		{ MU8STRV("minecraft:charged_projectiles"),		HideFlag::ADDITIONAL },
		{ MU8STRV("minecraft:container"),				HideFlag::ADDITIONAL },
		{ MU8STRV("minecraft:firework_explosion"),		HideFlag::ADDITIONAL },
		{ MU8STRV("minecraft:fireworks"),				HideFlag::ADDITIONAL },
		{ MU8STRV("minecraft:instrument"),				HideFlag::ADDITIONAL },
		{ MU8STRV("minecraft:map_id"),					HideFlag::ADDITIONAL },
		{ MU8STRV("minecraft:painting/variant"),		HideFlag::ADDITIONAL },
		{ MU8STRV("minecraft:pot_decorations"),			HideFlag::ADDITIONAL },
		{ MU8STRV("minecraft:potion_contents"),			HideFlag::ADDITIONAL },
		{ MU8STRV("minecraft:suspicious_stew_effects"),	HideFlag::ADDITIONAL },
		{ MU8STRV("minecraft:tropical_fish/pattern"),	HideFlag::ADDITIONAL },
		{ MU8STRV("minecraft:written_book_content"),	HideFlag::ADDITIONAL },
		{ MU8STRV("minecraft:jukebox_playable"),		HideFlag::ADDITIONAL },
	};

	auto it = mapFlag.find(strFlag);
	return it != mapFlag.end() ? it->second : HideFlag::NONE;
}

template<typename ST>
requires(std::same_as<std::remove_cvref_t<ST>, NBT_Type::String>)
NBT_Type::String EnchantmentsIdMapping(ST &&strId)
{
	const static std::unordered_map<NBT_Type::String, NBT_Type::String> mapId =
	{
		{ MU8STRV("minecraft:sweeping_edge"), MU8STRV("minecraft:sweeping")},
	};

	auto it = mapId.find(strId);
	return it != mapId.end() ? it->second : std::forward<ST>(strId);
}

NBT_Type::Int EffectIdMap(const NBT_Type::String &strId)
{
	const static std::unordered_map<NBT_Type::String, NBT_Type::Int> mapId =
	{
		{ MU8STRV("minecraft:speed"),				NBT_Type::Int{ 1 } },
		{ MU8STRV("minecraft:slowness"),			NBT_Type::Int{ 2 } },
		{ MU8STRV("minecraft:haste"),				NBT_Type::Int{ 3 } },
		{ MU8STRV("minecraft:mining_fatigue"),		NBT_Type::Int{ 4 } },
		{ MU8STRV("minecraft:strength"),			NBT_Type::Int{ 5 } },
		{ MU8STRV("minecraft:instant_health"),		NBT_Type::Int{ 6 } },
		{ MU8STRV("minecraft:instant_damage"),		NBT_Type::Int{ 7 } },
		{ MU8STRV("minecraft:jump_boost"),			NBT_Type::Int{ 8 } },
		{ MU8STRV("minecraft:nausea"),				NBT_Type::Int{ 9 } },
		{ MU8STRV("minecraft:regeneration"),		NBT_Type::Int{ 10 } },
		{ MU8STRV("minecraft:resistance"),			NBT_Type::Int{ 11 } },
		{ MU8STRV("minecraft:fire_resistance"),		NBT_Type::Int{ 12 } },
		{ MU8STRV("minecraft:water_breathing"),		NBT_Type::Int{ 13 } },
		{ MU8STRV("minecraft:invisibility"),		NBT_Type::Int{ 14 } },
		{ MU8STRV("minecraft:blindness"),			NBT_Type::Int{ 15 } },
		{ MU8STRV("minecraft:night_vision"),		NBT_Type::Int{ 16 } },
		{ MU8STRV("minecraft:hunger"),				NBT_Type::Int{ 17 } },
		{ MU8STRV("minecraft:weakness"),			NBT_Type::Int{ 18 } },
		{ MU8STRV("minecraft:poison"),				NBT_Type::Int{ 19 } },
		{ MU8STRV("minecraft:wither"),				NBT_Type::Int{ 20 } },
		{ MU8STRV("minecraft:health_boost"),		NBT_Type::Int{ 21 } },
		{ MU8STRV("minecraft:absorption"),			NBT_Type::Int{ 22 } },
		{ MU8STRV("minecraft:saturation"),			NBT_Type::Int{ 23 } },
		{ MU8STRV("minecraft:glowing"),				NBT_Type::Int{ 24 } },
		{ MU8STRV("minecraft:levitation"),			NBT_Type::Int{ 25 } },
		{ MU8STRV("minecraft:luck"),				NBT_Type::Int{ 26 } },
		{ MU8STRV("minecraft:unluck"),				NBT_Type::Int{ 27 } },
		{ MU8STRV("minecraft:slow_falling"),		NBT_Type::Int{ 28 } },
		{ MU8STRV("minecraft:conduit_power"),		NBT_Type::Int{ 29 } },
		{ MU8STRV("minecraft:dolphins_grace"),		NBT_Type::Int{ 30 } },
		{ MU8STRV("minecraft:bad_omen"),			NBT_Type::Int{ 31 } },
		{ MU8STRV("minecraft:hero_of_the_village"),	NBT_Type::Int{ 32 } },
		{ MU8STRV("minecraft:darkness"),			NBT_Type::Int{ 33 } },
	};

	auto it = mapId.find(strId);
	return it != mapId.end() ? it->second : NBT_Type::Int{ 0 };//default
}


enum class AecParticleType : uint8_t
{
	BlockState = 0,
	Item,
	Dust,
	DustColorTransition,
	SculkCharge,
	Shriek,
	Vibration,
	Simple,
	Unknown,
};

AecParticleType MapAecParticleType(const NBT_Type::String &strParticle)
{
	static const std::unordered_map<NBT_Type::String, AecParticleType> mapAecParticleType =
	{
		{ MU8STRV("minecraft:block"),					AecParticleType::BlockState },
		{ MU8STRV("minecraft:block_marker"),			AecParticleType::BlockState },
		{ MU8STRV("minecraft:falling_dust"),			AecParticleType::BlockState },
		{ MU8STRV("minecraft:item"),					AecParticleType::Item },
		{ MU8STRV("minecraft:dust"),					AecParticleType::Dust },
		{ MU8STRV("minecraft:dust_color_transition"),	AecParticleType::DustColorTransition },
		{ MU8STRV("minecraft:sculk_charge"),			AecParticleType::SculkCharge },
		{ MU8STRV("minecraft:shriek"),					AecParticleType::Shriek },
		{ MU8STRV("minecraft:vibration"),				AecParticleType::Vibration },

		//无参数粒子统一走 Simple
		{ MU8STRV("minecraft:ambient_entity_effect"),	AecParticleType::Simple },
		{ MU8STRV("minecraft:angry_villager"),			AecParticleType::Simple },
		{ MU8STRV("minecraft:bubble"),					AecParticleType::Simple },
		{ MU8STRV("minecraft:cloud"),					AecParticleType::Simple },
		{ MU8STRV("minecraft:crit"),					AecParticleType::Simple },
		{ MU8STRV("minecraft:damage_indicator"),		AecParticleType::Simple },
		{ MU8STRV("minecraft:dragon_breath"),			AecParticleType::Simple },
		{ MU8STRV("minecraft:dripping_lava"),			AecParticleType::Simple },
		{ MU8STRV("minecraft:falling_lava"),			AecParticleType::Simple },
		{ MU8STRV("minecraft:landing_lava"),			AecParticleType::Simple },
		{ MU8STRV("minecraft:dripping_water"),			AecParticleType::Simple },
		{ MU8STRV("minecraft:falling_water"),			AecParticleType::Simple },
		{ MU8STRV("minecraft:effect"),					AecParticleType::Simple },
		{ MU8STRV("minecraft:elder_guardian"),			AecParticleType::Simple },
		{ MU8STRV("minecraft:enchanted_hit"),			AecParticleType::Simple },
		{ MU8STRV("minecraft:enchant"),					AecParticleType::Simple },
		{ MU8STRV("minecraft:end_rod"),					AecParticleType::Simple },
		{ MU8STRV("minecraft:entity_effect"),			AecParticleType::Simple },
		{ MU8STRV("minecraft:explosion_emitter"),		AecParticleType::Simple },
		{ MU8STRV("minecraft:explosion"),				AecParticleType::Simple },
		{ MU8STRV("minecraft:sonic_boom"),				AecParticleType::Simple },
		{ MU8STRV("minecraft:firework"),				AecParticleType::Simple },
		{ MU8STRV("minecraft:fishing"),					AecParticleType::Simple },
		{ MU8STRV("minecraft:flame"),					AecParticleType::Simple },
		{ MU8STRV("minecraft:cherry_leaves"),			AecParticleType::Simple },
		{ MU8STRV("minecraft:sculk_soul"),				AecParticleType::Simple },
		{ MU8STRV("minecraft:sculk_charge_pop"),		AecParticleType::Simple },
		{ MU8STRV("minecraft:soul_fire_flame"),			AecParticleType::Simple },
		{ MU8STRV("minecraft:soul"),					AecParticleType::Simple },
		{ MU8STRV("minecraft:flash"),					AecParticleType::Simple },
		{ MU8STRV("minecraft:happy_villager"),			AecParticleType::Simple },
		{ MU8STRV("minecraft:composter"),				AecParticleType::Simple },
		{ MU8STRV("minecraft:heart"),					AecParticleType::Simple },
		{ MU8STRV("minecraft:instant_effect"),			AecParticleType::Simple },
		{ MU8STRV("minecraft:item_slime"),				AecParticleType::Simple },
		{ MU8STRV("minecraft:item_snowball"),			AecParticleType::Simple },
		{ MU8STRV("minecraft:large_smoke"),				AecParticleType::Simple },
		{ MU8STRV("minecraft:lava"),					AecParticleType::Simple },
		{ MU8STRV("minecraft:mycelium"),				AecParticleType::Simple },
		{ MU8STRV("minecraft:note"),					AecParticleType::Simple },
		{ MU8STRV("minecraft:poof"),					AecParticleType::Simple },
		{ MU8STRV("minecraft:portal"),					AecParticleType::Simple },
		{ MU8STRV("minecraft:rain"),					AecParticleType::Simple },
		{ MU8STRV("minecraft:smoke"),					AecParticleType::Simple },
		{ MU8STRV("minecraft:sneeze"),					AecParticleType::Simple },
		{ MU8STRV("minecraft:spit"),					AecParticleType::Simple },
		{ MU8STRV("minecraft:squid_ink"),				AecParticleType::Simple },
		{ MU8STRV("minecraft:sweep_attack"),			AecParticleType::Simple },
		{ MU8STRV("minecraft:totem_of_undying"),		AecParticleType::Simple },
		{ MU8STRV("minecraft:underwater"),				AecParticleType::Simple },
		{ MU8STRV("minecraft:splash"),					AecParticleType::Simple },
		{ MU8STRV("minecraft:witch"),					AecParticleType::Simple },
		{ MU8STRV("minecraft:bubble_pop"),				AecParticleType::Simple },
		{ MU8STRV("minecraft:current_down"),			AecParticleType::Simple },
		{ MU8STRV("minecraft:bubble_column_up"),		AecParticleType::Simple },
		{ MU8STRV("minecraft:nautilus"),				AecParticleType::Simple },
		{ MU8STRV("minecraft:dolphin"),					AecParticleType::Simple },
		{ MU8STRV("minecraft:campfire_cosy_smoke"),		AecParticleType::Simple },
		{ MU8STRV("minecraft:campfire_signal_smoke"),	AecParticleType::Simple },
		{ MU8STRV("minecraft:dripping_honey"),			AecParticleType::Simple },
		{ MU8STRV("minecraft:falling_honey"),			AecParticleType::Simple },
		{ MU8STRV("minecraft:landing_honey"),			AecParticleType::Simple },
		{ MU8STRV("minecraft:falling_nectar"),			AecParticleType::Simple },
		{ MU8STRV("minecraft:falling_spore_blossom"),	AecParticleType::Simple },
		{ MU8STRV("minecraft:ash"),						AecParticleType::Simple },
		{ MU8STRV("minecraft:crimson_spore"),			AecParticleType::Simple },
		{ MU8STRV("minecraft:warped_spore"),			AecParticleType::Simple },
		{ MU8STRV("minecraft:spore_blossom_air"),		AecParticleType::Simple },
		{ MU8STRV("minecraft:dripping_obsidian_tear"),	AecParticleType::Simple },
		{ MU8STRV("minecraft:falling_obsidian_tear"),	AecParticleType::Simple },
		{ MU8STRV("minecraft:landing_obsidian_tear"),	AecParticleType::Simple },
		{ MU8STRV("minecraft:reverse_portal"),			AecParticleType::Simple },
		{ MU8STRV("minecraft:white_ash"),				AecParticleType::Simple },
		{ MU8STRV("minecraft:small_flame"),				AecParticleType::Simple },
		{ MU8STRV("minecraft:snowflake"),				AecParticleType::Simple },
		{ MU8STRV("minecraft:dripping_dripstone_lava"),	AecParticleType::Simple },
		{ MU8STRV("minecraft:falling_dripstone_lava"),	AecParticleType::Simple },
		{ MU8STRV("minecraft:dripping_dripstone_water"),AecParticleType::Simple },
		{ MU8STRV("minecraft:falling_dripstone_water"),	AecParticleType::Simple },
		{ MU8STRV("minecraft:glow_squid_ink"),			AecParticleType::Simple },
		{ MU8STRV("minecraft:glow"),					AecParticleType::Simple },
		{ MU8STRV("minecraft:wax_on"),					AecParticleType::Simple },
		{ MU8STRV("minecraft:wax_off"),					AecParticleType::Simple },
		{ MU8STRV("minecraft:electric_spark"),			AecParticleType::Simple },
		{ MU8STRV("minecraft:scrape"),					AecParticleType::Simple },
		{ MU8STRV("minecraft:egg_crack"),				AecParticleType::Simple },
	};


	auto it = mapAecParticleType.find(strParticle);
	return it != mapAecParticleType.end() ? it->second : AecParticleType::Unknown;
}

NBT_Type::Int GetMinecartDefaultDisplayOffset(const NBT_Type::String &strEntityId)
{
	static const std::unordered_map<NBT_Type::String, NBT_Type::Int> mapDisplayOffset =
	{
		{ MU8STR("minecraft:minecart"),					NBT_Type::Int{ 6 } },
		{ MU8STR("minecraft:chest_minecart"),			NBT_Type::Int{ 8 } },
		{ MU8STR("minecraft:hopper_minecart"),			NBT_Type::Int{ 1 } },
		{ MU8STR("minecraft:furnace_minecart"),			NBT_Type::Int{ 6 } },
		{ MU8STR("minecraft:tnt_minecart"),				NBT_Type::Int{ 6 } },
		{ MU8STR("minecraft:spawner_minecart"),			NBT_Type::Int{ 6 } },
		{ MU8STR("minecraft:command_block_minecart"),	NBT_Type::Int{ 6 } },
	};

	auto itFind = mapDisplayOffset.find(strEntityId);
	return itFind != mapDisplayOffset.end() ? itFind->second : NBT_Type::Int{ 6 };
}
