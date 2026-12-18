local DSS_FLAG = flag.allow_dss + flag.dodge_ball + flag.free_kick
local AFTER_KICK_FLAG = flag.allow_dss + flag.dodge_ball
local pass_pos = messi:freeKickPos()
local fake_pos = CGeoPoint:new_local(0,0)
local pick_pos = CGeoPoint:new_local(0,0)
local roll_pos = CGeoPoint:new_local(0,0)
local support_pos = CGeoPoint:new_local(-param.pitchLength / 6, 0)
local target_pos = CGeoPoint:new_local(0,0)
local option_pos = CGeoPoint:new_local(0,0)
local strategy = 0
local leftFlag  = 1
local kickPower = 0
local TO_TARGET_CNT = 0
local CHIP_CNT      = 0
local HOLDING_CNT   = 0
local FIX_CNT       = 0
local BUFFER_TIME   = 20
local BACK_KICK   = false
local MIDDLE_KICK = false
local CAN_DIRECT_SHOOT = false
local RUN_FLAG = false
local STOP_BALL_PLACE = true
local BP_FINISH = false

local PASS_POS = function ()
	return pass_pos
end
local FAKE_POS = function ()
	return fake_pos
end
local PICK_POS = function (num)
    return function()
        if pick_pos:y() > 0 then
            return pick_pos + CVector:new_local(- 100 * num, 100 * num)
        else
            return pick_pos + CVector:new_local(- 100 * num, - 100 * num)
        end
    end
end
local ROLL_POS = function ()
    return roll_pos
end
local TARGET_POS = function ()
    if type(target_pos) == "function" then
        return target_pos()
    else
        return target_pos
    end
end
local lineUpPos = function (num)
    return CGeoPoint:new_local(param.pitchLength / 2 - param.penaltyDepth - 400 * num, 0)
end

local POWER = function ()
    return kickPower
end

local initVariable = function()
	pass_pos = messi:freeKickPos()
	ball_pos = ball.refPos()
	if ball_pos:y() > 0 then
		leftFlag = -1
	else
		leftFlag = 1
	end
    pick_pos = CGeoPoint:new_local(param.pitchLength / 2 - param.penaltyDepth, leftFlag * param.penaltyWidth / 2)
    roll_pos = CGeoPoint:new_local(param.pitchLength / 2 - param.penaltyDepth - 100, leftFlag * (param.penaltyWidth / 2 + 200))
    fake_pos = CGeoPoint:new_local(param.pitchLength / 2 - param.penaltyDepth - 300, -leftFlag * (param.penaltyWidth / 2 + 200))
    option_pos = pos.getReceivePos()
	BACK_KICK     = false
	MIDDLE_KICK   = false
	CAN_DIRECT_SHOOT = false
    RUN_FLAG = false
    TO_TARGET_CNT = 0
	CHIP_CNT      = 0
	FIX_CNT       = 0
	HOLDING_CNT   = 0
	if ball_pos:x() < -param.pitchLength / 6 then
		BACK_KICK = true
	elseif ball_pos:x() < param.pitchLength / 3 then
		MIDDLE_KICK = true
	end
end

local computeTime = function()
    BUFFER_TIME = BACK_KICK and 10 or MIDDLE_KICK and 20 or 30
    TO_TARGET_CNT = BACK_KICK and player.toTargetTime(TARGET_POS, "Receiver") + BUFFER_TIME or player.toTargetTime(TARGET_POS, "Defender") + BUFFER_TIME
    CHIP_CNT = cp.toTargetTime(TARGET_POS)
    CHIP_CNT = BACK_KICK and CHIP_CNT * 0.75 or CHIP_CNT * 0.65
    if CAN_DIRECT_SHOOT then
        return "DirectKick"
    elseif TO_TARGET_CNT > CHIP_CNT then
        HOLDING_CNT = TO_TARGET_CNT - CHIP_CNT
    end
    if HOLDING_CNT < 60 then
        HOLDING_CNT = 60
    end
    if vision:getValidNum() <=2 then
        HOLDING_CNT = 0
    end
end

local chooseTarget = function()
    if strategy == 0 then --first time, randomly choose
        math.randomseed(os.time())
        strategy = math.random(1, 3)
    else --change strategy
        strategy = strategy + 1
        if strategy > 3 then
            strategy = 1
        end
        initVariable()
    end
    if strategy == 1 then
        target_pos = roll_pos
    elseif strategy == 2 then
        -- target_pos = option_pos
        target_pos = pass_pos
    else
        target_pos = pass_pos
    end
    kickPower = cp.toTarget(target_pos, 0.9)
end

local checkTarget = function()
    if vision:getValidNum() <=2 then
        return true
    end
    if bufcnt(true, 1000) then
        debugEngine:gui_debug_msg(CGeoPoint:new_local(2000,1000), "FORCE_KICK")
        return true
    end
    if enemy.distToPoint(target_pos) < 300 then
        debugEngine:gui_debug_msg(CGeoPoint:new_local(2000,1000), "ENEMY_NEAR")
        chooseTarget()
        return false
    end
    if TARGET_POS():y() < 0 then
        debugEngine:gui_debug_msg(CGeoPoint:new_local(2000,1000), "BACK_KICK")
        chooseTarget()
        return false
    end
    TO_TARGET_CNT = BACK_KICK and player.toTargetTime(TARGET_POS, "Receiver") + BUFFER_TIME or player.toTargetTime(TARGET_POS, "Defender") + BUFFER_TIME
    if TO_TARGET_CNT - CHIP_CNT < 15 then
        return true
    else
        return false
    end
end

local getFlag = function()
    if target_pos:dist(ball.pos()) < 2000 then
        return flag.kick
    else
        return flag.kick + flag.chip
    end
end

local KICKER_TASK = function()
	return function()
		if cond.ballPlaceFinish() then
			BP_FINISH = true
        else
            BP_FINISH = false
		end
		-- if cond.ballPlaceUnfinish() then
		-- 	BP_FINISH = false
		-- end
		if cond.ourBallPlace() and not (STOP_BALL_PLACE and BP_FINISH) then
			debugEngine:gui_debug_msg(ball.pos()+CVector:new_local(30,30),"Fetch " .. (BP_FINISH and "T" or "F"),3)
			return task.fetchBall(ball.placementPos,_,true)
		end

		if cond.theirBallPlace() and not (STOP_BALL_PLACE and BP_FINISH) then 
			-- return task.staticGetBall(pos, _, flag.free_kick + flag.allow_dss)
            return task.goCmuRush(pos.LEADER_STOP_POS, player.toBallDir, _, flag.dodge_ball+flag.allow_dss)
			-- return task.goCmuRush(CGeoPoint:new_local(-400, -400), player.toBallDir, _, DSS_FLAG)
		end

		debugEngine:gui_debug_msg(ball.pos()+CVector:new_local(30,30),"Static " .. (BP_FINISH and "T" or "F"),4)
		return task.goCmuRush(pos.LEADER_STOP_POS, player.toBallDir, _, flag.dodge_ball+flag.allow_dss)
	end
end

local RECEIVER_TASK = function()
    return (BACK_KICK or vision:getValidNum() <= 2) and task.goCmuRush(TARGET_POS, player.toBallDir, _, DSS_FLAG) or task.zsupport()
end

local LEFTBACK_TASK = function ()
	return BACK_KICK and task.zback(2,1) or task.zdrag(lineUpPos(3))
end

local RIGHTBACK_TASK = function ()
	return BACK_KICK and task.zback(2,2) or MIDDLE_KICK and task.zback(1,1) or task.goCmuRush(support_pos, player.toBallDir, _, DSS_FLAG)
end

local LEFTBACK_TASK_2 = function ()
    return BACK_KICK and task.zback(1,1) or task.goCmuRush(support_pos, player.toBallDir, _, DSS_FLAG)
end

local RIGHTBACK_TASK_2 = function ()
    return BACK_KICK and task.goCmuRush(support_pos, player.toBallDir, _, DSS_FLAG) or task.goCmuRush(TARGET_POS, player.toBallDir, _, DSS_FLAG)
end

local Debug = function()
    debugEngine:gui_debug_msg(CGeoPoint:new_local(2000,0), BACK_KICK and "BACK_KICK" or MIDDLE_KICK and "MIDDLE_KICK" or "FRONT_KICK", 3)
    debugEngine:gui_debug_msg(TARGET_POS(), "Target")
    debugEngine:gui_debug_msg(CGeoPoint:new_local(2000,100), "TO_TARGET_CNT: " .. TO_TARGET_CNT, 3)
    debugEngine:gui_debug_msg(CGeoPoint:new_local(2000,200), "CHIP_CNT: " .. CHIP_CNT, 3)
end

gPlayTable.CreatePlay{

firstState = "initState",

["initState"] = {
	switch = function()
        STOP_BALL_PLACE = false
		BP_FINISH = false
        initVariable()
        Debug()
		return "Prepare"
	end,
	Leader   = task.stop(),
	Receiver = task.stop(),
    Assister = task.stop(),
    Special  = task.stop(),
    Defender = task.stop(),
    Goalie   = task.zgoalie(),
	match    = "[LRASD]"
},

["Prepare"] = {
    switch = function()
        if bufcnt(
            player.toTargetDist("Assister") < 200 and 
            player.toTargetDist("Special")  < 200 and 
            player.toTargetDist("Defender") < 200 and 
            player.toTargetDist("Receiver") < 200
            ,20 ,100) then
			STOP_BALL_PLACE = true
		end
		if STOP_BALL_PLACE and not cond.ourBallPlace() and not cond.theirBallPlace() and not cond.isGameStop() then
            chooseTarget()
            return "Judge"
        end
        Debug()
    end,
    Leader   = KICKER_TASK(TARGET_POS),
    Receiver = task.zdrag(lineUpPos(2)),
    Assister = task.zdrag(lineUpPos(1)),
    Special  = LEFTBACK_TASK,
    Defender = RIGHTBACK_TASK,
    Goalie   = task.zgoalie(),
    match    = "{L}[R][D][SA]"
},

["Judge"] = {
	switch = function()
		CAN_DIRECT_SHOOT = messi:canDirectKick()
		if bufcnt(player.infraredCount("Leader") > 20, 1, 100) then
            if CAN_DIRECT_SHOOT then
                return "DirectKick"
            end
            computeTime()
            return "Strategy"..strategy
		end
        if cond.ballMoved() then
            return "exit"
        end
        Debug()
	end,
	Leader   = task.staticGetBall(TARGET_POS, false, flag.free_kick + flag.allow_dss + flag.our_ball_placement),
	Receiver = RECEIVER_TASK,
	Assister = task.continue(),
	Special  = LEFTBACK_TASK_2,
	Defender = RIGHTBACK_TASK_2,
	Goalie   = task.zgoalie(),
	match = "{LR}{SDA}"
},

["DirectKick"] = {
	switch = function()
		if bufcnt(player.kickBall("Leader"), 1,900) then
		    return "finish" 
		end
        if cond.ballMoved() then
            return "exit"
        end
        Debug()
	end,
	Leader   = task.zget(_, _, _, flag.kick + flag.safe + flag.norush),
	Receiver = task.zsupport(),
	Assister = task.zmarking("First"),
	Special  = task.zback(2,1),
	Defender = task.zback(2,2),
	Goalie   = task.zgoalie(),
	match = "[L][SD][RA]"
},

["Strategy1"] = {
    switch = function()
        if bufcnt(true, HOLDING_CNT) and checkTarget() then
            return "Kick"
        end
        if cond.ballMoved() then
            return "exit"
        end
        Debug()
    end,
    Leader   = task.staticGetBall(TARGET_POS, false, flag.free_kick + flag.allow_dss + flag.our_ball_placement),
    Receiver = RECEIVER_TASK,
    Assister = task.goCmuRush(PICK_POS(1), player.toBallDir, _, DSS_FLAG),
    Special  = LEFTBACK_TASK_2,
    Defender = RIGHTBACK_TASK_2,
    Goalie   = task.zgoalie(),
    match    = "{LRSDA}"
},

["Strategy2"] = {
    switch = function()
        if bufcnt(true, HOLDING_CNT) and checkTarget() then
            return "Kick"
        end
        if cond.ballMoved() then
            return "exit"
        end
        Debug()
    end,
    Leader   = task.staticGetBall(TARGET_POS, false, flag.free_kick + flag.allow_dss + flag.our_ball_placement),
    Receiver = RECEIVER_TASK,
    Assister = task.goCmuRush(PASS_POS, player.toBallDir, _, DSS_FLAG),
    Special  = LEFTBACK_TASK_2,
    Defender = RIGHTBACK_TASK_2,
    Goalie   = task.zgoalie(),
    match    = "{LRSDA}"
},

["Strategy3"] = {
    switch = function()
        if bufcnt(true, HOLDING_CNT) and checkTarget() then
            return "Kick"
        end
        if cond.ballMoved() then
            return "exit"
        end
        Debug()
    end,
    Leader   = task.staticGetBall(TARGET_POS, false, flag.free_kick + flag.allow_dss + flag.our_ball_placement),
    Receiver = RECEIVER_TASK,
    Assister = task.goCmuRush(FAKE_POS, player.toBallDir, _, DSS_FLAG),
    Special  = LEFTBACK_TASK_2,
    Defender = RIGHTBACK_TASK_2,
    Goalie   = task.zgoalie(),
    match    = "{LRSDA}"
},

["Kick"] = {
    switch = function()
        if player.kickBall("Leader") then
            return "Fix"
        end
        Debug()
    end,
    Leader   = task.zfreekick(TARGET_POS, POWER,_, getFlag),
    Receiver = RECEIVER_TASK,
    Assister = task.continue(),
    Special  = LEFTBACK_TASK_2,
    Defender = RIGHTBACK_TASK_2,
    Goalie   = task.zgoalie(),
    match    = "{LRSDA}"
},

["Fix"] = {
    switch = function()
        if bufcnt(true, CHIP_CNT * 0.7) then
            return "finish"
        end
        Debug()
    end,
    Leader   = task.goCmuRush(lineUpPos(1), player.toBallDir, _, DSS_FLAG),
    Receiver = RECEIVER_TASK,
    Assister = task.continue(),
    Special  = LEFTBACK_TASK_2,
    Defender = RIGHTBACK_TASK_2,
    Goalie   = task.zgoalie(),
    match    = "{LRSDA}"
},

name = "Ref_FreeKick_6vs6",
applicable ={
	exp = "a",
	a = true
},
attribute = "attack",
timeout = 99999
}