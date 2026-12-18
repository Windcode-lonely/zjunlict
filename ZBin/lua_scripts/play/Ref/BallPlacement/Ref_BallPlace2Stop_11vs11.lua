local DSS_FLAG = flag.min_dss + flag.avoid_stop_ball_circle + flag.avoid_their_ballplacement_area
local attackerAmount = 0
local USE_SIUUU_BACK = true
local dangerDist = param.penaltyDepth * 1.414 + param.freeKickAvoidBallDist + param.playerRadius * 2
local SIDE_POS, MIDDLE_POS, INTER_POS , SIDE2_POS, INTER2_POS = pos.refStopAroundBall(true)
local blockPoint = {
	INTER_POS, SIDE_POS, MIDDLE_POS
}
local substituteNum = function ()
    return messinew:getWorstNum()
end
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
local lastMatchStr = ""
local lock_substitute = false

local generateDefendTask = function()
    defendTaskTable = {}
    matchStr = "{R}(L)"
    subStr = {"T","M","D","A","S","B","F","C"}
    -- validNum - goalie - leader
    local curindex = 1
    local dangerAmount = math.max(math.min(2+defenceSquence:dangerAmount(), vision:getValidNum()-2),0)
    local attackerAmount = math.min(2+defenceSquence:attackerAmount(), 8)
    local blockAmount = 0
    local ball2goal = ball.toOurGoalDist()
	if ball2goal > dangerDist then
		blockAmount = 3
	else
		blockAmount = 0
	end
    -- Receiver
    table.insert(defendTaskTable, task.substitution())
    -- Leader
    if cond.ballPlaceFinish() then
		BP_FINISH = true
    else
        BP_FINISH = false
	end
	if cond.ourBallPlace() and not BP_FINISH then
		debugEngine:gui_debug_msg(ball.pos()+CVector:new_local(30,30),"Fetch " .. (BP_FINISH and "T" or "F"),3)
		table.insert(defendTaskTable, task.fetchBall(ball.placementPos,_,true))
    else
        table.insert(defendTaskTable, task.goCmuRush(pos.LEADER_STOP_POS, player.toBallDir, _, DSS_FLAG))
	end
    -- back
    matchStr = matchStr.."("
    for i=1, dangerAmount do
        table.insert(defendTaskTable, backTask(dangerAmount, i))
        if curindex > 8 then
        	break
        end
        matchStr = matchStr..subStr[curindex]
        curindex = curindex +1
    end
    matchStr = matchStr..")("
    -- Blocker
    for i=1, blockAmount do
    	table.insert(defendTaskTable, task.goCmuRush(blockPoint[4-i], player.toBallDir, _, DSS_FLAG))
    	if curindex > 8 then
        	break
        end
        matchStr = matchStr..subStr[curindex]
        curindex = curindex +1
    end
    matchStr = matchStr..")("
    -- Marking
    for i=dangerAmount+1, attackerAmount do
        table.insert(defendTaskTable, task.zmarking(i-dangerAmount-1))
        if curindex > 8 then
        	break
        end
        matchStr = matchStr..subStr[curindex]
        curindex = curindex +1
    end
    matchStr = matchStr..")("
    -- Area
    local supportNum = math.min(defenceSquence:supportAmount()+attackerAmount, 8)
    for i=attackerAmount+1, supportNum do
        table.insert(defendTaskTable, task.goCmuRush(defenceSquence:getSupportPos(i-attackerAmount-1),player.toBallDir,_,DSS_FLAG))
        if curindex > 8 then
        	break
        end
        matchStr = matchStr..subStr[curindex]
        curindex = curindex +1
    end
    matchStr = matchStr..")"
    -- debugEngine:gui_debug_msg(CGeoPoint:new_local(0, -4000), matchStr)
end 

local defendMatch = function()
    debugEngine:gui_debug_msg(CGeoPoint:new_local(0, -4000), matchStr)
    return matchStr
end

local defendTask = function(index)
    return function()
        return defendTaskTable[index]
    end
end

gPlayTable.CreatePlay{

firstState = "beginning",



["beginning"] = {
    switch = function()
        if cond.isGameOn() then
            lock_substitute = false
            return "exit"
        end
        generateDefendTask()
        if lock_substitute == false then
            gRoleNum["Receiver"] = substituteNum()
            lock_substitute = true 
        end
        if lastMatchStr ~= matchStr then
            lastMatchStr = matchStr
            return "beginning"
        end
        if defenceSquence:enemyOrderChanged() then
            debugEngine:gui_debug_msg(CGeoPoint:new_local(0, -4200), "enemyOrderChanged")
            return "beginning"
        end
    end,
	Receiver = defendTask(1),
	Leader   = defendTask(2),
    Tier     = defendTask(3),
    Middle   = defendTask(4),
	Defender = defendTask(5),
    Assister = defendTask(6),
    Special  = defendTask(7),
    Breaker  = defendTask(8),
    Fronter  = defendTask(9),
    Center   = defendTask(10),
	Goalie   = task.zgoalie(),
	match    = defendMatch
},

name = "Ref_BallPlace2Stop_11vs11",
applicable ={
	exp = "a",
	a   = true
},
attribute = "defense",
timeout   = 99999
}