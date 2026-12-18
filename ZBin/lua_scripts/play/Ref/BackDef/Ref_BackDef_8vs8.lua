--走默认点优先
local BACK_DEF_POS1 = CGeoPoint:new_local(-3300,-1300)
local BACK_DEF_POS2 = CGeoPoint:new_local(-3300,1300)
local BACK_DEF_POS3 = CGeoPoint:new_local(-3400,0)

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
		return task.defendKick(_,_,_,_,flag.avoid_stop_ball_circle)--task.defendKick(100,leftUp,rightDown,1)--task.defendKick(_,_,_,_,flag.allow_dss + flag.avoid_stop_ball_circle + flag.avoid_their_ballplacement_area)
	end
end

local DEFEND_POS = function ()
	return function ()
		if ball.posY() >= 0 then
			return BACK_DEF_POS1
		else
			return BACK_DEF_POS2
		end
	end
end

gPlayTable.CreatePlay{

firstState = "beginning",

switch = function()
	if gCurrentState == "beginning" and
		defenceSquence:attackerAmount() <= 8 and defenceSquence:attackerAmount() > 0 then
		return "attacker"..defenceSquence:attackerAmount()
	elseif cond.ballMoved() then
		return "exit"
	else
		if defenceSquence:attackerAmount() <= param.maxPlayer and defenceSquence:attackerAmount() > 0 then
			return "attacker"..defenceSquence:attackerAmount()
		end
	end
end,

["beginning"] = {
	Leader = KICKER_TASK(),-- task.defendKick(_,_,_,_,flag.avoid_stop_ball_circle),
	Special  = task.goSpeciPos(DEFEND_POS(), player.toBallDir, flag.allow_dss + flag.avoid_stop_ball_circle + flag.avoid_their_ballplacement_area),
	Middle   = task.goSpeciPos(BACK_DEF_POS3, player.toBallDir, flag.allow_dss + flag.avoid_stop_ball_circle + flag.avoid_their_ballplacement_area),
	Fronter  = task.zmarking("Zero",flag.avoid_stop_ball_circle),
	Defender = task.zback(3,1),
	Assister = task.zback(3,2),
	Center   = task.zback(3,3),
	Goalie   = task.zgoalie(),
	match    = "[L][DAC][S][M][F]"
},

["attacker1"] = {
	Leader = KICKER_TASK(),-- task.defendKick(_,_,_,_,flag.avoid_stop_ball_circle),
	Special  = task.defendHead(flag.avoid_stop_ball_circle, CGeoPoint:new_local(-param.pitchLength/2.0 + param.penaltyDepth * 2, 0)),
	Middle   = task.goSpeciPos(DEFEND_POS(), player.toBallDir, flag.allow_dss + flag.avoid_stop_ball_circle + flag.avoid_their_ballplacement_area),
	Fronter  = task.zmarking("Zero",flag.avoid_stop_ball_circle),
	Defender = task.zback(3,1),
	Assister = task.zback(3,2),
	Center   = task.zback(3,3),
	Goalie   = task.zgoalie(),
	match    = "[L][ADC][M][S][F]"
},

["attacker2"] = {
	Leader = KICKER_TASK(),-- task.defendKick(_,_,_,_,flag.avoid_stop_ball_circle),
	Fronter  = task.zmarking("Zero",flag.avoid_stop_ball_circle),
	Special  = task.zmarking("First",flag.avoid_stop_ball_circle),
	Middle   = task.goSpeciPos(DEFEND_POS(), player.toBallDir, flag.allow_dss + flag.avoid_stop_ball_circle + flag.avoid_their_ballplacement_area),
	Defender = task.zback(3,1),
	Assister = task.zback(3,2),
	Center   = task.zback(3,3),
	Goalie   = task.zgoalie(),
	match    = "[L][FS][M][DAC]"
},

["attacker3"] = {
	Leader = KICKER_TASK(),-- task.defendKick(_,_,_,_,flag.avoid_stop_ball_circle),
	Special  = task.zmarking("First",flag.avoid_stop_ball_circle),
	Middle   = task.zmarking("Second",flag.avoid_stop_ball_circle),
	Defender = task.goSpeciPos(DEFEND_POS(), player.toBallDir, flag.allow_dss + flag.avoid_stop_ball_circle + flag.avoid_their_ballplacement_area),
	Fronter  = task.zback(3,1),
	Assister = task.zback(3,2),
	Center   = task.zback(3,3),
	Goalie   = task.zgoalie(),
	match    = "[L][MS][D][FAC]"
},

["attacker4"] = {
	Leader = KICKER_TASK(),-- task.defendKick(_,_,_,_,flag.avoid_stop_ball_circle),
	Special  = task.zmarking("First",flag.avoid_stop_ball_circle),
	Middle   = task.zmarking("Second",flag.avoid_stop_ball_circle),
	Defender = task.zmarking("Third",flag.avoid_stop_ball_circle),
	Assister = task.goSpeciPos(DEFEND_POS(), player.toBallDir, flag.allow_dss + flag.avoid_stop_ball_circle + flag.avoid_their_ballplacement_area),
	Fronter  = task.zback(2,1),
	Center   = task.zback(2,2),
	Goalie   = task.zgoalie(),
	match    = "[L][SM][A][D][FC]"
},

["attacker5"] = {
	Leader = KICKER_TASK(),-- task.defendKick(_,_,_,_,flag.avoid_stop_ball_circle),
	Special  = task.zmarking("First",flag.avoid_stop_ball_circle),
	Middle   = task.zmarking("Second",flag.avoid_stop_ball_circle),
	Defender = task.zmarking("Third",flag.avoid_stop_ball_circle),
	Assister = task.goSpeciPos(DEFEND_POS(), player.toBallDir, flag.allow_dss + flag.avoid_stop_ball_circle + flag.avoid_their_ballplacement_area),
	Fronter  = task.zback(2,1),
	Center   = task.zback(2,2),
	Goalie   = task.zgoalie(),
	match    = "[L][SM][A][D][FC]"
},

["attacker6"] = {
	Leader = KICKER_TASK(),-- task.defendKick(_,_,_,_,flag.avoid_stop_ball_circle),
	Special  = task.zmarking("First",flag.avoid_stop_ball_circle),
	Middle   = task.zmarking("Second",flag.avoid_stop_ball_circle),
	Defender = task.zmarking("Third",flag.avoid_stop_ball_circle),
	Assister = task.goSpeciPos(DEFEND_POS(), player.toBallDir, flag.allow_dss + flag.avoid_stop_ball_circle + flag.avoid_their_ballplacement_area),
	Fronter  = task.zback(2,1),
	Center   = task.zback(2,2),
	Goalie   = task.zgoalie(),
	match    = "[L][SM][A][D][FC]"
},

["attacker7"] = {
	Leader = KICKER_TASK(),-- task.defendKick(_,_,_,_,flag.avoid_stop_ball_circle),
	Special  = task.zmarking("First",flag.avoid_stop_ball_circle),
	Middle   = task.zmarking("Second",flag.avoid_stop_ball_circle),
	Defender = task.zmarking("Third",flag.avoid_stop_ball_circle),
	Assister = task.goSpeciPos(DEFEND_POS(), player.toBallDir, flag.allow_dss + flag.avoid_stop_ball_circle + flag.avoid_their_ballplacement_area),
	Fronter  = task.zback(2,1),
	Center   = task.zback(2,2),
	Goalie   = task.zgoalie(),
	match    = "[L][SM][A][D][FC]"
},

["norPass"] = {
	Leader = KICKER_TASK(),-- task.advance(_,flag.avoid_stop_ball_circle),
	Special  = task.zmarking("First",flag.avoid_stop_ball_circle),
	Middle   = task.zmarking("Second",flag.avoid_stop_ball_circle),
	Defender = task.zback(2,1),
	Assister = task.zback(2,2),
	Goalie   = task.zgoalie(),
	match    = "[AD][L][SM]"
},

["norDef"] = {
	Leader = KICKER_TASK(),-- task.advance(_,flag.avoid_stop_ball_circle),
	Special  = task.zmarking("Third",flag.avoid_stop_ball_circle),
	Middle   = task.zmarking("Second",flag.avoid_stop_ball_circle),
	Defender = task.zback(2,1),
	Assister = task.zback(2,2),
	Goalie   = task.zgoalie(),
	match    = "[L][S][ADM]"
},

name = "Ref_BackDefV1_8vs8",
applicable ={
	exp = "a",
	a   = true
},
attribute = "defense",
timeout   = 99999
}