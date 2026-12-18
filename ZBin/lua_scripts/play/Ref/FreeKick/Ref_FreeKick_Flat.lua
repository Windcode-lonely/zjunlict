local DSS_FLAG = flag.allow_dss + flag.dodge_ball + flag.free_kick
local AFTER_KICK_FLAG = flag.allow_dss + flag.dodge_ball
local pass_pos = messinew:freeKickPos()
local fake_pos = CGeoPoint:new_local(0,0)
local pick_pos = CGeoPoint:new_local(0,0)
local roll_pos = CGeoPoint:new_local(0,0)
local target_pos = CGeoPoint:new_local(0,0)
local option_pos = CGeoPoint:new_local(param.pitchLength / 2 - param.penaltyDepth - 500,0)
local substitution_pos = CGeoPoint:new_local(0, -param.pitchWidth / 2 + 100)
local SIDE_POS, MIDDLE_POS, INTER_POS , SIDE2_POS, INTER2_POS = pos.refStopAroundBall()
local strategy = 0
local leftFlag  = 1
local dragTime = 0
local kickPower = 0
local TO_TARGET_CNT = 0
local CHIP_CNT      = 0
local HOLDING_CNT   = 0
local FIX_CNT       = 0
local BUFFER_TIME   = 20
local BACK_KICK   = false
local MIDDLE_KICK = false
local CAN_DIRECT_SHOOT = false
local STOP_BALL_PLACE = true
local BP_FINISH = false
local isKickingFlag = false
local localStartPos

local DRAG_POS1 = function (num)
    return function()
        if dragTime / 100 < 1 then
            return CGeoPoint:new_local(1500, 2500*leftFlag - 1000 * num * leftFlag)
        else
            return CGeoPoint:new_local(3500, 2000*leftFlag - 1000 * num * leftFlag)
        end
    end
end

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
local OPTION_POS = function()
    return option_pos
end
local TARGET_POS = function ()
    if type(target_pos) == "function" then
        return target_pos()
    else
        return target_pos
    end
end
local lineUpPos = function (num)
    return function()
        if BACK_KICK then
            return CGeoPoint:new_local(param.pitchLength / 4 - 400 * num, 0) 
        else
            return CGeoPoint:new_local(param.pitchLength / 2 - param.penaltyDepth - 100 - 400 * num, 0) 
        end
    end
end
local SUPPORT_POS = function (num, total)
    if num % 2 == 0 then
        return CGeoPoint:new_local(-param.pitchLength / 8, - math.modf(num/2) * param.pitchWidth / 12)
    else
        return CGeoPoint:new_local(-param.pitchLength / 8, math.modf(num/2) * param.pitchWidth / 12)
    end
end
local ATTACK_POS_1 = function ()
    if strategy == 1 then
        return fake_pos
    elseif strategy == 2 then
        return fake_pos
    elseif strategy == 3 then
        return option_pos
    end
end
local ATTACK_POS_2 = function ()
    if strategy == 1 then
        return option_pos
    elseif strategy == 2 then
        return roll_pos
    elseif strategy == 3 then
        return roll_pos
    end
end

local POWER = function ()
    return kickPower
end

local initVariable = function()
	pass_pos = messinew:freeKickPos()
	ball_pos = ball.placementPos()
	if ball_pos:y() > 0 then
		leftFlag = -1
	else
		leftFlag = 1
	end
    chip_pos = CGeoPoint:new_local(4200, 2000)--messinew:getTarget()
    back_pos = ball_pos + Utils.Polar2Vector(4300, 15.0*math.pi/180.0*leftFlag)
    pick_pos = CGeoPoint:new_local(param.pitchLength / 2 - param.penaltyDepth - 400, leftFlag * param.penaltyWidth / 2 + 400)
    roll_pos = CGeoPoint:new_local(param.pitchLength / 2 - param.penaltyDepth - 400, leftFlag * (param.penaltyWidth / 2 + 500))
    fake_pos = CGeoPoint:new_local(param.pitchLength / 2 - param.penaltyDepth - 400, -leftFlag * (param.penaltyWidth / 2 + 400))
	BACK_KICK     = false
	MIDDLE_KICK   = false
	CAN_DIRECT_SHOOT = false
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
    if HOLDING_CNT < 100 then    --ensure basic holding time
        HOLDING_CNT = 100
    end
    if vision:getValidNum() <=2 then --no teammate, direct kick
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
    end
    if BACK_KICK then
        target_pos = back_pos
    elseif MIDDLE_KICK then
        target_pos = chip_pos
    end
    target_pos = pick_pos
    if BACK_KICK then
        strategy = 3
    end
    target_pos = chip_pos
    -- if strategy == 1 then
    --     target_pos = chip_pos
    -- -- elseif strategy == 2 then
    -- --     target_pos = option_pos
    -- else
    --     target_pos = pass_pos
    -- end
    kickPower = cp.toTarget(target_pos, 0.75)
end

local changeTarget = function()
    if enemy.distToPoint(pass_pos) > 300 and player.closestDistToPos(pass_pos) < 500 then
        target_pos = pass_pos
    elseif enemy.distToPoint(roll_pos) > 300 and player.closestDistToPos(roll_pos) < 500 then
        target_pos = roll_pos
    elseif enemy.distToPoint(option_pos) > 300 and player.closestDistToPos(option_pos) < 500 then
        target_pos = option_pos
    end
end

local checkTarget = function()
    if TARGET_POS():x() < 0 then
        debugEngine:gui_debug_msg(CGeoPoint:new_local(2000,1000), "BACKFORWARD_KICK")
        changeTarget()
        return false
    end
    if vision:getValidNum() <= 6 then
        return true
    end
    -- if enemy.distToPoint(target_pos) < 300 then
    --     debugEngine:gui_debug_msg(CGeoPoint:new_local(2000,1000), "ENEMY_NEAR")
    --     -- changeTarget()
    --     return true
    -- end
    -- if TARGET_POS():y() < 0 and (not BACK_KICK) then
    --     debugEngine:gui_debug_msg(CGeoPoint:new_local(2000,1000), "BACK_KICK")
    --     chooseTarget()
    --     return false
    -- end
    return true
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
		if cond.ourBallPlace() and not (STOP_BALL_PLACE and BP_FINISH) then
			debugEngine:gui_debug_msg(ball.pos()+CVector:new_local(30,30),"Fetch " .. (BP_FINISH and "T" or "F"),3)
			return task.fetchBall(ball.placementPos,_,true)
		end

		if cond.theirBallPlace() and not (STOP_BALL_PLACE and BP_FINISH) then 
            return task.goCmuRush(MIDDLE_POS, player.toBallDir, _, flag.dodge_ball+flag.allow_dss)
		end

		debugEngine:gui_debug_msg(ball.pos()+CVector:new_local(30,30),"Static " .. (BP_FINISH and "T" or "F"),4)
		return task.goCmuRush(MIDDLE_POS, player.toBallDir, _, flag.dodge_ball+flag.allow_dss)
	end
end

local RECEIVER_TASK = function()
    return (BACK_KICK or vision:getValidNum() <= 2) and task.goCmuRush(TARGET_POS, player.toBallDir, _, DSS_FLAG) or task.goCmuRush(FAKE_POS, player.toBallDir, _, DSS_FLAG)
end

local LEFTBACK_TASK = function ()
	return BACK_KICK and task.goCmuRush(SUPPORT_POS(1,2), player.toBallDir, _, DSS_FLAG) or task.zdrag(lineUpPos(6))
end

local RIGHTBACK_TASK = function ()
	return BACK_KICK and task.goCmuRush(SUPPORT_POS(2,2), player.toBallDir, _, DSS_FLAG) or MIDDLE_KICK and task.goCmuRush(SUPPORT_POS(1,1), player.toBallDir, _, DSS_FLAG) or task.zdrag(lineUpPos(7))
end

local LEFTBACK_TASK_2 = function ()
    return BACK_KICK and task.goCmuRush(SUPPORT_POS(1,1)) or task.goCmuRush(PICK_POS(3), player.toBallDir, _, DSS_FLAG)
end

local RIGHTBACK_TASK_2 = function ()
    return BACK_KICK and task.goCmuRush(pos.getOtherPos(1), player.toBallDir, _, DSS_FLAG) or task.goCmuRush(TARGET_POS, player.toBallDir, _, flag.allow_dss + flag.dodge_ball + flag.free_kick)
end

local Debug = function()
    debugEngine:gui_debug_msg(CGeoPoint:new_local(2000,0), BACK_KICK and "BACK_KICK" or MIDDLE_KICK and "MIDDLE_KICK" or "FRONT_KICK", 3)
    debugEngine:gui_debug_msg(TARGET_POS(), "Target12313121321231212121123123132")
    debugEngine:gui_debug_msg(CGeoPoint:new_local(2000,100), "TO_TARGET_CNT: " .. TO_TARGET_CNT, 3)
    debugEngine:gui_debug_msg(CGeoPoint:new_local(2000,200), "CHIP_CNT: " .. CHIP_CNT, 3)
    debugEngine:gui_debug_msg(option_pos, "option_pos")
    debugEngine:gui_debug_msg(pass_pos, "pass_pos")
    debugEngine:gui_debug_msg(roll_pos, "roll_pos")
    debugEngine:gui_debug_msg(chip_pos + CVector:new_local(0, -100), "chip_pos99999999999999999999999999999999999")
end

gPlayTable.CreatePlay{

firstState = "initState", 

["initState"] = {
	switch = function()
        STOP_BALL_PLACE = false
		BP_FINISH = false
        initVariable()
        Debug()
        if vision:getValidNum() < 6 then
            return "Prepare"
        end
        gOurIndirectTable.rotationNum = player.getNextOnCourt()
        gRoleNum["Receiver"] = gOurIndirectTable.rotationNum
		return "Substitution"
	end,
	Leader   = task.stop(),
	Receiver = task.stop(),
    Assister = task.stop(),
    Middle   = task.stop(),
    Tier     = task.stop(),
    Breaker  = task.stop(),
    Special  = task.stop(),
    Defender = task.stop(),
    Fronter  = task.stop(),
    Center   = task.stop(),
    Goalie   = task.zgoalie(),
	match    = "[LRAMTBSDFC]"
},

["Substitution"] = {
    switch = function()
        if bufcnt(player.pos(gOurIndirectTable.rotationNum):dist(substitution_pos) < 200, 1 * param.frameRate) or gOurIndirectTable.rotationNum == -1 or vision:getCurrentRefereeMsg() == "OurIndirectKick" then
            initVariable()
            return "Prepare"
        end
        if cond.isGameOn() then
            return "exit"
        end
        Debug()
        -- showNum()
    end,
    Leader   = KICKER_TASK(TARGET_POS),
    Receiver = task.substitution(),
    Assister = task.zdrag(lineUpPos(2)),
	Middle   = task.zdrag(lineUpPos(3)),
    Tier     = task.zdrag(lineUpPos(4)),
    Breaker  = task.zdrag(lineUpPos(5)),
    Special  = LEFTBACK_TASK,
    Defender = RIGHTBACK_TASK,
    Fronter  = task.zback(2,1),
	Center   = task.zback(2,2),
    Goalie   = task.zgoalie(),
    match    = "{R}(L)[DTB][FC][AMS]"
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
		if STOP_BALL_PLACE and not cond.ourBallPlace() and not cond.theirBallPlace() and not cond.isGameStop() and player.toTargetDist("Leader") < 200 then
            initVariable()
            chooseTarget()
            return "Judge"
        end
        if cond.isGameOn() then
            return "exit"
        end
        Debug()
    end,
    Leader   = KICKER_TASK(TARGET_POS),
    Receiver = task.zdrag(lineUpPos(1)),
    Assister = task.zdrag(lineUpPos(2)),
	Middle   = task.zdrag(lineUpPos(3)),
    Tier     = task.zdrag(lineUpPos(4)),
    Breaker  = task.zdrag(lineUpPos(5)),
    Special  = LEFTBACK_TASK,
    Defender = RIGHTBACK_TASK,
    Fronter  = task.zback(2,1),
	Center   = task.zback(2,2),
    Goalie   = task.zgoalie(),
    match    = "{L}[R][D][TB][FC][AMS]"
},

["Drag"] = {
    switch = function()
        dragTime = dragTime + 1
        if dragTime > 200 then
            dragTime = 0
        end
        if messinew:freeKickFlatPass() then
            return "FlatPass"
        end
        if bufcnt(true, 73*5) then
            if messinew:canDirectKick() then
                return "DirectKick"
            end
            if bufcnt(true, HOLDING_CNT) and checkTarget() then
                return "Kick"
            end
            if cond.isGameOn() then
                return "exit"
            end
        end
        Debug()
    end,
    Leader   = task.staticGetBall(messinew:getFreeKickFlatPassPos(), false, flag.free_kick + flag.allow_dss + flag.our_ball_placement),
    Receiver = task.goCmuRush(DRAG_POS1(0), player.toBallDir, _, DSS_FLAG),
    Assister = task.goCmuRush(DRAG_POS1(1), player.toBallDir, _, DSS_FLAG),
    Middle   = task.goCmuRush(DRAG_POS1(2), player.toBallDir, _, DSS_FLAG),
    Tier     = task.goCmuRush(DRAG_POS1(3), player.toBallDir, _, DSS_FLAG),
    Breaker  = task.goCmuRush(DRAG_POS1(4), player.toBallDir, _, DSS_FLAG),
    Special  = LEFTBACK_TASK,
    Defender = RIGHTBACK_TASK,
    Fronter  = task.zback(2,1),
    Center   = task.zback(2,2),
    Goalie   = task.zgoalie(),
    match    = "{LRDTBFCAMS}"
},

["Judge"] = {
	switch = function()
		CAN_DIRECT_SHOOT = messinew:canDirectKick()
		if bufcnt(true, 10) then
            if CAN_DIRECT_SHOOT then
                return "PrepareDirect"
            end
            computeTime()
            if MIDDLE_KICK or BACK_KICK then
                return "Wait"
            else
                return "Drag"
            end
		end
        if cond.isGameOn() then
            return "exit"
        end
        Debug()
	end,
	Leader   = task.staticGetBall(TARGET_POS, false, flag.free_kick + flag.allow_dss + flag.our_ball_placement),
    Receiver = RECEIVER_TASK,
    Assister = task.goCmuRush(PICK_POS(1), player.toBallDir, _, DSS_FLAG),
	Middle   = task.goCmuRush(PICK_POS(2), player.toBallDir, _, DSS_FLAG),
	Tier     = task.goCmuRush(ATTACK_POS_1, player.toBallDir, _, DSS_FLAG),
	Breaker  = task.goCmuRush(ATTACK_POS_2, player.toBallDir, _, DSS_FLAG),
    Special  = LEFTBACK_TASK_2,
    Defender = RIGHTBACK_TASK_2,
    Fronter  = task.zback(2,1),
	Center   = task.zback(2,2),
    Goalie   = task.zgoalie(),
    match    = "{LRDTBFCAMS}"
},

["PrepareDirect"] = {
	switch = function()
		if bufcnt(true, 2.5 * param.frameRate) then
            Debug()
            return "DirectKick"
        end
        if cond.isGameOn() then
            return "exit"
        end
	end,
	Leader   = task.staticGetBall(pos.getPassPos(), false, flag.free_kick + flag.allow_dss + flag.our_ball_placement),
	Receiver = RECEIVER_TASK,
    Assister = task.goCmuRush(PICK_POS(1), player.toBallDir, _, DSS_FLAG),
	Middle   = task.goCmuRush(PICK_POS(2), player.toBallDir, _, DSS_FLAG),
	Tier     = task.goCmuRush(ATTACK_POS_1, player.toBallDir, _, DSS_FLAG),
	Breaker  = task.goCmuRush(ATTACK_POS_2, player.toBallDir, _, DSS_FLAG),
	Special  = LEFTBACK_TASK_2,
	Defender = RIGHTBACK_TASK_2,
    Fronter  = task.zback(2,1),
	Center   = task.zback(2,2),
	Goalie   = task.zgoalie(),
	match    = "{LRDTBFCAMS}"
},

["DirectKick"] = {
	switch = function()
		if bufcnt(player.kickBall("Leader"), 1,900) then
		    return "finish" 
		end
        if cond.isGameOn() then
            return "exit"
        end
        if bufcnt(not messinew:canDirectKick(), 30) then
            return "Judge"
        end
        Debug()
	end,
	Leader   = task.zget(pos.getPassPos(), _, 6300, flag.kick + flag.safe + flag.norush + flag.force_kick),
	Receiver = RECEIVER_TASK,
    Assister = task.goCmuRush(PICK_POS(1), player.toBallDir, _, DSS_FLAG),
	Middle   = task.goCmuRush(PICK_POS(2), player.toBallDir, _, DSS_FLAG),
	Tier     = task.goCmuRush(ATTACK_POS_1, player.toBallDir, _, DSS_FLAG),
	Breaker  = task.goCmuRush(ATTACK_POS_2, player.toBallDir, _, DSS_FLAG),
	Special  = LEFTBACK_TASK_2,
	Defender = RIGHTBACK_TASK_2,
    Fronter  = task.zback(2,1),
	Center   = task.zback(2,2),
	Goalie   = task.zgoalie(),
	match    = "{LRDTBFCAMS}"
},

["Wait"] = {
    switch = function()
        if messinew:canDirectKick() then
            return "DirectKick"
        end
        if bufcnt(true, HOLDING_CNT) and checkTarget() then
            return "Kick"
        end
        if cond.isGameOn() then
            return "exit"
        end
        Debug()
    end,
    Leader   = task.staticGetBall(TARGET_POS, false, flag.free_kick + flag.allow_dss + flag.our_ball_placement),
    Receiver = RECEIVER_TASK,
    Assister = task.goCmuRush(PICK_POS(1), player.toBallDir, _, DSS_FLAG),
	Middle   = task.goCmuRush(PICK_POS(2), player.toBallDir, _, DSS_FLAG),
	Tier     = task.goCmuRush(ATTACK_POS_1, player.toBallDir, _, DSS_FLAG),
	Breaker  = task.goCmuRush(ATTACK_POS_2, player.toBallDir, _, DSS_FLAG),
    Special  = LEFTBACK_TASK_2,
    Defender = RIGHTBACK_TASK_2,
    Fronter  = task.zback(2,1),
	Center   = task.zback(2,2),
    Goalie   = task.zgoalie(),
    match    = "{LRDTBFCAMS}"
},

["FlatPass"] = {
    switch = function()
        if player.kickBall("Leader") then
            return "exit"
        end
    end,
    Leader   = task.zget(messinew:getFreeKickFlatPassPos(), 4500,_, flag.kick+flag.force_kick),
    Receiver = task.goCmuRush(messinew:getFreeKickFlatPassPos(), player.toBallDir, _, DSS_FLAG),
    Assister = task.continue(),
    Middle   = task.continue(),
	Tier     = task.continue(),
	Breaker  = task.continue(),
    Special  = LEFTBACK_TASK_2,
    Defender = RIGHTBACK_TASK_2,
    Fronter  = task.zback(2,1),              
	Center   = task.zback(2,2),
    Goalie   = task.zgoalie(),
    match    = "{LRDTBFCAMS}"
},

["Kick"] = {
    switch = function()
        if isKickingFlag == false then -- temporary solution for freindly competition
            localStartPos = ball.pos()
            isKickingFlag = true
        end
        if player.kickBall("Leader") or (ball.toPointDist(localStartPos) > 500) then
            return "Fix"
        end
        Debug()
    end,
    Leader   = task.zfreekick(TARGET_POS, POWER,_, getFlag),
    Receiver = RECEIVER_TASK,
    Assister = task.continue(),
    Middle   = task.continue(),
	Tier     = task.continue(),
	Breaker  = task.continue(),
    Special  = LEFTBACK_TASK_2,
    Defender = RIGHTBACK_TASK_2,
    Fronter  = task.zback(2,1),
	Center   = task.zback(2,2),
    Goalie   = task.zgoalie(),
    match    = "{LRDTBFCAMS}"
},

["Fix"] = {
    switch = function()
        if bufcnt(true, CHIP_CNT * 0.7) then
            return "finish"
        end
        Debug()
    end,
    Leader   = task.zdrag(pos.getOtherPos(1)),
    Receiver = RECEIVER_TASK,
    Assister = task.continue(),
    Middle   = task.continue(),
	Tier     = task.continue(),
	Breaker  = task.continue(),
    Special  = LEFTBACK_TASK_2,
    Defender = RIGHTBACK_TASK_2,
    Fronter  = task.zback(2,1),
	Center   = task.zback(2,2),
    Goalie   = task.zgoalie(),
    match    = "{LRDTBFCAMS}"
},

name = "Ref_FreeKick_Flat",
applicable ={
	exp = "a",
	a = true
},
attribute = "attack",
timeout = 99999
}