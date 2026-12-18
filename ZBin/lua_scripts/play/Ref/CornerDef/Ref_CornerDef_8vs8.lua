--角球防守，增加norPass的状态，保证norPass的时候盯防first的优先级最高
--防守头球，defendHead,flag.allow_dss + flag.avoid_stop_ball_circle + flag.avoid_their_ballplacement_area实时有防开球车
--可以修改的地方有attacker5,attacker6,可以改变防头球车的匹配优先级，或者去掉防开球车，加一盯人车
--zak modify 2022/11/27
local DSS_FLAG = flag.allow_dss + flag.avoid_stop_ball_circle + flag.avoid_their_ballplacement_area

--zak mark: fit 12*9 court. Better use field param
local COR_DEF_POS1 = {
	CGeoPoint:new_local(-5400,-1700),
	CGeoPoint:new_local(-4200,0),
	CGeoPoint:new_local(-4400,-1600),
}
local COR_DEF_POS2 = {
	CGeoPoint:new_local(-5400,1700),
	CGeoPoint:new_local(-4200,0),
	CGeoPoint:new_local(-4400,1600),
}

function getAttackerNum(i)
    return function ()
        return defenceSquence:getAttackNum(i)
    end
end

local DEFEND_POS = function(n)
	return function ()
		if ball.posY() >= 0 then
			return COR_DEF_POS1[n]
		else
			return COR_DEF_POS2[n]
		end
	end
end

local BP_FINISH = false
local KICKER_TASK = function()
	return function()
		if cond.ballPlaceFinish() then
			BP_FINISH = true
		end
		if cond.ballPlaceUnfinish() then
			BP_FINISH = false
		end
		if cond.ourBallPlace() and not (BP_FINISH) then
			return task.fetchBall(ball.placementPos,_,true)
		end
		return task.defendKick(_,_,_,_,DSS_FLAG)
	end
end

gPlayTable.CreatePlay{

firstState = "beginning",

switch = function()
	if cond.ballMoved() then
		return "exit"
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
	Leader   = KICKER_TASK(),
	Special  = task.goSpeciPos(DEFEND_POS(1), player.toBallDir, DSS_FLAG),
	Middle   = task.goSpeciPos(DEFEND_POS(2), player.toBallDir, DSS_FLAG),
	Defender = task.goSpeciPos(DEFEND_POS(3), player.toBallDir, DSS_FLAG),
	Assister = task.zback(3,1),
	Fronter  = task.zback(3,2),
	Center   = task.zback(3,3),
	Goalie   = task.zgoalie(),
	match    = "(AFC)[L][SMD]"
},

["attacker0"] = {
	Leader   = KICKER_TASK(),
	Special  = task.goSpeciPos(DEFEND_POS(1), player.toBallDir, DSS_FLAG),
	Middle   = task.goSpeciPos(DEFEND_POS(2), player.toBallDir, DSS_FLAG),
	Defender = task.goSpeciPos(DEFEND_POS(3), player.toBallDir, DSS_FLAG),
	Assister = task.zback(3,1),
	Fronter  = task.zback(3,2),
	Center   = task.zback(3,3),
	Goalie   = task.zgoalie(),
	match    = "(AFC)[L][SMD]"
},

["attacker1"] = {
	Leader   = KICKER_TASK(),
	Special  = task.goSpeciPos(DEFEND_POS(1), player.toBallDir, DSS_FLAG),
	Middle   = task.goSpeciPos(DEFEND_POS(2), player.toBallDir, DSS_FLAG),
	Defender = task.zmarking("Zero",_,getAttackerNum(0)),
	Assister = task.zback(3,1),
	Fronter  = task.zback(3,2),
	Center   = task.zback(3,3),
	Goalie   = task.zgoalie(),
	match    = "(AFC)[D][L][SM]"
},

["attacker2"] = {
	Leader   = KICKER_TASK(),
	Special  = task.goSpeciPos(DEFEND_POS(1), player.toBallDir, DSS_FLAG),
	Middle   = task.zmarking("First", DSS_FLAG, getAttackerNum(1)),
	Defender = task.zmarking("Zero", DSS_FLAG, getAttackerNum(0)),
	Assister = task.zback(3,1),
	Center   = task.zback(3,2),
	Fronter  = task.zback(3,3),
	Goalie   = task.zgoalie(),
	match    = "(AFC)[DM][L][S]"
},

["attacker3"] = {
	Leader   = KICKER_TASK(),
	Special  = task.zmarking("Second", DSS_FLAG, getAttackerNum(2)),
	Middle   = task.zmarking("First", DSS_FLAG, getAttackerNum(1)),
	Defender = task.zmarking("Zero", DSS_FLAG, getAttackerNum(0)),
	Assister = task.zback(3,1),
	Center   = task.zback(3,2),
	Fronter  = task.zback(3,3),
	Goalie   = task.zgoalie(),
	match    = "(AFC)[DMS][L]"
},

["attacker4"] = {
	Leader   = task.zmarking("Third", DSS_FLAG, getAttackerNum(3)),
	Special  = task.zmarking("Second", DSS_FLAG, getAttackerNum(2)),
	Middle   = task.zmarking("First", DSS_FLAG, getAttackerNum(1)),
	Defender = task.zmarking("Zero", DSS_FLAG, getAttackerNum(0)),
	Assister = task.zback(3,1),
	Center   = task.zback(3,2),
	Fronter  = task.zback(3,3),
	Goalie   = task.zgoalie(),
	match    = "(AFC)[DMSL]"
},

["attacker5"] = {
	Leader   = task.zmarking("Third", DSS_FLAG, getAttackerNum(3)),
	Special  = task.zmarking("Second", DSS_FLAG, getAttackerNum(2)),
	Middle   = task.zmarking("First", DSS_FLAG, getAttackerNum(1)),
	Defender = task.zmarking("Zero", DSS_FLAG, getAttackerNum(0)),
	Assister = task.zmarking("Fourth", DSS_FLAG, getAttackerNum(4)),
	Center   = task.zback(2,2),
	Fronter  = task.zback(2,1),
	Goalie   = task.zgoalie(),
	match    = "(FC)[ADMSL]"
},

name = "Ref_CornerDef_8vs8",
applicable ={
	exp = "a",
	a   = true
},
attribute = "defense",
timeout   = 99999
}