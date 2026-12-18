local DSS = bit:_or(flag.allow_dss,flag.dodge_ball)--avoid_ball_and_shoot_line)
USE_ZGET = CGetSettings("Messi/USE_ZGET", "Bool")
local matchStr = ""
local lastmatchStr = ""
local needchangestate = false
local defendTaskTable = {}
local attackTaskTable = {}

--大巴防守开关
local BUSDEFENSE = false

--使用helper的开关
local USE_HELPER = false

local USE_SIUUU_BACK = true

--进攻防守测试开关，比赛不！！！要！！！开！！！
local ATTACK_TEST = false
local DEFEND_TEST = false

local laststate = "initState"
local attackerAmount = defenceSquence:attackerAmount()

local leaderNum = function ()
    return messi:leaderNum()
end
local receiverNum = function ()
    return messi:receiverNum()
end

local function getPassPos()
    local rPos = function ()
        return messi:passPos()
    end
    return rPos
end

local function goaliePassPos()
    local gPos = function ()
        return messi:goaliePassPos()
    end
    return gPos
end

local function getPassVel()
    local vel = function ()
        if messi:kickNow() then
            return messi:passVel()
        end
        if messi:needChip() then 
            return messi:passVel() * 0.87
        end

        return messi:passVel() * 0.98
    end
    return vel
end

local function getAttackerNum(i)
    return function ()
        return defenceSquence:getAttackNum(i)
    end
end

local function getOurNum()
    return vision:getValidNum()
end

local function getFlag()
    local flag = function ()
        local f = flag.dribble + flag.safe + flag.rush
        if messi:needChip() then
            f = f + flag.chip
        end
        if messi:needKick() then
            f = f + flag.kick
        end
        if messi:kickNow() then
            f = f + flag.force_kick
        end
        return f
    end
    return flag
end

local function backTask(total, num)
    if USE_SIUUU_BACK then
        return task.siuuuBack(total, num)
    else
        return task.zback(total, num)
    end
end

local generateDefendTask = function()
    defendTaskTable = {}
    matchStr = "{L}"
    local curindex = 1
    local subStr = {"T","M","D","A","S"}
    -- validNum - goalie - leader
    local dangerAmount = math.max(math.min(2+defenceSquence:dangerAmount(), vision:getValidNum()-2),0)
    local attackerAmount = math.min(2+defenceSquence:attackerAmount(), 5)
    local receiverMarking = false
    -- back
    matchStr = matchStr.."("
    for i=1, dangerAmount do
        table.insert(defendTaskTable, backTask(dangerAmount, i))
        if curindex > 5 then
            break
        end
        matchStr = matchStr..subStr[i]
        curindex = curindex + 1
    end
    matchStr = matchStr..")(R"
    -- Receiver
    if USE_HELPER then
        table.insert(defendTaskTable, 1, task.zhelper())
        matchStr = matchStr..")("
    elseif ((getOurNum() <= 6 or BUSDEFENSE == 1) and attackerAmount>dangerAmount and messi:nextState() == "GetBall") or DEFEND_TEST then
        table.insert(defendTaskTable, 1, task.zmarking("Zero"))
        attackerAmount = attackerAmount - 1
        receiverMarking = true
    else
        table.insert(defendTaskTable, 1, task.goCmuRush(pos.getReceivePos(),player.toBallDir,_,DSS))
        matchStr = matchStr..")("
    end
    -- Marking
    for i=dangerAmount+1, attackerAmount do
        local markingNum = i-dangerAmount-1
        if receiverMarking then
            markingNum = i-dangerAmount
        end
        table.insert(defendTaskTable, task.zmarking(markingNum))
        if curindex > 5 then
            break
        end
        matchStr = matchStr..subStr[i]
        curindex = curindex + 1
    end
    matchStr = matchStr..")("
    -- Area
    local supportNum = math.min(defenceSquence:supportAmount()+attackerAmount, 5)
    for i=attackerAmount+1, supportNum do
        table.insert(defendTaskTable, task.goCmuRush(defenceSquence:getSupportPos(i-attackerAmount-1),player.toBallDir,_,DSS))
        if curindex > 5 then
            break
        end
        matchStr = matchStr..subStr[i]
        curindex = curindex + 1
    end
    matchStr = matchStr..")"
end 

local generateAttackTask = function()
    local leader = leaderNum()
    local receiver = receiverNum()
    attackTaskTable = {}
    if leader ~= receiver and player.valid(receiver) then
        if gRoleNum["Leader"] ~= leader or gRoleNum["Receiver"] ~= receiver then
            needchangestate = true
        end
        gRoleNum["Leader"] = leader
        gRoleNum["Receiver"] = receiver
        matchStr = "{LR}"
    else
        if gRoleNum["Leader"] ~= leader then
            needchangestate = true
        end
        gRoleNum["Leader"] = leader
        matchStr = "{L}"
    end
    local subStr = {"T","M","D","A","S"}
    -- validNum - goalie - leader
    local dangerAmount = math.max(math.min(2+defenceSquence:dangerAmount(), vision:getValidNum()-2),0)
    local attackerAmount = math.min(2+defenceSquence:attackerAmount(), 5)
    -- back
    matchStr = matchStr.."("
    for i=1, dangerAmount do
        table.insert(attackTaskTable, backTask(dangerAmount, i))
        matchStr = matchStr..subStr[i]
    end
    if leader ~= receiver and player.valid(receiver) then
        matchStr = matchStr..")("
    else
        matchStr = matchStr..")[R]("
    end
    -- Marking
    for i=dangerAmount+1, attackerAmount do
        table.insert(attackTaskTable, task.zmarking(i-dangerAmount+1))
        matchStr = matchStr..subStr[i]
    end
    matchStr = matchStr..")("
    -- attack
    for i=attackerAmount+1,5 do
        table.insert(attackTaskTable, task.zdrag(pos.getOtherPos(i-attackerAmount)))
        matchStr = matchStr..subStr[i]
    end
    matchStr = matchStr..")"
end 

local function ourBallJumpCond()
    local state = messi:nextState()
    local leader = leaderNum()
    local receiver = receiverNum()
    -- local state = "GetBall"
    needchangestate = false
    if ATTACK_TEST then
        if leader ~= receiver and player.valid(receiver) then
            gRoleNum["Leader"] = leader
            gRoleNum["Receiver"] = receiver
        else
            gRoleNum["Leader"] = leader
        end
        state = "AttackTest"
    elseif DEFEND_TEST then
        generateDefendTask()
        state = "DefendTest"
        if gRoleNum["Leader"] ~= leader then
            gRoleNum["Leader"] = leader
            needchangestate = true
        end
        if matchStr ~= lastmatchStr then
            lastmatchStr = matchStr
            needchangestate = true
        end
        if defenceSquence:enemyOrderChanged() then
            needchangestate = true
        end
    elseif BUSDEFENSE then
        if gRoleNum["Leader"] ~= leader then
            gRoleNum["Leader"] = leader
            needchangestate = true
        end
        state = "BusDefense"
    else
        if state == "Pass" then
            generateAttackTask()
            if matchStr ~= lastmatchStr then
                lastmatchStr = matchStr
                needchangestate = true
            end
        elseif state == "GetBall" then
            generateDefendTask()  
            if gRoleNum["Leader"] ~= leader then
                gRoleNum["Leader"] = leader
                needchangestate = true
            end
            if matchStr ~= lastmatchStr then
                lastmatchStr = matchStr
                needchangestate = true
            end
            if defenceSquence:enemyOrderChanged() then
                needchangestate = true
            end
        elseif state == "fix" then
            generateAttackTask()
            if matchStr ~= lastmatchStr then
                lastmatchStr = matchStr
                needchangestate = true
            end
            state = "Pass"
        end
    end

    debugEngine:gui_debug_msg(CGeoPoint:new_local(-2000,4500), state)
    debugEngine:gui_debug_msg(CGeoPoint:new_local(-2000,4700),laststate)

    if laststate ~= state or needchangestate then
        laststate = state
        return state
    end
    
end

local function leaderTask (t, w, p, f)
    return function()
        if messi:nextState() == "fix" then
            return task.goCmuRush(pos.getLeaderWaitPos(),player.toBallDir,_,DSS)
        end
        if USE_ZGET then
            return task.zget(pos.getPassPos(), _, getPassVel(), getFlag())
        elseif ball.inOurPenaltyCheck(0) and ball.velMod() < 100 then
            return task.zdrag(messi:goaliePassPos())
        else
            return task.zattack(pos.getPassPos(), _, getPassVel(), getFlag())
        end
    end
end

local function receiverTask (p,F)
    return function ()
        if messi:nextState() == "fix" then
            return task.goCmuRush(pos.getOtherPos(4),player.toBallDir,_,DSS)
        end
        if messi:nextState() == "GetBall" and USE_HELPER and not ATTACK_TEST then
            return task.zhelper()
        elseif (getOurNum() <= 6 or BUSDEFENSE == 1) and messi:nextState() == "GetBall" and not ATTACK_TEST then 
            return task.zmarking("Zero",_,getAttackerNum(0))
        else
            return task.goCmuRush(pos.getReceivePos(),player.toBallDir,_,DSS)
        end
    end
end

local getMatch = function()
    debugEngine:gui_debug_msg(CGeoPoint:new_local(0, -4000), matchStr)
    return matchStr
end

local defendTask = function(index)
    return function()
        return defendTaskTable[index]
    end
end

local attackTask = function(index)
    return function()
        return attackTaskTable[index]
    end
end

local defendTestMatch = function()
    debugEngine:gui_debug_msg(CGeoPoint:new_local(0, -4000), matchStr:sub(4))
    return matchStr:sub(4)
end

gPlayTable.CreatePlay{

firstState = "GetBall",

["stop"] = {
    switch = function ()

    end,
    Leader   = task.stop(),
    Receiver = task.stop(),
    Assister = task.stop(),
    Special  = task.stop(),
    Breaker  = task.stop(),
    Middle   = task.stop(),
    Defender = task.stop(),   
    Goalie   = task.stop(),
    match    = "[LRASBMD]"
},

["initState"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = task.zget(),
    Breaker  = task.zdrag(pos.getOtherPos(3)),
    Fronter  = task.zdrag(pos.getOtherPos(2)),
    Center   = task.zdrag(pos.getOtherPos(1)),
    Tier     = backTask(3,1),
    Middle   = backTask(3,2),
    Defender = backTask(3,3),
    Goalie   = task.zgoalie(),
    match    = "[L][BFCTMD]"
},

["AttackTest"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    Special  = task.zdrag(pos.getOtherPos(4)),
    Breaker  = task.zdrag(pos.getOtherPos(3)),
    Fronter  = task.zdrag(pos.getOtherPos(2)),
    Center   = task.zdrag(pos.getOtherPos(1)),
    match    = function ()
        local leader = leaderNum()
        local receiver = receiverNum()
        if leader ~= receiver and player.valid(receiver) then 
            return  "{LR}[CFBS]"
        else 
            return "{L}[R][CFBS]"
        end
    end,
},

["DefendTest"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    -- Leader   = task.stop(),
    Receiver = defendTask(1),
    Tier     = defendTask(2),
    Middle   = defendTask(3),
    Defender = defendTask(4),
    Assister = defendTask(5),
    Special  = defendTask(6),
    Breaker  = defendTask(7),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = defendTestMatch,
},

["GetBall"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = defendTask(1),
    Tier     = defendTask(2),
    Middle   = defendTask(3),
    Defender = defendTask(4),
    Assister = defendTask(5),
    Special  = defendTask(6),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = getMatch,
},

["Pass"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    Tier     = attackTask(1),
    Middle   = attackTask(2),
    Defender = attackTask(3),
    Assister = attackTask(4),
    Special  = attackTask(5),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = getMatch,
},

["BusDefense"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    Fronter  = task.zback(5,5),
    Center   = task.zback(5,4),
    Tier     = task.zback(5,3),
    Middle   = task.zback(5,2),
    Defender = task.zback(5,1),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = "{L}[FCTMD]"
},

name = "NormalPlayMessi_8vs8",
applicable ={
    exp = "A",
    A = true
},
attribute = "attack",
timeout = 99999
}