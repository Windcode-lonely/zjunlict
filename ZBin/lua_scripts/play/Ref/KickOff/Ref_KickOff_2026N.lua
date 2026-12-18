local Init_Pos = {
	CGeoPoint:new_local(-2500,3200),
	CGeoPoint:new_local(-2500,-3200),
	CGeoPoint:new_local(-4000, 250),  --robot forward 
	CGeoPoint:new_local(-4000, -250),  --robot forward 
	CGeoPoint:new_local(-1800,1700),
	CGeoPoint:new_local(-1800,-1700),
	CGeoPoint:new_local(- param.pitchLength / 2 + param.penaltyDepth + 200, 350),
	CGeoPoint:new_local(- param.pitchLength / 2 + param.penaltyDepth + 200, -350),
	CGeoPoint:new_local(- param.pitchLength / 2 + param.penaltyDepth + 200, 0),
}

local Pass_Pos = {
	CGeoPoint:new_local(2700,250),
	CGeoPoint:new_local(2700,-250),
}

local Run_Pos = {
    CGeoPoint:new_local(3500,2000),
    CGeoPoint:new_local(3500,-2000),
    CGeoPoint:new_local(0,0),
}

local Wait_Pos = {
	CGeoPoint:new_local(-1000,800),     -- Special: wait for chip pass in our half
	CGeoPoint:new_local(-300,3000),  -- Receiver: upper lane wait point
	CGeoPoint:new_local(-300,-3000), -- Breaker: lower lane wait point
}

local BACK_PASS_POS = function()
	return CGeoPoint:new_local(-650,0)
end
local BACK_PASS_POWER = 1800
local CHIP_POWER = 2000

local randFlag = 1
local fixTime = 0

local ATTACK_POS = function()
	return Pass_Pos[randFlag] or Pass_Pos[1]
end

local SPECIAL_WAIT_POS = function()
	return Wait_Pos[1]
end

local TARGET_WAIT_POS = function()
	return SPECIAL_WAIT_POS()
end

local UP_RUN_POS = function()
	return Run_Pos[1]
end

local DOWN_RUN_POS = function()
	return Run_Pos[2]
end

local UP_WAIT_POS = function()
	return Wait_Pos[2]
end

local DOWN_WAIT_POS = function()
	return Wait_Pos[3]
end

local SHOOT_TARGET = function()
	return CGeoPoint:new_local(param.pitchLength / 2, 0)
end

local RECEIVER_TASK = function()
	return task.goCmuRush(BACK_PASS_POS(),player.toBallDir,_,flag.allow_dss)
end

local TARGET_RUNNER_TASK = function()
	return task.goCmuRush(ATTACK_POS(),player.toBallDir,_,flag.allow_dss)
end

local UP_RUNNER_TASK = function()
	return task.goCmuRush(UP_RUN_POS(),player.toBallDir,_,flag.allow_dss)
end

local DOWN_RUNNER_TASK = function()
	return task.goCmuRush(DOWN_RUN_POS(),player.toBallDir,_,flag.allow_dss)
end

local UP_WAIT_TASK = function()
	return task.goCmuRush(UP_WAIT_POS(),player.toBallDir,_,flag.allow_dss)
end

local DOWN_WAIT_TASK = function()
	return task.goCmuRush(DOWN_WAIT_POS(),player.toBallDir,_,flag.allow_dss)
end

local TARGET_WAIT_TASK = function()
	return task.goCmuRush(TARGET_WAIT_POS(),player.toBallDir,_,flag.allow_dss)
end

local DSS_FLAG = flag.allow_dss + flag.dodge_ball + flag.avoid_stop_ball_circle

local SHOOT_POS = function()
    return messinew:getKickOffPos()
end

gPlayTable.CreatePlay{
firstState = "initial",

["initial"] = {
	switch = function ()
		math.randomseed(os.time())
        randFlag = math.random(1,2)
		return "Start"
	end,
	Leader   = task.goSpeciPos(CGeoPoint:new_local(-200, -200), _, DSS_FLAG),
	Assister = RECEIVER_TASK,
	Special  = TARGET_WAIT_TASK,
	Center   = task.goCmuRush(Init_Pos[3],player.toBallDir,_,DSS_FLAG),
	Fronter  = task.goCmuRush(Init_Pos[4],player.toBallDir,_,DSS_FLAG),
	Middle   = task.goCmuRush(Init_Pos[5],player.toBallDir,_,DSS_FLAG),
	Defender = task.goCmuRush(Init_Pos[6],player.toBallDir,_,DSS_FLAG),
	Receiver = UP_WAIT_TASK,
	Breaker  = DOWN_WAIT_TASK,
	Tier     = task.goCmuRush(Init_Pos[9],player.toBallDir,_,DSS_FLAG),
	Goalie   = task.zgoalie(),
	match    = "{LATCFMDSRB}"
},

["Start"] = {
	switch = function ()
		if cond.isNormalStart() then
			return "PreparePass"
		end
		if cond.ballMoved() and not cond.isGameStop() then
			return "exit"
		end
	end,
	Leader   = task.staticGetBall(BACK_PASS_POS, false, flag.free_kick + flag.allow_dss + flag.our_ball_placement),
	Assister = RECEIVER_TASK,
	Special  = TARGET_WAIT_TASK,
	Center   = task.goCmuRush(Init_Pos[3],player.toBallDir,_,DSS_FLAG),
	Fronter  = task.goCmuRush(Init_Pos[4],player.toBallDir,_,DSS_FLAG),
	Middle   = task.goCmuRush(Init_Pos[5],player.toBallDir,_,DSS_FLAG),
	Defender = task.goCmuRush(Init_Pos[6],player.toBallDir,_,DSS_FLAG),
	Receiver = UP_WAIT_TASK,
	Breaker  = DOWN_WAIT_TASK,
	Tier     = task.goCmuRush(Init_Pos[9],player.toBallDir,_,DSS_FLAG),
	Goalie   = task.zgoalie(),
	match    = "{LATCFMDSRB}"
},

["Getdir"] = {
	switch = function ()
		return "PreparePass"
	end,
	Leader   = task.staticGetBall(BACK_PASS_POS, false, flag.free_kick + flag.allow_dss + flag.our_ball_placement),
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
	match    = "{LATCFMDSRB}"
},

["PreparePass"] = {
	switch = function ()
		if player.toTargetDist("Leader") < 200 and player.toTargetDist("Assister") < 250 or bufcnt(true, 3*param.frameRate) then
			return "Pass"
		end
	end,
	Leader   = task.staticGetBall(BACK_PASS_POS, false, flag.free_kick + flag.allow_dss + flag.our_ball_placement),
	Assister = RECEIVER_TASK,
	Special  = TARGET_WAIT_TASK,
	Center   = task.continue(),
	Fronter  = task.continue(),
	Middle   = task.continue(),
	Defender = task.continue(),
	Receiver = UP_WAIT_TASK,
	Breaker  = DOWN_WAIT_TASK,
	Tier     = task.continue(),
	Goalie   = task.zgoalie(),
	match    = "{LATCFMDSRB}"
},

["avoid"] = {
	switch = function ()
		if player.toTargetDist("Leader") < 200 then
			return "PreparePass"
		end
	end,
	Leader   = task.goCmuRush(CGeoPoint:new_local(-300, 0),player.toBallDir,_,flag.free_kick),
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
	match    = "{LATCFMDSRB}"
},

["PrepareDirect"] = {
    SHOOT_POS = messinew:getKickOffPos(),
    debugEngine:gui_debug_msg(CGeoPoint:new_local(0,500), player.toPointDir(SHOOT_POS(), "Leader")),
	switch = function ()
        debugEngine:gui_debug_msg(CGeoPoint:new_local(0,500), player.toPointDir(SHOOT_POS(), "Leader"))
		if player.toTargetDist("Leader") < 250 and player.toPointDir(SHOOT_POS(), "Leader") < 0.15 then
			return "DirectShoot"
		end
	end,
	Leader   = task.staticGetBall(SHOOT_POS, false, flag.free_kick + flag.allow_dss + flag.our_ball_placement),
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
	match    = "{LATCFMDSRB}"
},

["DirectShoot"] = {
    debugEngine:gui_debug_msg(CGeoPoint:new_local(0,500), player.toPointDir(SHOOT_POS(), "Leader")),
    switch = function ()
        debugEngine:gui_debug_msg(CGeoPoint:new_local(0,500), player.toPointDir(SHOOT_POS(), "Leader"))
		if player.kickBall("Leader") or (cond.ballMoved() and not cond.isGameStop()) then
			return "exit"
		end
	end,
	Leader   = task.zget(SHOOT_POS,_,5500,flag.kick + flag.force_kick),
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
	match    = "{LATCFMDSRB}"
},

["Pass"] = {
	switch = function ()
		if player.kickBall("Leader") or (cond.ballMoved() and not cond.isGameStop()) then
			return "SecondPass"
		end
	end,
	Leader   = task.zfreekick(BACK_PASS_POS,BACK_PASS_POWER,_,flag.kick),
	Assister = RECEIVER_TASK,
	Special  = TARGET_RUNNER_TASK,
	Center   = task.continue(),
	Fronter  = task.continue(),
	Middle   = task.continue(),
	Defender = task.continue(),
	Receiver = UP_WAIT_TASK,
	Breaker  = DOWN_WAIT_TASK,
	Tier     = task.continue(),
	Goalie   = task.zgoalie(),
	match    = "{LATCFMDSRB}"
},

["SecondPass"] = {
	switch = function ()
		if player.kickBall("Assister") then
			fixTime = 3*param.frameRate
			return "Fix"
		end
		if bufcnt(true, 200) then
			return "exit"
		end
	end,
	Leader   = task.goCmuRush(Run_Pos[3],player.toBallDir,_,flag.allow_dss),
	Assister = task.zget(ATTACK_POS,_,cp.toTarget(ATTACK_POS, 0.85),flag.kick+flag.chip),
	Special  = TARGET_RUNNER_TASK,
	Center   = task.zback(3,3),
	Fronter  = task.zback(3,2),
	Middle   = task.continue(),
	Defender = task.continue(),
	Receiver = UP_RUNNER_TASK,
	Breaker  = DOWN_RUNNER_TASK,
	Tier     = task.zback(3,1),
	Goalie   = task.zgoalie(),
	match    = "{LATCFMDSRB}"
},

["Fix"] = {
	switch = function ()
		if player.kickBall("Special") or bufcnt(true, fixTime) or player.toTargetDist("Receiver") < 250 or player.toTargetDist("Breaker") < 250 or ball.posX() > 2000 then
			return "exit"
		end
	end,
	Leader   = task.goCmuRush(Run_Pos[3],player.toBallDir,_,flag.allow_dss),
	Assister = task.goCmuRush(BACK_PASS_POS(),player.toBallDir,_,flag.allow_dss),
	Special  = task.zget(SHOOT_TARGET,_,5500,flag.kick+flag.force_kick),
	Center   = task.zback(3,3),
	Fronter  = task.zback(3,2),
	Middle   = task.zmarking("Zero",_,getAttackerNum(0)),
	Defender = task.zmarking("First",_,getAttackerNum(1)),
	Receiver = UP_RUNNER_TASK,
	Breaker  = DOWN_RUNNER_TASK,
	Tier     = task.zback(3,1),
	Goalie   = task.zgoalie(),
	match    = "{LATCFMDSRB}"
},

name = "Ref_KickOff_2026N",
applicable ={
	exp = "a",
	a = true
},
attribute = "attack",
timeout = 99999
}
