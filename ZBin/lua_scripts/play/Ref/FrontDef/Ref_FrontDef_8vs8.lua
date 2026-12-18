--角球防守，增加norPass的状态，保证norPass的时候盯防first的优先级最高
local COR_DEF_POS1 = CGeoPoint:new_local(-1000,-1500)
local COR_DEF_POS2 = CGeoPoint:new_local(-1000,1500)
local COR_DEF_POS3 = ball.refAntiYPos(CGeoPoint:new_local(-700,-200))
local DSS_FLAG = flag.allow_dss + flag.avoid_stop_ball_circle
gPlayTable.CreatePlay{

firstState = "beginning",

switch = function()
	if gCurrentState == "beginning" and 
		defenceSquence:attackerAmount() <= 8 and defenceSquence:attackerAmount() > 0 then
		return "attacker"..defenceSquence:attackerAmount()
	elseif cond.ballMoved() then
		return "exit"
	else
		-- if enemy.situChanged() and 
		if defenceSquence:attackerAmount() <= 8 and defenceSquence:attackerAmount() > 0 then
			return "attacker"..defenceSquence:attackerAmount()
		end
	end
end,

["beginning"] = {
	Leader   = task.defendKick(_,_,_,_, DSS_FLAG),
	Special  = task.zmarking("First", DSS_FLAG),
	Center   = task.zmarking("Second",DSS_FLAG),
	Middle   = task.goSpeciPos(COR_DEF_POS1, player.toBallDir, DSS_FLAG),
	Defender = task.zback(3,1),
	Assister = task.zback(3,2),
	Fronter  = task.zback(3,3),
	Goalie   = task.zgoalie(),
	match    = "[L][DAF][SC][M]"
},

["attacker1"] = {
	Leader   = task.defendKick(_,_,_,_, DSS_FLAG),
	Special  = task.zmarking("First", DSS_FLAG),
	Middle   = task.zmarking("Second", DSS_FLAG),
	Defender = task.zback(4,1),
	Assister = task.zback(4,2),
	Fronter  = task.zback(4,3),
	Center   = task.zback(4,4),
	Goalie   = task.zgoalie(),
	match    = "[L][S][M][DAFC]"
},

["attacker2"] = {
	Leader   = task.defendKick(_,_,_,_, DSS_FLAG),
	Special  = task.zmarking("First", DSS_FLAG),
	Middle   = task.zmarking("Second", DSS_FLAG),
	Center   = task.zmarking("Third", DSS_FLAG),
	Defender = task.zback(3,1),
	Assister = task.zback(3,2),
	Fronter  = task.zback(3,3),
	Goalie   = task.zgoalie(),
	match    = "[L][S][M][C][DAF]"
},

["attacker3"] = {
	Leader   = task.defendKick(_,_,_,_, DSS_FLAG),
	Special  = task.zmarking("First", DSS_FLAG),
	Middle   = task.zmarking("Second", DSS_FLAG),
	Center   = task.zmarking("Third", DSS_FLAG),
	Fronter  = task.zmarking("Fourth", DSS_FLAG),
	Defender = task.zback(2,1),
	Assister = task.zback(2,2),
	Goalie   = task.zgoalie(),
	match    = "[L][S][M][C][F][AD]"
},

["attacker4"] = {
	Leader   = task.defendKick(_,_,_,_, DSS_FLAG),
	Special  = task.zmarking("First", DSS_FLAG),
	Middle   = task.zmarking("Second", DSS_FLAG),
	Center   = task.zmarking("Third", DSS_FLAG),
	Fronter  = task.zmarking("Fourth", DSS_FLAG),
	Defender = task.zback(2,1),
	Assister = task.zback(2,2),
	Goalie   = task.zgoalie(),
	match    = "[L][S][M][C][F][AD]"
},

["attacker5"] = {
	Leader   = task.defendKick(_,_,_,_, DSS_FLAG),
	Special  = task.zmarking("First", DSS_FLAG),
	Middle   = task.zmarking("Second", DSS_FLAG),
	Center   = task.zmarking("Third", DSS_FLAG),
	Fronter  = task.zmarking("Fourth", DSS_FLAG),
	Defender = task.zback(2,1),
	Assister = task.zback(2,2),
	Goalie   = task.zgoalie(),
	match    = "[L][S][M][C][F][AD]"
},

["attacker6"] = {
	Leader   = task.defendKick(_,_,_,_, DSS_FLAG),
	Special  = task.zmarking("First", DSS_FLAG),
	Middle   = task.zmarking("Second", DSS_FLAG),
	Center   = task.zmarking("Third", DSS_FLAG),
	Fronter  = task.zmarking("Fourth", DSS_FLAG),
	Assister = task.zmarking("Fifth", DSS_FLAG),
	Defender = task.zback(1,1),
	Goalie   = task.zgoalie(),
	match    = "[L][S][M][C][F][A][D]"
},

["attacker7"] = {
	Leader   = task.defendKick(_,_,_,_, DSS_FLAG),
	Special  = task.zmarking("First", DSS_FLAG),
	Middle   = task.zmarking("Second", DSS_FLAG),
	Center   = task.zmarking("Third", DSS_FLAG),
	Fronter  = task.zmarking("Fourth", DSS_FLAG),
	Assister = task.zmarking("Fifth", DSS_FLAG),
	Defender = task.zback(1,1),
	Goalie   = task.zgoalie(),
	match    = "[L][S][M][C][F][A][D]"
},

["marking"] = {
	Leader   = task.defendKick(_,_,_,_, DSS_FLAG),
	Special  = task.zmarking("First", DSS_FLAG),
	Middle   = task.zmarking("Second", DSS_FLAG),
	Defender = task.zback(2,1),
	Assister = task.zback(2,2),
	Goalie   = task.zgoalie(),
	match    = "[L][S][M][AD]"
},

["norPass"] = {
	Leader   = task.defendKick(_,_,_,_, DSS_FLAG),
	Special  = task.zmarking("First", DSS_FLAG),
	Middle   = task.zmarking("Second", DSS_FLAG),
	Defender = task.zback(2,1),
	Assister = task.zback(2,2),
	Goalie   = task.zgoalie(),
	match    = "[L][S][M][AD]"
},

["norDef"] = {
	Leader   = task.defendKick(_,_,_,_, DSS_FLAG),
	Special  = task.zmarking("First", DSS_FLAG),
	Middle   = task.zmarking("Second", DSS_FLAG),
	Defender = task.zback(2,1),
	Assister = task.zback(2,2),
	Goalie   = task.zgoalie(),
	match    = "[L][S][M][AD]"
},

name = "Ref_FrontDef_8vs8",
applicable ={
	exp = "a",
	a   = true
},
attribute = "defense",
timeout   = 99999
}