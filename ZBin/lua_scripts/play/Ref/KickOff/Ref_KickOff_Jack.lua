local Init_Pos = {
	CGeoPoint:new_local(-2500,3200),
	CGeoPoint:new_local(-2500,-3200),
	CGeoPoint:new_local(-150,800),  --robot forward 
	CGeoPoint:new_local(-150,-800),  --robot forward 
	CGeoPoint:new_local(-1800,1700),
	CGeoPoint:new_local(-1800,-1700),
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

local second_pass_factor = 0.85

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
	return randFlag == 1 and task.zget(Run_Pos[3],_,cp.toTarget(Run_Pos[3], second_pass_factor),flag.kick+flag.chip) or task.zdrag(pos.getOtherPos(5))
end

local SPECIAL_TASK = function()
	return randFlag == 2 and task.zget(Run_Pos[3],_,cp.toTarget(Run_Pos[3], second_pass_factor),flag.kick+flag.chip) or task.zdrag(pos.getOtherPos(5))
end

local MARKING_TASK = function(i)
	return function ()
		if i == 1 then
			return task.zmarking(0)
		elseif i == 2 then
			return task.zmarking(1)
		end
	end
end

local SHOOT_POS = function()
    return messinew:getKickOffPos()
end

local directShoot = function()
	local direct = function()
		return messinew:kickOffDirect()	
	end
	return direct
end

local upFlag = function(rand)
	if(rand == 1) then
		return -1
	else
		return 1
	end
end
gPlayTable.CreatePlay{
firstState = "initial",

["initial"] = {
	switch = function ()
		math.randomseed(os.time())
        randFlag = 1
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
	match    = "{LASRBTCFMD}"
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
	Leader   = task.staticGetBall(SHOOT_POS, false, flag.free_kick + flag.allow_dss + flag.our_ball_placement),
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
	match    = "{LASRBTCFMD}"
},

["Getdir"] = {
	switch = function ()
        if directShoot()() then
            return "PrepareDirect"
        else 
            return "avoid"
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
	match    = "{LASRBTCFMD}"
},

["PreparePass"] = {
	switch = function ()
		if player.toTargetDist("Leader") < 200 and player.toPointDist("Leader", CGeoPoint:new_local(200, 0)) < 200 or bufcnt(true, 3*param.frameRate) then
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
	match    = "{LASRBTCFMD}"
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
	match    = "{LASRBTCFMD}"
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
	match    = "{LASRBTCFMD}"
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
	match    = "{LASRBTCFMD}"
},

["Pass"] = {
	switch = function ()
		if player.kickBall("Leader") or (cond.ballMoved() and not cond.isGameStop()) then
			return "SecondPass"
		end
	end,
	Leader   = task.zfreekick(KICKOFF_POS,kp.toTarget(KICKOFF_POS, 0.8),_,flag.kick),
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
	match    = "{LASRBTCFMD}"
},

["SecondPass"] = {
	switch = function ()
		if player.kickBall("Assister") or player.kickBall("Special") then
			fixTime = cp.toTargetTime(PASS_POS) * 0.3
			return "Fix"
		end
		if bufcnt(true, 200) then
			return "exit"
		end
	end,
	Leader   = task.goCmuRush(Run_Pos[3],player.toBallDir,_,flag.allow_dss),
	Assister = ASSISTER_TASK,
	Special  = SPECIAL_TASK,
	Center   = task.goCmuRush(Run_Pos[1],player.toBallDir,_,flag.allow_dss),
	Fronter  = task.goCmuRush(Run_Pos[2],player.toBallDir,_,flag.allow_dss),
	Middle   = task.continue(),
	Defender = task.continue(),
	Receiver = task.zback(3,3),
	Breaker  = task.zback(3,2),
	Tier     = task.zback(3,1),
	Goalie   = task.zgoalie(),
	match    = "{LASRBTCFMD}"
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
	Middle   = task.zmarking("Zero",_,getAttackerNum(0)),
	Defender = task.zmarking("First",_,getAttackerNum(1)),
	Receiver = task.zback(3,3),
	Breaker  = task.zback(3,2),
	Tier     = task.zback(3,1),
	Goalie   = task.zgoalie(),
	match    = "{LASRBTCFMD}"
},

name = "Ref_KickOff_Jack",
applicable ={
	exp = "a",
	a = true
},
attribute = "attack",
timeout = 99999
}
