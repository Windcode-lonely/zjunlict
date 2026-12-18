--zak temp write for tech challenge
local DSS_FLAG = flag.min_dss + flag.avoid_stop_ball_circle + flag.avoid_their_ballplacement_area
local attackerAmount = 0
local USE_SIUUU_BACK = true

local SIDE_POS, MIDDLE_POS, INTER_POS , SIDE2_POS, INTER2_POS = pos.refStopAroundBall(isplace)
local blockPoint = {
	INTER_POS, SIDE_POS, MIDDLE_POS
}
local far_point = CGeoPoint:new_local(0, 0)
local SIUUU_CENTER = CGetSettings("ZBack/centerGuardTotal","Int")
local STICK_SWITCH = CGetSettings("FreeKick/stickSwitch","Bool")
local ONLY_STICK = CGetSettings("FreeKick/onlyStick","Bool")
local curindex = 1

local function backTask(total, num)
    if USE_SIUUU_BACK then
        return task.siuuuBack(total, num)
    else
        return task.zback(total, num)
    end
end

function getAttackerNum(i)
    return function ()
        return defenceSquence:getAttackNum(i)
    end
end

local BP_FINISH = false
local defendTaskTable = {}
local matchStr = ""
local matchStrDebug = ""
local lastMatchStr = ""

local generateDefendTask = function()
    local ballRefPos = ball.placementPos()
    local KICK_IN_FRONT = ballRefPos:x() < -param.pitchLength / 12.0 and true or false
    local KICK_IN_BACK = ballRefPos:x() > param.pitchLength / 12.0 and true or false
    local KICK_IN_MIDDLE_Y = math.abs(ballRefPos:y()) < param.pitchWidth / 3.0 and true or false
    defendTaskTable = {}
    matchStr = "(L)"
    matchStrDebug = "(L)"
    subStr = {"T","M","D","A","S","B","F","C","R"}
    -- validNum  - leader

    curindex = 1
    local dangerAmount = math.max(math.min(2+SIUUU_CENTER+defenceSquence:dangerAmount(), vision:getValidNum()-1),0)
    local attackerAmount = math.min(2+SIUUU_CENTER+defenceSquence:attackerAmount(), 9)
    local blockAmount = 0
    local supportNum = defenceSquence:supportAmount()
    local ball2goal = ball.inOurPenaltyCheck(param.freeKickAvoidBallDist + param.playerRadius * 4)
	-- if ball2goal == false and math.abs(ball.posX()) < param.penaltyWidth / 2.0 then
	-- 	blockAmount = 2
	-- else
	-- 	blockAmount = 0
	-- end
    -- Leader
    if cond.ballPlaceFinish() then
		BP_FINISH = true
    else
        BP_FINISH = false
	end
	if cond.ourBallPlace() and not (STOP_BALL_PLACE and BP_FINISH) then
		debugEngine:gui_debug_msg(ball.pos()+CVector:new_local(30,30),"Fetch " .. (BP_FINISH and "T" or "F"),3)
		table.insert(defendTaskTable, task.fetchBall(ball.placementPos,_,true))
    else
        table.insert(defendTaskTable, task.goCmuRush(blockPoint[3], player.toBallDir, _, DSS_FLAG))
	end
    blockAmount = KICK_IN_MIDDLE_Y and 1 or 0

    -- Far Pos
    matchStr = matchStr.."("
    matchStrDebug = matchStrDebug.."F("
    far_point = defenceSquence:getFarPoint()
    table.insert(defendTaskTable, task.goCmuRush(far_point, player.toBallDir, _, DSS_FLAG))
    debugEngine:gui_debug_msg(CGeoPoint:new_local(-1000, 2000), curindex)
    matchStr = matchStr..subStr[curindex]
    matchStrDebug = matchStrDebug..subStr[curindex]
    curindex = curindex +1
    matchStr = matchStr..")"
    matchStrDebug = matchStrDebug..")"

    -- back
    matchStr = matchStr.."("
    matchStrDebug = matchStrDebug.."B("
    if ONLY_STICK or (STICK_SWITCH and KICK_IN_FRONT) then
        local backNum = 2 -- KICK_IN_MIDDLE_Y and 4 or 2
        for i=1, backNum do
            table.insert(defendTaskTable, backTask(backNum, i))
            if curindex > 9 then
                break
            end
            matchStr = matchStr..subStr[curindex]
            matchStrDebug = matchStrDebug..subStr[curindex]
            curindex = curindex +1
        end
        matchStr = matchStr..")("
        matchStrDebug = matchStrDebug..")S("
        for i=1, dangerAmount do
            table.insert(defendTaskTable, task.goCmuRush(pos.getFreekickDefPos(i), player.toBallDir, _, DSS_FLAG))
            if curindex > 9 then
                break
            end
            matchStr = matchStr..subStr[curindex]
            matchStrDebug = matchStrDebug..subStr[curindex]
            curindex = curindex +1
        end
        matchStr = matchStr..")("
        matchStrDebug = matchStrDebug..")"
    else 
        for i=1, dangerAmount do
            table.insert(defendTaskTable, backTask(dangerAmount, i))
            if curindex > 9 then
                break
            end
            matchStr = matchStr..subStr[curindex]
            matchStrDebug = matchStrDebug..subStr[curindex]
            curindex = curindex +1
        end
        matchStr = matchStr..")("
        matchStrDebug = matchStrDebug..")"
    end
    
    -- -- Far Pos
    -- far_point = defenceSquence:getFarPoint()
    -- table.insert(defendTaskTable, task.goCmuRush(far_point, player.toBallDir, _, DSS_FLAG))
    -- debugEngine:gui_debug_msg(CGeoPoint:new_local(-1000, 2000), curindex)
    -- matchStr = matchStr..subStr[curindex]
    -- matchStrDebug = matchStrDebug..subStr[curindex]
    -- curindex = curindex +1
    -- matchStr = matchStr..")("
    -- matchStrDebug = matchStrDebug..")"

    if not(ONLY_STICK or (STICK_SWITCH and KICK_IN_FRONT)) then
        matchStrDebug = matchStrDebug.."M("
        -- Marking
        local attackerAmount_new = attackerAmount
        for i=dangerAmount+1, attackerAmount do
            local markingNum = defenceSquence:getAttackNum(i-dangerAmount-1)
            if ball.toEnemyDist(markingNum) > param.freeKickAvoidBallDist + param.playerRadius * 4 then
                table.insert(defendTaskTable, task.zmarking(i-dangerAmount-1))
                if curindex > 9 then
                    break
                end
                matchStr = matchStr..subStr[curindex]
                matchStrDebug = matchStrDebug..subStr[curindex]
                curindex = curindex +1
            else
                attackerAmount_new = attackerAmount_new - 1
            end
        end
        matchStr = matchStr..")"
        matchStrDebug = matchStrDebug..")"
    end
    -- Blocker
    for i=1, blockAmount do
    	table.insert(defendTaskTable, task.goCmuRush(blockPoint[3-i], player.toBallDir, _, DSS_FLAG))
    	if curindex > 9 then
        	break
        end
        matchStr = matchStr:sub(1,2)..subStr[curindex]..matchStr:sub(3)
        matchStrDebug = matchStrDebug:sub(1,2).."<"..subStr[curindex]..">"..matchStrDebug:sub(3)
        curindex = curindex +1
    end
    matchStr = matchStr.."("
    matchStrDebug = matchStrDebug.."A("
    -- Area
    for i=1, supportNum do
        table.insert(defendTaskTable, task.goCmuRush(defenceSquence:getSupportPos(i-1),player.toBallDir,_,DSS_FLAG))
        if curindex > 9 then
        	break
        end
        matchStr = matchStr..subStr[curindex]
        matchStrDebug = matchStrDebug..subStr[curindex]
        curindex = curindex +1
    end
    matchStr = matchStr..")"
    matchStrDebug = matchStrDebug..")"
    debugEngine:gui_debug_msg(CGeoPoint:new_local(0, -4000), matchStrDebug)
    -- debugEngine:gui_debug_msg(blockPoint[1](), "Block1")
    -- debugEngine:gui_debug_msg(blockPoint[2](), "Block2")
    -- debugEngine:gui_debug_msg(blockPoint[3](), "Block3")
end 

local defendMatch = function()
    return matchStr
end

local defendTask = function(index)
    return function()
        return defendTaskTable[index]
    end
end

local exit_flag = false

gPlayTable.CreatePlay{

firstState = "beginning",


["beginning"] = {
    switch = function()
	-- if cond.ballMoved() and not vision:getLuaRefereeMsg() == "GameStop" then
	-- 	exit_flag = true
	-- end
    -- if cond.isGameOn() then
	-- 	exit_flag = true
	-- end
    -- if bufcnt(exit_flag, 60) then   -- added by wzf temp, if bugs found, delete bufcnt
    --     exit_flag = false
    --     return "exit"
    -- end
        if bufcnt(vision:getLuaRefereeMsg() == "TheirIndirectKick", 5.5 * param.frameRate) then
            return "exit"
        end
        if (cond.ballMoved() and not vision:getLuaRefereeMsg() == "GameStop") or cond.isGameOn() then
            return "exit"
        end
        generateDefendTask()
        if lastMatchStr ~= matchStr then
            lastMatchStr = matchStr
            return "beginning"
        end
        if defenceSquence:enemyOrderChanged() then
            debugEngine:gui_debug_msg(CGeoPoint:new_local(0, -4200), "enemyOrderChanged")
            return "beginning"
        end
        debugEngine:gui_debug_msg(CGeoPoint:new_local(0, -1000), "exit_flag:" .. (exit_flag and 1 or 0))
    end,

	Leader   = defendTask(1),
	Tier     = defendTask(2),
    Middle   = defendTask(3),
    Defender = defendTask(4),
	Assister = defendTask(5),
    Special  = defendTask(6),
    Breaker  = defendTask(7),
    Fronter  = defendTask(8),
    Center   = defendTask(9),
    Receiver = defendTask(10),
	Goalie   = task.zgoalie(),
	match    = defendMatch
},

["holding"] = {
    switch = function()
        if bufcnt(true, 30) then
            return "exit"
        end
    end,
    Tier     = task.continue(),
    Leader   = task.continue(),
    Middle   = task.continue(),
    Defender = task.continue(),
    Assister = task.continue(),
    Special  = task.continue(),
    Breaker  = task.continue(),
    Fronter  = task.continue(),
    Center   = task.continue(),
    Receiver = task.continue(),
    Goalie   = task.zgoalie(),
    match    = defendMatch,   
},

name = "Ref_FreeKickDef_11vs11",
applicable ={
	exp = "a",
	a   = true
},
attribute = "defense",
timeout   = 99999
}
