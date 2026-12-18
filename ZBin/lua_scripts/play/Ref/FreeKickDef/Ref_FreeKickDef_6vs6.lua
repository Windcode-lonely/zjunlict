--zak modify 2023/4/13
--can improve by considering their kick position
local Static = 0 -- all static option

local DSS_FLAG = flag.allow_dss + flag.avoid_stop_ball_circle + flag.avoid_their_ballplacement_area

--点位的顺序决定重要性，在盯人时会优先放弃最后的点位
local DEF_POS1 = {
	CGeoPoint:new_local(-param.pitchLength / 2 + param.penaltyDepth / 2, -param.penaltyWidth / 2 - 500),
	CGeoPoint:new_local(-param.pitchLength / 2 + param.penaltyDepth + 400, 0),
	CGeoPoint:new_local(-param.pitchLength / 2 + param.penaltyDepth + 400, -param.penaltyWidth / 2),
	CGeoPoint:new_local(-param.pitchLength / 2 + param.penaltyDepth + 400, param.penaltyWidth / 2),
}
local DEF_POS2 = {
	CGeoPoint:new_local(-param.pitchLength / 2 + param.penaltyDepth / 2, param.penaltyWidth / 2 + 500),
	CGeoPoint:new_local(-param.pitchLength / 2 + param.penaltyDepth + 400, 0),
	CGeoPoint:new_local(-param.pitchLength / 2 + param.penaltyDepth + 400, param.penaltyWidth / 2),
	CGeoPoint:new_local(-param.pitchLength / 2 + param.penaltyDepth + 400, -param.penaltyWidth / 2),
}

local function getAttackerNum(i)
    return function ()
        return defenceSquence:getAttackNum(i)
    end
end

local DEFEND_POS = function(n)
	return function ()
		if ball.posY() >= 0 then
			return DEF_POS1[n]
		else
			return DEF_POS2[n]
		end
	end
end

gPlayTable.CreatePlay{

firstState = "beginning",

switch = function()
	if cond.ballMoved() then
		return "exit"
	end
	if Static == 1 then
		return "attacker0"
	end

	local attackerAmount = defenceSquence:attackerAmount()
	if attackerAmount < 0 then
		attackerAmount = 0
	elseif attackerAmount > 5 then
		attackerAmount = 5
	end

	return "attacker"..attackerAmount
end,

["beginning"] = {
	Leader   = task.defendKick(_,_,_,_,DSS_FLAG),
	Special  = task.goSpeciPos(DEFEND_POS(1), player.toBallDir, DSS_FLAG),
	Middle   = task.goSpeciPos(DEFEND_POS(2), player.toBallDir, DSS_FLAG),
	Center   = task.zback(2,2),
	Fronter  = task.zback(2,1),
	Goalie   = task.zgoalie(),
	match    = "[SMCF][L]"
},

["attacker0"] = {
	Leader   = task.defendKick(_,_,_,_,DSS_FLAG),
	Special  = task.goSpeciPos(DEFEND_POS(1), player.toBallDir, DSS_FLAG),
	Middle   = task.goSpeciPos(DEFEND_POS(2), player.toBallDir, DSS_FLAG),
	Center   = task.zback(2,2),
	Fronter  = task.zback(2,1),
	Goalie   = task.zgoalie(),
	match    = "[SM][CF][L]"
},

["attacker1"] = {
    Leader   = task.zmarking("Zero", DSS_FLAG, getAttackerNum(0)),
    Special  = task.goSpeciPos(DEFEND_POS(1), player.toBallDir, DSS_FLAG),
    Middle   = task.goSpeciPos(DEFEND_POS(2), player.toBallDir, DSS_FLAG),
    Center   = task.zback(2,2),
    Fronter  = task.zback(2,1),
    Goalie   = task.zgoalie(),
    match    = "[MS][L][CF]"
},

["attacker2"] = {
    Leader   = task.zmarking("Zero", DSS_FLAG, getAttackerNum(0)),
    Special  = task.goSpeciPos(DEFEND_POS(1), player.toBallDir, DSS_FLAG),
    Middle   = task.goSpeciPos(DEFEND_POS(2), player.toBallDir, DSS_FLAG),
    Center   = task.zmarking("First", DSS_FLAG, getAttackerNum(1)),
    Fronter  = task.zback(1,1),
    Goalie   = task.zgoalie(),
    match    = "[SM][CL][F]"
},

["attacker3"] = {
    Leader   = task.zmarking("Zero", DSS_FLAG, getAttackerNum(0)),
    Special  = task.goSpeciPos(DEFEND_POS(1), player.toBallDir, DSS_FLAG),
    Middle   = task.goSpeciPos(DEFEND_POS(2), player.toBallDir, DSS_FLAG),
    Center   = task.zmarking("First", DSS_FLAG, getAttackerNum(1)),
    Fronter  = task.zmarking("Second", DSS_FLAG, getAttackerNum(2)),
    Goalie   = task.zgoalie(),
    match    = "[SM][CLF]"  
},

["attacker4"] = {
    Leader   = task.zmarking("Zero", DSS_FLAG, getAttackerNum(0)),
    Special  = task.goSpeciPos(DEFEND_POS(1), player.toBallDir, DSS_FLAG),
    Middle   = task.zmarking("Third", DSS_FLAG, getAttackerNum(3)),
    Center   = task.zmarking("First", DSS_FLAG, getAttackerNum(1)),
    Fronter  = task.zmarking("Second", DSS_FLAG, getAttackerNum(2)),
    Goalie   = task.zgoalie(),
    match    = "[S][CLFM]"  
},

["attacker5"] = {
    Leader   = task.zmarking("Zero", DSS_FLAG, getAttackerNum(0)),
    Special  = task.zmarking("Fourth", DSS_FLAG, getAttackerNum(4)),
    Middle   = task.zmarking("Third", DSS_FLAG, getAttackerNum(3)),
    Center   = task.zmarking("First", DSS_FLAG, getAttackerNum(1)),
    Fronter  = task.zmarking("Second", DSS_FLAG, getAttackerNum(2)),
    Goalie   = task.zgoalie(),
    match    = "[SCLFM]"   
},

name = "Ref_FreeKickDef_6vs6",
applicable ={
	exp = "a",
	a   = true
},
attribute = "defense",
timeout   = 99999
}