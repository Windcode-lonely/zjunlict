local DSS_FLAG = flag.allow_dss + flag.dodge_ball + flag.avoid_half_field + flag.avoid_stop_ball_circle

local DefendPos = {
	CGeoPoint:new_local(- param.pitchLength / 2 + param.penaltyDepth + 200,200),
	CGeoPoint:new_local(- param.pitchLength / 2 + param.penaltyDepth + 200,-200),
	CGeoPoint:new_local(-700,0),
	CGeoPoint:new_local(- param.pitchLength / 2 + param.penaltyDepth + 1000,2000),
	CGeoPoint:new_local(- param.pitchLength / 2 + param.penaltyDepth + 1000,-2000),
	CGeoPoint:new_local(-500,1500),
	CGeoPoint:new_local(-500,-1500),
}

gPlayTable.CreatePlay{

firstState = "Defend",

switch = function()
	if cond.ballMoved() then
		return "exit"
	else
		return "Defend"
	end
end,

["Defend"] = {
	Leader   = task.goCmuRush(DefendPos[1],player.toBallDir,_,DSS_FLAG),
	Special  = task.goCmuRush(DefendPos[2],player.toBallDir,_,DSS_FLAG),
	Assister = task.goCmuRush(DefendPos[3],player.toBallDir,_,DSS_FLAG),
	Middle   = task.goCmuRush(DefendPos[4],player.toBallDir,_,DSS_FLAG),
	Defender = task.goCmuRush(DefendPos[5],player.toBallDir,_,DSS_FLAG),
	Center   = task.goCmuRush(DefendPos[6],player.toBallDir,_,DSS_FLAG),
	Fronter  = task.goCmuRush(DefendPos[7],player.toBallDir,_,DSS_FLAG),
	Goalie   = task.zgoalie(),
	match    = "[CF][MD][LSA]"
},

name = "Ref_KickOffDef_8vs8",
applicable ={
	exp = "a",
	a = true
},
attribute = "attack",
timeout = 99999
}
