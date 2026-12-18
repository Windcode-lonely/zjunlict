local STOP_POS = pos.LEADER_STOP_POS
local SIDE_POS, MIDDLE_POS, INTER_POS , SIDE2_POS, INTER2_POS = pos.refStopAroundBall()
local DSS_FLAG = flag.dodge_ball+flag.min_dss+flag.free_kick
local blockPoint = {
	INTER_POS, SIDE_POS, MIDDLE_POS
}
local USE_SIUUU_BACK = true

local function backTask(total, num)
    if USE_SIUUU_BACK then
        return task.siuuuBack(total, num)
    else
        return task.zback(total, num)
    end
end

local defendTaskTable = {}
local matchStr = ""
local lastMatchStr = ""
local generateDefendTask = function()
    defendTaskTable = {}
    matchStr = ""
    subStr = {"T","M","D","A","S","B","F"}
    -- validNum - leader
    local curindex = 1
    local dangerAmount = math.max(math.min(2+defenceSquence:dangerAmount(), vision:getValidNum()-1),0)
    local attackerAmount = math.min(2+defenceSquence:attackerAmount(), 5)
    local blockAmount = 0
    local ball2goal = ball.inOurPenaltyCheck(param.freeKickAvoidBallDist + param.playerRadius * 4)
    if ball2goal == false then
        blockAmount = 3
    else
        blockAmount = 0
    end
    -- back
    matchStr = matchStr.."("
    for i=1, dangerAmount do
        table.insert(defendTaskTable, backTask(dangerAmount, i))
        if curindex > 7 then
            break
        end
        matchStr = matchStr..subStr[curindex]
        curindex = curindex +1
    end
    matchStr = matchStr..")("
    table.insert(defendTaskTable, task.goCmuRush(blockPoint[3], player.toBallDir, _, DSS_FLAG))
    if curindex <= 7 then
        matchStr = matchStr..subStr[curindex]
        curindex = curindex +1
    end
    matchStr = matchStr..")("
    -- Marking
    for i=dangerAmount+1, attackerAmount do
        local markingNum = defenceSquence:getAttackNum(i-dangerAmount-1)
        if ball.toEnemyDist(markingNum) > param.freeKickAvoidBallDist + param.playerRadius * 4 then
            table.insert(defendTaskTable, task.zmarking(i-dangerAmount-1))
            if curindex > 7 then
                break
            end
            matchStr = matchStr..subStr[curindex]
            curindex = curindex +1
        end
    end
    matchStr = matchStr..")("
    -- Blocker
    for i=2, blockAmount do
        table.insert(defendTaskTable, task.goCmuRush(blockPoint[4-i], player.toBallDir, _, DSS_FLAG))
        if curindex > 7 then
            break
        end
        matchStr = matchStr..subStr[curindex]
        curindex = curindex +1
    end
    matchStr = matchStr..")("
    -- Area
    local supportNum = math.min(defenceSquence:supportAmount()+attackerAmount, 8)
    for i=attackerAmount+1, supportNum do
        table.insert(defendTaskTable, task.goCmuRush(defenceSquence:getSupportPos(i-attackerAmount-1),player.toBallDir,_,DSS))
        if curindex > 7 then
            break
        end
        matchStr = matchStr..subStr[curindex]
        curindex = curindex +1
    end
    matchStr = matchStr..")"
    debugEngine:gui_debug_msg(CGeoPoint:new_local(0, -4000), matchStr)
end 

local defendMatch = function()
    return matchStr
end

local stopTask = function(index)
    return function()
        return defendTaskTable[index]
    end
end

gPlayTable.CreatePlay{

firstState = "marking",

["marking"] = {
	switch   = function()
        if cond.isGameOn() then
            return "finish"
        end
        generateDefendTask()
        if lastMatchStr ~= matchStr then
        	lastMatchStr = matchStr
        	return "marking"
        end
        if defenceSquence:enemyOrderChanged() then
        	debugEngine:gui_debug_msg(CGeoPoint:new_local(0, -4200), "enemyOrderChanged")
        	return "marking"
        end
    end,
    Tier     = stopTask(1),
    Middle   = stopTask(2),
    Defender = stopTask(3),
    Assister = stopTask(4),
    Special  = stopTask(5),
    Breaker  = stopTask(6),
    Fronter  = stopTask(7),
	Goalie   = task.zgoalie(),
	match    = defendMatch
},

name = "Ref_StopZMarking_8vs8",
applicable ={
	exp = "a",
	a   = true
},
attribute = "defense",
timeout   = 99999
}