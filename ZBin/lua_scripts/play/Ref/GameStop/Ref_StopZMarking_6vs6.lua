local DSS_FLAG = flag.dodge_ball+flag.allow_dss+flag.free_kick
local STOP_POS1 = pos.LEADER_STOP_POS
local SIDE_POS, MIDDLE_POS, INTER_POS = pos.refStopAroundBall()
local LEADER_TASK = function ()
	if ball.posX() < 0 then
		return task.goCmuRush(STOP_POS1, player.toBallDir, _, DSS_FLAG)
	else
		return task.zmarking("Third", flag.avoid_stop_ball_circle+flag.free_kick)
	end
end

local techChallengeSwith = CGetSettings("Messi/SkillChallenge2023", "Bool")

gPlayTable.CreatePlay{

firstState = techChallengeSwith and "TechChallenge" or "attacker0",

switch = function()	
	if techChallengeSwith then
		if cond.isGameOn() then
			return "finish"
		else
			return "TechChallenge"
		end
	end
	local attackerAmount = defenceSquence:attackerAmount()
	if attackerAmount < 0 then
		attackerAmount = 0
	elseif attackerAmount > 3 then
		attackerAmount = 3
	end
	if cond.isGameOn() then
		return "finish"
	else
		return "attacker"..attackerAmount
	end
end,

["attacker0"] = {
	Leader   = task.goCmuRush(INTER_POS, player.toBallDir, _, DSS_FLAG),
	Special  = task.goPassPos("Leader", DSS_FLAG),
	Middle   = task.goCmuRush(SIDE_POS, player.toBallDir, _, DSS_FLAG),
	Defender = task.zback(2,1),
	Assister = task.zback(2,2),
	Goalie   = task.zgoalie(_,_,flag.dodge_ball),
	match    = "(DA)[LSM]"
},

["attacker1"] = {
	Leader   = task.goCmuRush(INTER_POS, player.toBallDir, _, DSS_FLAG),
	Special  = task.goPassPos("Leader", DSS_FLAG),
	Middle   = task.zmarking("First", flag.avoid_stop_ball_circle+flag.free_kick),
	Defender = task.zback(2,1),
	Assister = task.zback(2,2),
	Goalie   = task.zgoalie(_,_,flag.dodge_ball),
	match    = "(DA)[M][LS]"
},

["attacker2"] = {
	Leader   = task.goCmuRush(INTER_POS, player.toBallDir, _, DSS_FLAG),
	Special  = task.zmarking("Second", flag.avoid_stop_ball_circle+flag.free_kick),
	Middle   = task.zmarking("First", flag.avoid_stop_ball_circle+flag.free_kick),
	Defender = task.zback(2,1),
	Assister = task.zback(2,2),
	Goalie   = task.zgoalie(_,_,flag.dodge_ball),
	match    = "(DA)[MS][L]"
},

["attacker3"] = {
	Leader   = task.zmarking("Third", flag.avoid_stop_ball_circle+flag.free_kick),
	Special  = task.zmarking("Second", flag.avoid_stop_ball_circle+flag.free_kick),
	Middle   = task.zmarking("First", flag.avoid_stop_ball_circle+flag.free_kick),
	Defender = task.zback(2,1),
	Assister = task.zback(2,2),
	Goalie   = task.zgoalie(_,_,flag.dodge_ball),
	match    = "(DA)[MS][L]"
},

["TechChallenge"] = {
	Leader  = task.goCmuRush(INTER_POS, player.toBallDir, _, DSS_FLAG),
	Special = task.goCmuRush(SIDE_POS, player.toBallDir, _, DSS_FLAG),
	Middle  = task.goCmuRush(MIDDLE_POS, player.toBallDir, _, DSS_FLAG),
	match   = "[LSM]"
},

name = "Ref_StopZMarking_6vs6",
applicable ={
	exp = "a",
	a   = true
},
attribute = "defense",
timeout   = 99999
}