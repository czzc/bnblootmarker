class CfgPatches
{
	class BNBLootMarker
	{
		units[]={};
		weapons[]={};
		requiredVersion=0.1;
		requiredAddons[]=
		{
			"DZ_Data",
			"DayZExpansion_Core_Scripts",
			"DayZExpansion_Navigation_Scripts",
			"DayZExpansion_AI_Scripts"
		};
	};
};
class CfgMods
{
	class BNBLootMarker
	{
		dir="BNBLootMarker";
		name="BNB Loot Marker";
		credits="Bad News Bears (cazzac)";
		author="cazzac";
		authorID="0";
		version="0.1.0";
		extra=0;
		type="mod";
		hideName=0;
		hidePicture=0;
		dependencies[]=
		{
			"Game",
			"World",
			"Mission"
		};
		class defs
		{
			class worldScriptModule
			{
				value="";
				files[]=
				{
					"BNBLootMarker/Scripts/4_World"
				};
			};
		};
	};
};
