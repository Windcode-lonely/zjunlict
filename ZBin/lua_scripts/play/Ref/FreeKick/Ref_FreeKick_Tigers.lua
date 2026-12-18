local DSS_FLAG = flag.allow_dss + flag.dodge_ball + flag.free_kick
local AFTER_KICK_FLAG = flag.allow_dss + flag.dodge_ball
local near_pos = CGeoPoint:new_local(0,0)
local far_pos = CGeoPoint:new_local(0,0)
local pick_pos = CGeoPoint:new_local(0,0)
local target_pos = CGeoPoint:new_local(0,0)
local fake_pos = CGeoPoint:new_local(0,0)
local mid_pos = CGeoPoint:new_local(0,0)
local shoot_pos = CGeoPoint:new_local(0,0)
local substitution_pos = CGeoPoint:new_local(0, -param.pitchWidth / 2 + 100)
local transparent_pos = CGeoPoint:new_local(0,0)
local SIDE_POS, MIDDLE_POS, INTER_POS , SIDE2_POS, INTER2_POS = pos.refStopAroundBall()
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
local KICK_IN_MIDDLE_Y = false
local STOP_BALL_PLACE = true
local BP_FINISH = false
local BREAK = false
local RAND_RANGE = 300
local SHOOT_VEL = CGetSettings("Shoot/FlatKickMax","Int")
local ONLY_FAR = CGetSettings("FreeKick/onlyFar","Bool")
local ALLOW_FLAT = CGetSettings("FreeKick/allowFlat","Bool")
local canFlat = false
local powerAfactor = 1.0

local substituteNum = function ()
    return messinew:getWorstNum()
end
local lock_substitute = false
local NEAR_POS = function ()
	return near_pos
end
local FAR_POS = function()
    return far_pos
end
local FAKE_POS = function()
    return fake_pos
end
local TRANSPARENT_POS = function()
    return function ()
        return transparent_pos
    end
end
local PICK_POS = function (num)
    return function()
        if pick_pos:y() > 0 then
            return pick_pos + CVector:new_local(- 300 * num, 100 * num)
        else
            return pick_pos + CVector:new_local(- 300 * num, - 100 * num)
        end
    end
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
            return CGeoPoint:new_local(param.pitchLength / 8 - 400 * num, 0) 
        else
            return CGeoPoint:new_local(param.pitchLength / 2 - param.penaltyDepth - 200 - 400 * num, 0) 
        end
    end
end

local POWER = function ()
    return kickPower
end

local POWER_A = function()
    return powerAfactor
end

local initVariable = function()
	local ball_pos = ball.placementPos()
	if ball_pos:y() > 0 then
		leftFlag = -1
	else
		leftFlag = 1
	end
    local ballX = ball_pos:x()
    pick_pos = CGeoPoint:new_local(param.pitchLength / 2 - param.penaltyDepth - 400, leftFlag * (param.penaltyWidth / 2 + 400))
    near_pos = CGeoPoint:new_local(param.pitchLength / 2 - param.penaltyDepth - 1000, -leftFlag * param.penaltyWidth / 2)
    if ballX < param.pitchLength / 2 - param.penaltyDepth then
        far_pos = CGeoPoint:new_local(4500, leftFlag * 2200) -- CGeoPoint:new_local(param.pitchLength / 2 - param.penaltyDepth + 300, leftFlag * (param.penaltyWidth / 2 + 400))    
    else 
        debugEngine:gui_debug_msg(CGeoPoint:new_local(0,0), "ballX: " .. ballX, 1)
        debugEngine:gui_debug_msg(CGeoPoint:new_local(0,200), "FAR X: " .. (4700 - (ballX - param.pitchLength / 2 - param.penaltyDepth) / param.penaltyDepth * 1000), 1)
        far_pos = CGeoPoint:new_local(4700 - (ballX - param.pitchLength / 2 + param.penaltyDepth) / param.penaltyDepth * 1000, leftFlag * 2200)
    end
    fake_pos = CGeoPoint:new_local(param.pitchLength / 2 - param.penaltyDepth - 1000, leftFlag * param.penaltyWidth / 2)
    mid_pos = CGeoPoint:new_local(param.pitchLength / 2 - param.penaltyDepth - 1300, 0)
    shoot_pos = CGeoPoint:new_local(param.pitchLength / 2, -leftFlag * 750)
    -- transparent_pos = CGeoPoint:new_local(param.pitchLength / 12, leftFlag * (param.penaltyWidth / 2 + 1000))
    transparent_pos = CGeoPoint:new_local(2000, 0)
	BACK_KICK     = false
	MIDDLE_KICK   = false
    BREAK = false
    TO_TARGET_CNT = 0
	CHIP_CNT      = 0
	FIX_CNT       = 0
	HOLDING_CNT   = 0
	if ball_pos:x() < -param.pitchLength / 6 then
		BACK_KICK = true
	elseif ball_pos:x() < param.pitchLength / 4 then
		MIDDLE_KICK = true
	end
    KICK_IN_MIDDLE_Y = math.abs(ball_pos:y()) < param.pitchWidth / 3.0 and true or false

    if KICK_IN_MIDDLE_Y then 
        transparent_pos = CGeoPoint:new_local(0, 0)
        -- transparent_pos = CGeoPoint:new_local(1400, 1800 * leftFlag)
    end
end

local computeTime = function()
    BUFFER_TIME = BACK_KICK and 10 or MIDDLE_KICK and 20 or 50
    TO_TARGET_CNT = player.toTargetTime(TARGET_POS, "Receiver") + BUFFER_TIME
    CHIP_CNT = cp.toTargetTime(TARGET_POS)
    CHIP_CNT = BACK_KICK and CHIP_CNT * 0.75 or CHIP_CNT * 0.65
    if TO_TARGET_CNT > CHIP_CNT then
        HOLDING_CNT = TO_TARGET_CNT - CHIP_CNT
    end
    if HOLDING_CNT < 100 then    --ensure basic holding time
        HOLDING_CNT = 100
    end
end

local chooseTarget = function()
    local distNear = enemy.distToPoint(near_pos)
    local distFar = enemy.distToPoint(far_pos)
    local distMid = enemy.distToPoint(mid_pos)
    powerAfactor = 1.0
    debugEngine:gui_debug_msg(CGeoPoint:new_local(0,300), distNear)
    debugEngine:gui_debug_msg(CGeoPoint:new_local(0,400),distNear)

    canFlat = messinew:getCanFlatFree()

    if canFlat and ALLOW_FLAT then
        target_pos = messinew:getFreeKickFlatPassPos()
        transparent_pos = target_pos + CVector:new_local(-3000, 0)
    elseif ONLY_FAR then
        -- only far
        target_pos = far_pos
        pick_pos = near_pos
        BREAK = true
        powerAfactor = 1
    else 
        -- far and middle
        if distMid > distFar then
            target_pos = mid_pos
            pick_pos = near_pos
            BREAK = true
            powerAfactor = 0.76
        else
            target_pos = far_pos
            pick_pos = near_pos
            BREAK = true
            powerAfactor = 1.0
        end

        -- far and near
        -- if distNear > distFar then
        --     target_pos = near_pos
        --     pick_pos = far_pos
        --     BREAK = true
        -- else
        --     target_pos = far_pos
        --     pick_pos = near_pos
        --     BREAK = true
        -- end

        -- three toPoint
        -- if distNear > distFar + 100 then
        --     if distMid < distFar then
        --         target_pos = mid_pos
        --         pick_pos = near_pos
        --         BREAK = true
        --     else
        --         target_pos = far_pos
        --         pick_pos = mid_pos
        --         BREAK = true
        --     end
        -- else
        --     if distMid < distNear + 100 then
        --         target_pos = mid_pos
        --         pick_pos = near_pos
        --         BREAK = true
        --     else
        --         target_pos = near_pos
        --         pick_pos = mid_pos
        --         BREAK = true
        --     end
        -- end

    end
    local lineAngle = (target_pos - ball.pos()):dir()
    local randAngle = lineAngle + math.pi / 2
    math.randomseed(os.time())
    local offset = math.random(0, RAND_RANGE)
    target_pos = target_pos + CVector:new_local(offset * math.cos(randAngle), offset * math.sin(randAngle))
    if BACK_KICK then
        target_pos = ball.placementPos() + CVector:new_local(4500, 1000 * leftFlag)
        -- target_pos = messinew:freeKickPos()
        BREAK = false
    end
    -- if IS_SIMULATION then
    --     powerAfactor = 1
    -- end
    -- kickPower = cp.toTarget(target_pos, powerAfactor)
end

local SHOOT_TASK =  function()
    return function ()
        if not BACK_KICK and not MIDDLE_KICK then
            canFlat = not messinew:isBlockedByEnemy(ball.placementPos(), target_pos, 100)
        end
        if IS_SIMULATION then
            powerAfactor = 1
        end
        if canFlat and ALLOW_FLAT then
            powerAfactor = 0.56
            if IS_SIMULATION then
                powerAfactor = 1
            end
            kickPower = kp.toTarget(TARGET_POS, POWER_A)    
            CHIP_CNT = 0
            return task.zfreekick(TARGET_POS, kickPower, _, flag.kick)
        else
            kickPower = cp.toTarget(TARGET_POS, powerAfactor)
            return task.zfreekick(TARGET_POS, kickPower, _, flag.kick + flag.chip)
        end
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
		if vision:getCurrentRefereeMsg() == "OurIndirectKick" then
            return task.staticGetBall(TARGET_POS, false, flag.free_kick + flag.allow_dss + flag.our_ball_placement)
        else
            return task.goCmuRush(MIDDLE_POS, player.toBallDir, _, flag.dodge_ball+flag.allow_dss)
        end
	end
end

local DefendTask = function(num)
    return function()
        local backNum = 4
        local attackerAmount = defenceSquence:attackerAmount()
        if num <= backNum then
            return task.zback(backNum, num)
        elseif num - backNum <= attackerAmount then
            return task.zmarking(num - backNum)
        elseif gCurrentState == "Substitution" or gCurrentState == "Prepare" then
            return task.goCmuRush(lineUpPos(num - backNum - attackerAmount + 4), player.toBallDir,_, flag.avoid_stop_ball_circle+flag.allow_dss)
        elseif gCurrentState ~= "Break" and gCurrentState ~= "Touch" then
            return task.goCmuRush(PICK_POS(num - backNum - attackerAmount), player.toBallDir,_, flag.avoid_stop_ball_circle+flag.allow_dss)
        else
            return task.goCmuRush(defenceSquence:getSupportPos(num-backNum-attackerAmount),player.toBallDir,_,DSS_FLAG)
        end
    end
end
local SHOOT_POS = function()
    return shoot_pos
    -- return messinew:getShootTarget()
end

local directShoot = function()
    local d
    d = messinew:canDirectKick()
    return d
end

local Debug = function()
    -- debugEngine:gui_debug_msg(CGeoPoint:new_local(2000,0), BACK_KICK and "BACK_KICK" or MIDDLE_KICK and "MIDDLE_KICK" or "FRONT_KICK", 3)
    debugEngine:gui_debug_msg(TARGET_POS(), "Target----------")
    debugEngine:gui_debug_msg(far_pos, "Far")
    debugEngine:gui_debug_msg(transparent_pos, "Transparent")
    -- debugEngine:gui_debug_msg(CGeoPoint:new_local(2000,100), "TO_TARGET_CNT: " .. TO_TARGET_CNT, 3)
    -- debugEngine:gui_debug_msg(CGeoPoint:new_local(2000,200), "CHIP_CNT: " .. CHIP_CNT, 3)
    -- debugEngine:gui_debug_msg(CGeoPoint:new_local(2000,300), BREAK and "BREAK" or "TOUCH", 3)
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
        if bufcnt(player.pos(gOurIndirectTable.rotationNum):dist(substitution_pos) < 200, 3 * param.frameRate) or gOurIndirectTable.rotationNum == -1 or vision:getCurrentRefereeMsg() == "OurIndirectKick" then
            initVariable()
            return "Prepare"
        end
        if cond.isGameOn() then
            lock_substitute = false
            return "exit"
        end
        if lock_substitute == false then
            gRoleNum["Receiver"] = substituteNum()
            lock_substitute = true 
        end
        Debug()
        -- showNum()
    end,
    Leader   = KICKER_TASK(TARGET_POS),
    Receiver = task.substitution(),
    -- Assister = task.zdrag(lineUpPos(2)),
    Assister = task.goCmuRush(CGeoPoint:new_local(4200, 1600), _, _, flag.avoid_stop_ball_circle+flag.allow_dss),
	Middle   = task.goCmuRush(NEAR_POS, player.toBallDir,_, flag.avoid_stop_ball_circle+flag.allow_dss),
    Tier     = task.goCmuRush(FAR_POS, player.toBallDir,_, flag.avoid_stop_ball_circle+flag.allow_dss),
    Breaker  = DefendTask(5),
    Special  = DefendTask(4),
    Defender = DefendTask(3),
    Fronter  = DefendTask(2),
	Center   = DefendTask(1),
    Goalie   = task.zgoalie(),
    match    = "{R}(L)[DFC][BS][AMT]"
},

["Prepare"] = {
    switch = function()
        if bufcnt(
            player.toTargetDist("Assister") < 1000 and 
            player.toTargetDist("Tier")  < 1000 and 
            player.toTargetDist("Middle") < 1000 and 
            player.toTargetDist("Receiver") < 700
            ,20 ,100) then
			STOP_BALL_PLACE = true
		end
        debugEngine:gui_debug_msg(CGeoPoint:new_local(1500,1000), "STOP_BALL_PLACE: ".. (STOP_BALL_PLACE and "1" or "0"), 1)
        debugEngine:gui_debug_msg(CGeoPoint:new_local(1500,1200), "ourBallPlace: ".. (not cond.ourBallPlace() and "1" or "0"), 1)
        debugEngine:gui_debug_msg(CGeoPoint:new_local(1500,1400), "theirBallPlace: ".. (not cond.theirBallPlace() and "1" or "0"), 1)
        debugEngine:gui_debug_msg(CGeoPoint:new_local(1500,1600), "isGameStop: ".. (not cond.isGameStop() and "1" or "0"), 1)
        debugEngine:gui_debug_msg(CGeoPoint:new_local(1500,1800), "toTargetDist: ".. (player.toTargetDist("Leader") < 500 and "1" or "0"), 1)
		if STOP_BALL_PLACE and not cond.ourBallPlace() and not cond.theirBallPlace() and not cond.isGameStop() and player.toTargetDist("Leader") < 500 then
            initVariable()
            chooseTarget()
            return "Judge"
        end
        if cond.isGameOn() then
            lock_substitute = false
            return "exit"
        end
        Debug()
    end,
    Leader   = KICKER_TASK(TARGET_POS),
    Receiver = task.zdrag(TRANSPARENT_POS()),
    Assister = task.continue(),
	Middle   = task.continue(),
    Tier     = task.continue(),
    Breaker  = DefendTask(5),
    Special  = DefendTask(4),
    Defender = DefendTask(3),
    Fronter  = DefendTask(2),
	Center   = DefendTask(1),
    Goalie   = task.zgoalie(),
    match    = "{L}(R)(DFC)(BS)(AMT)"
},

["Judge"] = {
	switch = function()
        if directShoot() then
            return "prepareDirect"
        end
		if bufcnt(true, 10) then
            computeTime()
            return "Wait"
		end
        if cond.isGameOn() then
            lock_substitute = false
            return "exit"
        end
        Debug()
	end,
	Leader   = task.staticGetBall(TARGET_POS, false, flag.free_kick + flag.allow_dss + flag.our_ball_placement),
    Receiver = task.goCmuRush(TARGET_POS, player.toBallDir, _, DSS_FLAG),
    -- Assister = task.goCmuRush(TARGET_POS, player.toBallDir, _, DSS_FLAG),
    Assister = task.continue(),
	Middle   = task.goCmuRush(PICK_POS(2), player.toBallDir, _, DSS_FLAG),
	Tier     = task.goCmuRush(PICK_POS(3), player.toBallDir, _, DSS_FLAG),
	Breaker  = DefendTask(5),
    Special  = DefendTask(4),
    Defender = DefendTask(3),
    Fronter  = DefendTask(2),
	Center   = DefendTask(1),
    Goalie   = task.zgoalie(),
    match    = "{LRDFCBSAMT}"
},

["prepareDirect"] = {
    switch = function()
        -- if bufcnt(true, HOLDING_CNT, 5*param.frameRate) and bufcnt(player.toPointDist("Receiver", TARGET_POS) < 1200,10,5*param.frameRate) then
        if math.abs(player.toPointDir(SHOOT_POS(), "Leader") - player.dir("Leader")) < 0.15 then
            return "directShoot"
        end
        if cond.isGameOn() then
            lock_substitute = false
            return "exit"
        end
        Debug()
    end,
	Leader   = task.staticGetBall(SHOOT_POS, false, flag.free_kick + flag.allow_dss + flag.our_ball_placement),
    Receiver = task.goCmuRush(TARGET_POS, player.toBallDir, _, DSS_FLAG),
    Assister = task.goCmuRush(PICK_POS(3), player.toBallDir, _, DSS_FLAG),
	Middle   = task.goCmuRush(PICK_POS(1), player.toBallDir, _, DSS_FLAG),
	Tier     = task.goCmuRush(PICK_POS(2), player.toBallDir, _, DSS_FLAG),
	Breaker  = DefendTask(5),
    Special  = DefendTask(4),
    Defender = DefendTask(3),
    Fronter  = DefendTask(2),
	Center   = DefendTask(1),
	Goalie   = task.zgoalie(),
	match    = "{LRDFCBSAMT}"
},

["directShoot"] = {
    switch = function()
        if player.kickBall("Leader") or bufcnt(true, 5*param.frameRate) then
            lock_substitute = false
            return "exit"
        end
        --Debug()
    end,
    Leader   = task.zget(SHOOT_POS, _, SHOOT_VEL, flag.kick + flag.safe + flag.norush + flag.force_kick),    Receiver = task.goCmuRush(TARGET_POS, player.toBallDir, _, DSS_FLAG),
    Assister = task.goCmuRush(PICK_POS(3), player.toBallDir, _, DSS_FLAG),
	Middle   = task.goCmuRush(PICK_POS(1), player.toBallDir, _, DSS_FLAG),
	Tier     = task.goCmuRush(PICK_POS(2), player.toBallDir, _, DSS_FLAG),
	Breaker  = DefendTask(5),
    Special  = DefendTask(4),
    Defender = DefendTask(3),
    Fronter  = DefendTask(2),
	Center   = DefendTask(1),
	Goalie   = task.zgoalie(),
	match    = "{LRDFCBSAMT}"
},

["Wait"] = {
    switch = function()
        -- if bufcnt(true, HOLDING_CNT, 5*param.frameRate) and bufcnt(player.toPointDist("Receiver", TARGET_POS) < 1200,10,5*param.frameRate) then
        if bufcnt(true, HOLDING_CNT, 5*param.frameRate) and player.toTargetDist("Receiver") < 1530 then
            return "Kick"
        end
        if cond.isGameOn() then
            lock_substitute = false
            return "exit"
        end
        Debug()
    end,
    Leader   = task.staticGetBall(TARGET_POS, false, flag.free_kick + flag.allow_dss + flag.our_ball_placement),
    Receiver = task.goCmuRush(TARGET_POS, player.toBallDir, _, DSS_FLAG),
    -- Assister = task.goCmuRush(PICK_POS(3), player.toBallDir, _, DSS_FLAG),
    Assister = task.continue(),
	Middle   = task.goCmuRush(PICK_POS(1), player.toBallDir, _, DSS_FLAG),
	Tier     = task.goCmuRush(PICK_POS(2), player.toBallDir, _, DSS_FLAG),
	Breaker  = DefendTask(5),
    Special  = DefendTask(4),
    Defender = DefendTask(3),
    Fronter  = DefendTask(2),
	Center   = DefendTask(1),
	Goalie   = task.zgoalie(),
	match    = "{LRDFCBSAMT}"
},

["Kick"] = {
    switch = function()
        if player.kickBall("Leader") or bufcnt(true, 5*param.frameRate) then
            return "Fix"
        end
        --Debug()
    end,
    Leader   = SHOOT_TASK(),
    Receiver = task.goCmuRush(TARGET_POS, player.toBallDir, _, DSS_FLAG),
    -- Assister = task.goCmuRush(PICK_POS(3), player.toBallDir, _, DSS_FLAG),
    Assister = task.stop(),
	Middle   = task.goCmuRush(PICK_POS(1), player.toBallDir, _, DSS_FLAG),
	Tier     = task.goCmuRush(PICK_POS(2), player.toBallDir, _, DSS_FLAG),
	Breaker  = DefendTask(5),
    Special  = DefendTask(4),
    Defender = DefendTask(3),
    Fronter  = DefendTask(2),
	Center   = DefendTask(1),
	Goalie   = task.zgoalie(),
	match    = "{LRDFCBSAMT}"
},

["Fix"] = {
    switch = function()
        if bufcnt(true, CHIP_CNT * 0.7) then
            if BREAK then
                return "Break"
            else
                return "finish"
            end
        end
        Debug()
    end,
    Leader   = task.zdrag(pos.getOtherPos(1)),
    Receiver = task.goCmuRush(TARGET_POS, player.toBallDir, _, DSS_FLAG),
    -- Assister = task.goCmuRush(PICK_POS(3), player.toBallDir, _, DSS_FLAG),
    Assister = task.continue(),
	Middle   = task.goCmuRush(PICK_POS(1), player.toBallDir, _, DSS_FLAG),
	Tier     = task.goCmuRush(PICK_POS(2), player.toBallDir, _, DSS_FLAG),
	Breaker  = DefendTask(5),
    Special  = DefendTask(4),
    Defender = DefendTask(3),
    Fronter  = DefendTask(2),
	Center   = DefendTask(1),
	Goalie   = task.zgoalie(),
	match    = "{LRDFCBSAMT}"
},

["SecondShoot"] = {
    switch = function()
        if player.kickBall("Receiver") or bufcnt(true, 2 * param.frameRate) then
            return "finish"
        end
        Debug()
    end,
    Leader   = task.zdrag(pos.getOtherPos(1)), -- task.zget(SHOOT_POS, _, SHOOT_VEL, flag.kick + flag.safe + flag.norush + flag.force_kick),
    Receiver = task.zget(SHOOT_POS, _, SHOOT_VEL, flag.kick), -- task.goCmuRush(TARGET_POS, player.toBallDir, _, DSS_FLAG),
    Assister = task.goCmuRush(FAR_POS, player.toBallDir, _, DSS_FLAG),
    Middle   = task.goCmuRush(PICK_POS(1), player.toBallDir, _, DSS_FLAG),
    Tier     = task.goCmuRush(PICK_POS(2), player.toBallDir, _, DSS_FLAG),
    Breaker  = DefendTask(5),
    Special  = DefendTask(4),
    Defender = DefendTask(3),
    Fronter  = DefendTask(2),
    Center   = DefendTask(1),
    Goalie   = task.zgoalie(),  
    match    = "{LRDFCBSAMT}"
},

["Break"] = {
    switch = function()
        debugEngine:gui_debug_msg(shoot_pos, "FREE KICK POS", 1)
        -- if bufcnt(messinew:getMessiState() == 2,30,1000) or player.kickBall("Leader") or ball.toTheirGoalDist() > 500 or bufcnt(player.toBallDist("Receiver") < 1000,10) or bufcnt(true,2000) then
        if bufcnt(messinew:getMessiState() == 2, 30, 400) or player.kickBall("Receiver") or ball.toTheirGoalDist() > 5000 then -- defend state
            return "finish"
        end
    end,
    Leader   = task.continue(),
    Receiver = task.zget(SHOOT_POS, _, SHOOT_VEL, flag.kick),  --task.zbreak(_,6300,false),  --task.zget(SHOOT_POS, _, 6300, flag.kick),
    -- Assister = DefendTask(8),
    Assister = task.continue(),
    Middle   = DefendTask(7),
    Tier     = DefendTask(6),
    Breaker  = DefendTask(5),
    Special  = DefendTask(4),
    Defender = DefendTask(3),
    Fronter  = DefendTask(2),
    Center   = DefendTask(1),
    Goalie   = task.zgoalie(),
    match    = "{LRDFCBSAMT}"
},


name = "Ref_FreeKick_Tigers",
applicable ={
	exp = "a",
	a = true
},
attribute = "attack",
timeout = 99999
}