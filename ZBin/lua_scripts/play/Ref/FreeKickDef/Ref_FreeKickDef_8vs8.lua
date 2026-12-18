local DSS_FLAG = flag.min_dss + flag.avoid_stop_ball_circle + flag.avoid_their_ballplacement_area
local attackerAmount = 0
local USE_SIUUU_BACK = true

local SIDE_POS, MIDDLE_POS, INTER_POS , SIDE2_POS, INTER2_POS = pos.refStopAroundBall(true)
local blockPoint = {
	INTER_POS, SIDE_POS, MIDDLE_POS
}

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

local generateDefendTask = function()
    defendTaskTable = {}
    matchStr = "(L)"
    local subStr = {"T","M","D","A","S","B"}
    -- validNum  - leader
    local curindex = 1
    local dangerAmount = math.max(math.min(2+defenceSquence:dangerAmount(), vision:getValidNum()-1),0)
    local attackerAmount = math.min(2+defenceSquence:attackerAmount(), 6)
    local supportNum = math.min(defenceSquence:supportAmount()+attackerAmount, 6)
    local blockAmount = 0
    local ball2goal = ball.inOurPenaltyCheck(param.freeKickAvoidBallDist + param.playerRadius * 4)
	if ball2goal == false and math.abs(ball.posX()) < param.penaltyWidth / 2.0 then
		blockAmount = 2
	else
		blockAmount = 0
	end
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
    -- back
    matchStr = matchStr.."("
    for i=1, dangerAmount do
        table.insert(defendTaskTable, backTask(dangerAmount, i))
        if curindex > 6 then
        	break
        end
        matchStr = matchStr..subStr[curindex]
        curindex = curindex +1
    end
    matchStr = matchStr..")("
    local attackerAmount_new = attackerAmount
    -- Marking
    for i=dangerAmount+1, attackerAmount do
        local markingNum = defenceSquence:getAttackNum(i-dangerAmount-1)
        if ball.toEnemyDist(markingNum) > param.freeKickAvoidBallDist + param.playerRadius * 4 then
            table.insert(defendTaskTable, task.zmarking(i-dangerAmount-1))
            if curindex > 6 then
                break
            end
            matchStr = matchStr..subStr[curindex]
            curindex = curindex +1
        else
            attackerAmount_new = attackerAmount_new - 1
        end
    end
    matchStr = matchStr..")"
    -- Blocker
    for i=1, blockAmount do
    	table.insert(defendTaskTable, task.goCmuRush(blockPoint[3-i], player.toBallDir, _, DSS_FLAG))
    	if curindex > 6 then
        	break
        end
        matchStr = matchStr:sub(1,2)..subStr[curindex]..matchStr:sub(3)
        curindex = curindex +1
    end
    matchStr = matchStr.."("
    -- Area
    for i=attackerAmount_new+1, supportNum do
        table.insert(defendTaskTable, task.goCmuRush(defenceSquence:getSupportPos(i-attackerAmount-1),player.toBallDir,_,DSS_FLAG))
        if curindex > 6 then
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

local defendTask = function(index)
    return function()
        return defendTaskTable[index]
    end
end

gPlayTable.CreatePlay{

firstState = "beginning",

switch = function()
	if cond.ballMoved() and not cond.isGameStop() then
		return "exit"
	end
    if cond.isGameOn() then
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
end,

["beginning"] = {
	Leader   = defendTask(1),
	Tier     = defendTask(2),
    Middle   = defendTask(3),
    Defender = defendTask(4),
	Assister = defendTask(5),
    Special  = defendTask(6),
    Breaker  = defendTask(7),
	Goalie   = task.zgoalie(),
	match    = defendMatch
},

name = "Ref_FreeKickDef_8vs8",
applicable ={
	exp = "a",
	a   = true
},
attribute = "defense",
timeout   = 99999
}