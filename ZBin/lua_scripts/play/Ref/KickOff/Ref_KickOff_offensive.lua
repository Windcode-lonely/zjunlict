local Init_Pos = {
	CGeoPoint:new_local(-3000,2000),
	CGeoPoint:new_local(-3000,-2000),
	CGeoPoint:new_local(-150,800),  --robot forward 
	CGeoPoint:new_local(-150,-800),  --robot forward 
	CGeoPoint:new_local(-1500,500),
	CGeoPoint:new_local(-1500,-500),
	CGeoPoint:new_local(- param.pitchLength / 2 + param.penaltyDepth + 200, 350),
	CGeoPoint:new_local(- param.pitchLength / 2 + param.penaltyDepth + 200, -350),
	CGeoPoint:new_local(- param.pitchLength / 2 + param.penaltyDepth + 200, 0),
}

local Pass_Pos = {
	CGeoPoint:new_local(3500,-2000),
	CGeoPoint:new_local(3500,2000),
}

local Run_Pos = {
    CGeoPoint:new_local(3300,800),
    CGeoPoint:new_local(3300,-800),
    CGeoPoint:new_local(3300,0),
}

local DSS_FLAG = flag.allow_dss + flag.dodge_ball + flag.avoid_stop_ball_circle

local randFlag = 0
local fixTime = 0

local PASS_POS = function()
    return Pass_Pos[randFlag]
end

local KICKOFF_POS = function()
    return Init_Pos[randFlag]
end

local ASSISTER_TASK = function()
	return randFlag == 1 and task.zget(Run_Pos[3],_,cp.toTarget(Run_Pos[3], 0.65),flag.kick+flag.chip) or task.zdrag(pos.getOtherPos(5))
end

local SPECIAL_TASK = function()
	return randFlag == 2 and task.zget(Run_Pos[3],_,cp.toTarget(Run_Pos[3], 0.65),flag.kick+flag.chip) or task.zdrag(pos.getOtherPos(5))
end

gPlayTable.CreatePlay{
firstState = "initial",

["initial"] = {
	switch = function ()
		math.randomseed(os.time())
        randFlag = math.random(2)
		return "Start"
	end,
	Leader   = task.goSpeciPos(CGeoPoint:new_local(-200, -200), _, DSS_FLAG),
	Assister = task.goCmuRush(Init_Pos[1],player.toBallDir,_,DSS_FLAG),
	Special  = task.goCmuRush(Init_Pos[2],player.toBallDir,_,DSS_FLAG),
	Center   = task.goCmuRush(Init_Pos[3],player.toBallDir,_,DSS_FLAG),
	Fronter  = task.goCmuRush(Init_Pos[4],player.toBallDir,_,DSS_FLAG),
	Middle   = task.goCmuRush(Init_Pos[5],player.toBallDir,_,DSS_FLAG),
	Defender = task.goCmuRush(Init_Pos[6],player.toBallDir,_,DSS_FLAG),
	Receiver = task.goCmuRush(Init_Pos[7],player.toBallDir,_,DSS_FLAG),
	Breaker  = task.goCmuRush(Init_Pos[8],player.toBallDir,_,DSS_FLAG),
	Tier     = task.goCmuRush(Init_Pos[9],player.toBallDir,_,DSS_FLAG),
	Goalie   = task.zgoalie(),
	match    = "{LASCFMDRBT}"
},

["Start"] = {
	switch = function ()
		if cond.isNormalStart() then
			return "Getdir"
		end
		if cond.ballMoved() and not cond.isGameStop() then
			return "exit"
		end
	end,
	Leader   = task.staticGetBall(KICKOFF_POS, false, flag.free_kick + flag.allow_dss + flag.our_ball_placement),
	Assister = task.goCmuRush(Init_Pos[1],player.toBallDir,_,DSS_FLAG),
	Special  = task.goCmuRush(Init_Pos[2],player.toBallDir,_,DSS_FLAG),
	Center   = task.goCmuRush(Init_Pos[3],player.toBallDir,_,DSS_FLAG),
	Fronter  = task.goCmuRush(Init_Pos[4],player.toBallDir,_,DSS_FLAG),
	Middle   = task.goCmuRush(Init_Pos[5],player.toBallDir,_,DSS_FLAG),
	Defender = task.goCmuRush(Init_Pos[6],player.toBallDir,_,DSS_FLAG),
	Receiver = task.goCmuRush(Init_Pos[7],player.toBallDir,_,DSS_FLAG),
	Breaker  = task.goCmuRush(Init_Pos[8],player.toBallDir,_,DSS_FLAG),
	Tier     = task.goCmuRush(Init_Pos[9],player.toBallDir,_,DSS_FLAG),
	Goalie   = task.zgoalie(),
	match    = "{LASCFMDRBT}"
},

["Getdir"] = {
	switch = function ()
		if bufcnt(player.toTargetDist("Leader") < 200 and player.toTargetDist("Center") < 200, 10, 200) then
			return "Pass"
		end
	end,
	Leader   = task.staticGetBall(KICKOFF_POS, false, flag.free_kick + flag.allow_dss + flag.our_ball_placement),
	Assister = task.continue(),
	Special  = task.continue(),
	Center   = task.continue(),
	Fronter  = task.continue(),
	Middle   = task.continue(),
	Defender = task.continue(),
	Receiver = task.continue(),
	Breaker  = task.continue(),
	Tier     = task.continue(),
	Goalie   = task.zgoalie(),
	match    = "{LASCFMDRBT}"
},

["Pass"] = {
	switch = function ()
		if player.kickBall("Leader") or (cond.ballMoved() and not cond.isGameStop()) then
			return "SecondPass"
		end
	end,
	Leader   = task.zfreekick(KICKOFF_POS,3000,_,flag.kick),
	Assister = task.continue(),
	Special  = task.continue(),
	Center   = task.continue(),
	Fronter  = task.continue(),
	Middle   = task.continue(),
	Defender = task.continue(),
	Receiver = task.continue(),
	Breaker  = task.continue(),
	Tier     = task.continue(),
	Goalie   = task.zgoalie(),
	match    = "{LASCFMDRBT}"
},

["SecondPass"] = {
	switch = function ()
		if player.kickBall("Assister") or player.kickBall("Special") then
			fixTime = cp.toTargetTime(PASS_POS) * 0.5
			return "Fix"
		end
		if bufcnt(true, 350) then
			return "exit"
		end
	end,
	Leader   = task.goCmuRush(Run_Pos[3],player.toBallDir,_,flag.allow_dss),
	Assister = ASSISTER_TASK,
	Special  = SPECIAL_TASK,
	Center   = task.goCmuRush(Run_Pos[1],player.toBallDir,_,flag.allow_dss),
	Fronter  = task.goCmuRush(Run_Pos[2],player.toBallDir,_,flag.allow_dss),
	Middle   = task.zdrag(pos.getOtherPos(2)),
	Defender = task.zdrag(pos.getOtherPos(1)),
	Receiver = task.zback(3,3),
	Breaker  = task.zback(3,2),
	Tier     = task.zback(3,1),
	Goalie   = task.zgoalie(),
	match    = "{LASCFMD}"
},

["Fix"] = {
	switch = function ()
		if bufcnt(true, fixTime) then
			return "exit"
		end
	end,
	Leader   = task.goCmuRush(Run_Pos[3],player.toBallDir,_,flag.allow_dss),
	Assister = ASSISTER_TASK,
	Special  = SPECIAL_TASK,
	Center   = task.goCmuRush(Run_Pos[1],player.toBallDir,_,flag.allow_dss),
	Fronter  = task.goCmuRush(Run_Pos[2],player.toBallDir,_,flag.allow_dss),
	Middle   = task.zdrag(pos.getOtherPos(2)),
	Defender = task.zdrag(pos.getOtherPos(1)),
	Receiver = task.zback(3,3),
	Breaker  = task.zback(3,2),
	Tier     = task.zback(3,1),
	Goalie   = task.zgoalie(),
	match    = "{LASCFMD}"
},

name = "Ref_KickOff_offensive",
applicable ={
	exp = "a",
	a = true
},
attribute = "attack",
timeout = 99999
}
