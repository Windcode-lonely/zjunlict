--zak modify 2022/12/8: re-arrange for more convenient adjustment
--note:only tested to fit current script system(8v8 & 11v11)
--comment: 6v6 is now available 2023/4/13
playerNum =11

if playerNum == 6 then
	gOppoConfig = {
		KickOff     = "Ref_KickOff_6vs6",
		KickOffDef  = "Ref_KickOffDef_6vs6",
		
		FreeKick    = "Ref_FreeKick_6vs6",
		FreeKickDef = "Ref_FreeKickDef_6vs6",

		-- PenaltyKick = "Ref_PenaltyKickV3_6V6",
		-- PenaltyDef  = "Ref_PenaltyDefV1_6V6",
		-- Shootout    = "Ref_BIG_penalty2021",
		-- ShootoutDef = "Ref_Big_PenaltyDef_8V8",
		PenaltyKick = "Ref_PenaltyKick",
		-- PenaltyDef  = "Ref_PenaltyDef_DiegoAlves",
		PenaltyDef = "Ref_PenaltyDef",

		NorPlay     = "NormalPlayNew11vs11",

		Stop   		= "Ref_StopZMarking_6vs6",
		Placement   = "Ref_BallPlace2Stop_6vs6",

		IfHalfField = false,
		USE_ZPASS = false
	}
elseif playerNum == 8 then
	gOppoConfig = {
		KickOff     = "Ref_KickOff_8vs8",
		KickOffDef  = "Ref_KickOffDef_8vs8",
		
		FreeKick    = "Ref_FreeKick_8vs8",
		FreeKickDef = "Ref_FreeKickDef_8vs8",

		-- PenaltyKick = "Ref_PenaltyKickV3_8V8",
		-- PenaltyDef  = "Ref_PenaltyDefV1_8V8",
		-- Shootout    = "Ref_Big_PenaltyKick_8V8",
		-- ShootoutDef = "Ref_Big_PenaltyDef_8V8",
		PenaltyKick = "Ref_PenaltyKick",
		PenaltyDef  = "Ref_PenaltyDef",

		NorPlay     = "NormalPlayMessi_8vs8",

		Stop   		= "Ref_StopZMarking_8vs8",
		Placement   = "Ref_BallPlace2Stop_8vs8",

		IfHalfField = false,
		USE_ZPASS = false
	}
elseif playerNum == 11 then

	local USE_TRANSITION_STATES = CGetSettings("MessiNew/USE_TRANSITION_STATES", "Bool") -- 2026, more transition states added

	if USE_TRANSITION_STATES then
		INTERNATIONAL_NOR_SCRIPT = "TSNormalPlay11v11_2026I"
	else
		INTERNATIONAL_NOR_SCRIPT = "NormalPlay11v11_2026I"
	end

	gOppoConfig = {
		--KickOff     = "Ref_KickOff_11vs11",
		-- KickOff = "Ref_KickOff_offensive",     --wang lijie add
		-- KickOff = "Ref_KickOff_Jack", 
		 KickOff = "Ref_KickOff_2026N", -- 2026 national test
		-- KickOff = "Ref_KickOff_Direct",
		KickOffDef  = "Ref_KickOffDef_11vs11",	

		--FreeKick    = "Ref_FreeKick_11vs11",
		FreeKick    = "Ref_FreeKick_Tigers",		
		-- FreeKick = "WardProwseFreeKick",
		-- FreeKick = "Ref_FreeKick_Flat",
		FreeKickDef = "Ref_FreeKickDef_11vs11",

		-- PenaltyKick = "Ref_PenaltyKick_11V11",
		-- PenaltyDef  = "Ref_PenaltyDef_11V11",
		-- Shootout    = "Ref_Big_PenaltyKick_8V8",
		-- ShootoutDef = "Ref_Big_PenaltyDef_8V8",
		-- PenaltyKick = "Ref_PenaltyKick",
		PenaltyKick = "Ref_PenaltyKick_Yundou",
		-- PenaltyKick = "Ref_PenaltyKick_Aguero",
		--PenaltyDef  = "Ref_PenaltyDef",
		PenaltyDef = "Ref_PenaltyDef",
		-- PenaltyDef = "Ref_PenaltyDef_DiegoAlves",
		-- NorPlay     = "NormalPlayMessi_11vs11",
		-- NorPlay     = "NormalPlayNew11vs11",
		-- NorPlay = "NormalPlay11v11_2026I",
		-- NorPlay		= "GamepadPlay3vs3",

		NorPlay     = INTERNATIONAL_NOR_SCRIPT,

		Stop   		= "Ref_StopZMarking_11vs11",
		Placement   = "Ref_BallPlace2Stop_11vs11",
		
		IfHalfField = false,
		USE_ZPASS = false
	}
end

-- gOppoConfig = {
-- 	CornerKick  = {801,802,803,804,805},
-- 	FrontKick   = {801,802,803,804,805},
-- 	MiddleKick  = {"Ref_FrontKickV1901"},
-- 	BackKick    = {801, 802},
-- 	CenterKick  = function()
-- 	    if ball.refPosX() > 0 * param.pitchLength then
-- 	        return {"Ref_FrontKickV802"}
-- 	    else
-- 	        return {"Ref_FrontKickV1901"}
-- 	    end
-- 	end,
-- 	-- 8v8
-- 	KickOff     = "Ref_KickOffV801",

-- 	CornerDef   = "Ref_CornerDef_8vs8",
-- 	BackDef     = "Ref_BackDefV1_8vs8",
-- 	MiddleDef   = "Ref_MiddleDef_8vs8",
-- 	FrontDef    = "Ref_FrontDef_8vs8",
-- 	KickOffDef  = "Ref_KickOffDef_8vs8",

-- 	PenaltyKick = "Ref_PenaltyKick_8V8", --小点球
-- 	-- PenaltyKick = "Ref_Big_PenaltyKick_8V8", --大点球
-- 	-- PenaltyDef  = "Ref_Big_PenaltyDef_8V8", --大点球
-- 	PenaltyDef = "Ref_PenaltyDef_8V8", --小点球

-- 	NorPlay     = "NormalPlayMessi_8vs8",

-- 	IfHalfField = false,
-- 	USE_ZPASS = false
-- }