local STOP_POS = pos.LEADER_STOP_POS
local WAIT_POS1 = CGeoPoint:new_local(0, 500)
local WAIT_POS2 = CGeoPoint:new_local(0, -500)
local SIDE_POS, MIDDLE_POS, INTER_POS , SIDE2_POS, INTER2_POS = pos.refStopAroundBall()
local DSS_FLAG = flag.dodge_ball+flag.min_dss+flag.free_kick
local DSS_FLAG2 = flag.avoid_stop_ball_circle+flag.free_kick
local substitution_pos = CGeoPoint:new_local(0, -param.pitchWidth / 2 + 100)
local blockPoint = {
	INTER_POS, SIDE_POS, MIDDLE_POS
}
local USE_SIUUU_BACK = true
local SIUUU_CENTER = CGetSettings("ZBack/centerGuardTotal","Int")
local substituteNum = function ()
    return messinew:getWorstNum()
end
local lock_substitute = false

function getAttackerNum(i)
    return function ()
        return defenceSquence:getAttackNum(i)
    end
end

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
    -- if lock_substitute == false then
    gRoleNum["Leader"] = substituteNum()
        -- lock_substitute = true 
    -- end
    subStr = {"T","M","D","A","S","B","F","C","R"}
    -- validNum - leader
    local curindex = 1
    local dangerAmount = math.max(math.min(2+SIUUU_CENTER+defenceSquence:dangerAmount(), vision:getValidNum()-1),0)
    local attackerAmount = math.min(2+SIUUU_CENTER+defenceSquence:attackerAmount(), 8)
    local supportNum = defenceSquence:supportAmount()
    local blockAmount = 0
    local ball2goal = ball.inOurPenaltyCheck(param.freeKickAvoidBallDist + param.playerRadius * 4)
    if ball2goal == false then
        blockAmount = 3
    else
        blockAmount = 0
    end
    -- back
    matchStr = matchStr.."{L}("
    for i=1, dangerAmount do
        table.insert(defendTaskTable, backTask(dangerAmount, i))
        if curindex > 9 then
            break
        end
        matchStr = matchStr..subStr[curindex]
        curindex = curindex +1
    end
    matchStr = matchStr..")("
    table.insert(defendTaskTable, task.goCmuRush(blockPoint[3], player.toBallDir, _, DSS_FLAG))
    if curindex <= 9 then
        matchStr = matchStr..subStr[curindex]
        curindex = curindex +1
    end
    matchStr = matchStr..")("
    -- Marking
    for i=dangerAmount+1, attackerAmount do
        local markingNum = defenceSquence:getAttackNum(i-dangerAmount-1)
        if ball.toEnemyDist(markingNum) > param.freeKickAvoidBallDist + param.playerRadius * 4 then
            table.insert(defendTaskTable, task.zmarking(i-dangerAmount-1))
            if curindex > 9 then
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
        if curindex > 9 then
            break
        end
        matchStr = matchStr..subStr[curindex]
        curindex = curindex +1
    end
    matchStr = matchStr..")("
    -- Area
    for i=1, supportNum do
        table.insert(defendTaskTable, task.goCmuRush(defenceSquence:getSupportPos(i-1),player.toBallDir,_,DSS))
        if curindex > 9 then
            break
        end
        matchStr = matchStr..subStr[curindex]
        curindex = curindex +1
    end
    matchStr = matchStr..")"
    if gCurrentState == "Substitution" then
        table.insert(defendTaskTable, 10, task.substitution())
    end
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

firstState = "beginning",

["beginning"] = {
	switch = function()
		if vision:getValidNum() < 6 then
			return "attacker"
		end
		generateDefendTask()
		-- gOurIndirectTable.rotationNum = player.getNextOnCourt()
		return "Substitution"
	end,
    Tier     = stopTask(1),
    Middle   = stopTask(2),
    Defender = stopTask(3),
    Assister = stopTask(4),
    Special  = stopTask(5),
    Breaker  = stopTask(6),
    Fronter  = stopTask(7),
    Center   = stopTask(8),
    Receiver = stopTask(9),
	Leader   = stopTask(10),
	Goalie   = task.zgoalie(),
	match    = defendMatch
},

["Substitution"] = {
	switch = function()
		if cond.isGameOn() then
            lock_substitute = false
			return "finish"
		end
		generateDefendTask()
		 -- gOurIndirectTable.rotationNum
		debugEngine:gui_debug_msg(CGeoPoint:new_local(-500, -4000), string.format("%d, %d",gRoleNum["Leader"], substituteNum()))
        if bufcnt(player.pos(substituteNum()):dist(substitution_pos) < 200, 3 * param.frameRate) or substituteNum() == -1 then
            return "attacker"
        end
    end,
    Tier     = stopTask(1),
    Middle   = stopTask(2),
    Defender = stopTask(3),
	Assister = stopTask(4),
    Special  = stopTask(5),
    Breaker  = stopTask(6),
    Fronter  = stopTask(7),
    Center   = stopTask(8),
    Receiver = stopTask(9),
    Leader   = stopTask(10),
    Goalie   = task.zgoalie(),
    match    = defendMatch
},

["attacker"] = {
	switch   = function()
        if cond.isGameOn() then
            lock_substitute = false
            return "finish"
        end
        generateDefendTask()
        if lastMatchStr ~= matchStr then
        	lastMatchStr = matchStr
        	return "attacker"
        end
        if defenceSquence:enemyOrderChanged() then
        	debugEngine:gui_debug_msg(CGeoPoint:new_local(0, -4200), "enemyOrderChanged")
        	return "attacker"
        end
    end,
    Tier     = stopTask(1),
    Middle   = stopTask(2),
    Defender = stopTask(3),
    Assister = stopTask(4),
    Special  = stopTask(5),
    Breaker  = stopTask(6),
    Fronter  = stopTask(7),
    Center   = stopTask(8),
    Receiver = stopTask(9),
	Leader   = stopTask(10),
	Goalie   = task.zgoalie(),
	match    = defendMatch
},

name = "Ref_StopZMarking_11vs11",
applicable ={
	exp = "a",
	a   = true
},
attribute = "defense",
timeout   = 99999
}