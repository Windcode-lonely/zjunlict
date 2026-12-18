local DSS = bit:_or(flag.allow_dss,flag.dodge_ball)--avoid_ball_and_shoot_line)
USE_ZGET = CGetSettings("MessiNew/USE_ZGET", "Bool")
local useDoubleStriker = CGetSettings("MessiNew/DOUBLE_STRIKER", "Bool")
local useSideCounter = CGetSettings("MessiNew/SIDE_COUNTER", "Bool")
local matchStr = ""
local lastmatchStr = ""
local needchangestate = false
local defendTaskTable = {}
local attackTaskTable = {}
local threat1 = CGeoPoint:new_local(param.pitchLength/2 - param.penaltyDepth - 1000, param.penaltyWidth/2)   --双前锋的位置
local threat2 = CGeoPoint:new_local(param.pitchLength/2 - param.penaltyDepth - 1000, -param.penaltyWidth/2)
local FixPos = {threat1, threat2} 


--使用helper的开关
local USE_HELPER = true

local USE_SIUUU_BACK = true
local SIUUU_CENTER = CGetSettings("ZBack/centerGuardTotal","Int")

local laststate = "initState"

local leaderNum = function ()
    return messinew:getLeaderNum()
end
local receiverNum = function ()
    return messinew:getReceiverNum()
end
local substituteNum = function ()
    return messinew:getSubstituteNum()
end

local function goaliePassPos()
    local gPos = function ()
        return messinew:goaliePassPos()
    end
    return gPos
end

local function sideCounterPos()
    local sPos = function ()
        return messinew:getSideCounterRunPos()
    end
    return sPos
end

local function getPassVel()
    local vel = function ()
        if messinew:getCanKickNow() then
            return messinew:getPassVel() * 0.96 --1.1
        end
        if not messinew:getIsFlat() then 
            return messinew:getPassVel() * 0.85
        end
        return messinew:getPassVel() * 0.95 --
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
        if not messinew:getIsFlat() then
            f = f + flag.chip
        end
        if messinew:getCanKick() then    --messinew:getCanKick()
            f = f + flag.kick
        end
        if messinew:getCanKickNow() then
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

--wang lijie add，传过来的是枚举int
local function MessiStateToString()
    local int = messinew:getMessiState()
    if int == 0 then
        return "initState"
    end
    if int == 1 then
        return "Pass"
    end
    if int == 2 then
        return "GetBall"
    end
    if int == 3 then
        return "fix"
    end
    if int == 4 then
        return "Mess"
    end
    if int == 5 then
        return "Counter"
    end
end
-- mess时候跑的接应点
local function MessPickupPos()
    local gPos = function ()
        return messinew:getPickupPos()
    end
    return gPos
end
--双前锋的位置前锋时劳塔罗的跑位点
local function LautaroRunPos()
    local lPos = function ()
        return messinew:getLautaroWaitPos()
    end
    return lPos
end

local generateDefendTask = function()
    defendTaskTable = {}
    matchStr = "{L}"
    local subStr = {"T","M","D","A","S","B","F","C"}
    local curindex = 1
    -- validNum - goalie - leader
    local supportNum = defenceSquence:supportAmount()
    local dangerAmount = math.max(math.min(2+SIUUU_CENTER+defenceSquence:dangerAmount(), vision:getValidNum()-1),0)
    local attackerAmount = math.min(2+SIUUU_CENTER+defenceSquence:attackerAmount(), 8)
    local receiverMarking = false
    -- back
    matchStr = matchStr.."("
    for i=1, dangerAmount do
        table.insert(defendTaskTable, backTask(dangerAmount, i))
        if curindex > 8 then
            break
        end
        matchStr = matchStr..subStr[curindex]
        curindex = curindex + 1
    end
    -- Marking
    for i=dangerAmount+1, attackerAmount do
        local markingNum = i-dangerAmount-1
        if receiverMarking then
            markingNum = i-dangerAmount
        end
        table.insert(defendTaskTable, task.zmarking(markingNum))
        if curindex > 8 then
            break
        end
        matchStr = matchStr..subStr[curindex]
        curindex = curindex + 1
    end
    matchStr = matchStr..")(R"
    -- Receiver
    if USE_HELPER then
        table.insert(defendTaskTable, 1, task.zhelper())
        if ball.posX() < 0 then
            receiverMarking = true
        end
        matchStr = matchStr..")("
    elseif ((getOurNum() <= 10) and attackerAmount>dangerAmount and messinew:getMessiState() == "GetBall") then
        table.insert(defendTaskTable, 1, task.zmarking("Zero"))
        attackerAmount = math.max(attackerAmount - 1, dangerAmount)
        receiverMarking = true
    else
        table.insert(defendTaskTable, 1, task.goCmuRush(pos.getReceivePos(),player.toBallDir,_,DSS))
        matchStr = matchStr..")("
    end
    if useDoubleStriker then
        table.insert(defendTaskTable, task.goCmuRush(LautaroRunPos(),player.toBallDir,_,DSS))
        if curindex > 8 then
            matchStr = matchStr..")"
            return
        end
        matchStr = matchStr..subStr[curindex]
        curindex = curindex + 1
    end
    -- Area
    for i=1, supportNum do
        table.insert(defendTaskTable, task.goCmuRush(defenceSquence:getSupportPos(i-1),player.toBallDir,_,DSS))
        if curindex > 8 then
            break
        end
        matchStr = matchStr..subStr[curindex]
        curindex = curindex + 1
    end
    matchStr = matchStr..")"
end 

local generateAttackTask = function()
    local leader = leaderNum()
    local receiver = receiverNum()
    local curindex = 1
    attackTaskTable = {}
    if leader ~= receiver and player.valid(receiver) and leader ~= gRoleNum["Goalie"] and receiver ~= gRoleNum["Goalie"] then
        if gRoleNum["Leader"] ~= leader or gRoleNum["Receiver"] ~= receiver then
            needchangestate = true
        end
        gRoleNum["Leader"] = leader
        gRoleNum["Receiver"] = receiver
        matchStr = "{LR}"
    else
        if gRoleNum["Leader"] ~= leader and leader ~= gRoleNum["Goalie"] then
            needchangestate = true
        end
        gRoleNum["Leader"] = leader
        matchStr = "{L}"
    end
    local subStr = {"T","M","D","A","S","B","F","C"}
    -- validNum - goalie - leader
    local dangerAmount = math.max(math.min(2+SIUUU_CENTER+defenceSquence:dangerAmount(), vision:getValidNum()-2),0)
    local attackerAmount = defenceSquence:attackerAmount()
    
    if attackerAmount < 2 then
        attackerAmount = 2
    else
        attackerAmount = math.min(2+attackerAmount, 8)
    end
    -- back
    matchStr = matchStr.."("
    for i=1, dangerAmount do
        table.insert(attackTaskTable, backTask(dangerAmount, i))
        if curindex > 8 then
            break
        end
        matchStr = matchStr..subStr[curindex]
        curindex = curindex + 1
    end
    if leader ~= receiver and player.valid(receiver) then
        matchStr = matchStr..")("
    else
        matchStr = matchStr..")[R]("
    end
    -- for three attacker at least
    if curindex <= 8 then
        if useDoubleStriker then
            matchStr = matchStr..subStr[curindex]
            curindex = curindex + 1
            table.insert(attackTaskTable, task.zdrag(LautaroRunPos()))
            if curindex <= 8 and (player.toPointDist("Leader", FixPos[1]) > 1000 or player.toPointDist("Receiver", FixPos[1]) > 1000) then
                matchStr = matchStr..subStr[curindex]
                curindex = curindex + 1
                -- table.insert(attackTaskTable, task.zdrag(FixPos[2]))
                table.insert(attackTaskTable, task.goCmuRush(FixPos[1], player.toBallDir,_,DSS))
            end
        else
            matchStr = matchStr..subStr[curindex]
            curindex = curindex + 1
            if MessiStateToString() == "Mess" then
                table.insert(attackTaskTable, task.zdrag(MessPickupPos()))
            else
                table.insert(attackTaskTable, task.zdrag(pos.getOtherPos(1)))
            end
        end
    end
    -- Marking
    for i=dangerAmount+1, attackerAmount do
        table.insert(attackTaskTable, task.zmarking(i-dangerAmount+1))
        if curindex > 8 then
            break
        end
        matchStr = matchStr..subStr[curindex]
        curindex = curindex + 1
    end
    matchStr = matchStr..")("
    -- attack
    for i=attackerAmount+1,8 do
        table.insert(attackTaskTable, task.zdrag(pos.getOtherPos(i-attackerAmount+1)))
        if curindex > 8 then
            break
        end
        matchStr = matchStr..subStr[curindex]
        curindex = curindex + 1
    end
    matchStr = matchStr..")"
end 

local function ourBallJumpCond()
    local state = MessiStateToString()
    local leader = leaderNum()
    local receiver = receiverNum()
    local substiute = substituteNum()
    -- local state = "GetBall"
    needchangestate = false

    if false and messinew:getNeedSubstitute() and not IS_SIMULATION then
        if gCurrentState ~= "Substitution" then
            gOurIndirectTable.rotationNum = player.getNextOnCourt()
        end
        if leader ~= receiver and player.valid(receiver) then
            if gRoleNum["Leader"] ~= leader or gRoleNum["Receiver"] ~= receiver then
                needchangestate = true
            end
            gRoleNum["Leader"] = leader
            gRoleNum["Receiver"] = receiver
        else
            if gRoleNum["Leader"] ~= leader then
                needchangestate = true
            end
            gRoleNum["Leader"] = leader
        end
        -- while gOurIndirectTable.rotationNum == leader or gOurIndirectTable.rotationNum == receiver do
        --     gOurIndirectTable.rotationNum = player.getNextOnCourt()
        -- end
        gRoleNum["Assister"] = substiute -- gOurIndirectTable.rotationNum
        debugEngine:gui_debug_msg(CGeoPoint:new_local(-3000,3000),gOurIndirectTable.rotationNum)
        state = "Substitution"
    else
        -- if getOurNum() <= 7 then    --少车时的特殊脚本
        --     state = "GetBall"
        -- end
        if state == "Pass" or state == "Mess" or state == "Counter" then
            generateAttackTask()
            if matchStr ~= lastmatchStr then
                lastmatchStr = matchStr
                needchangestate = true
            end
            if defenceSquence:enemyOrderChanged() then
                needchangestate = true
            end
        elseif state == "GetBall" then
            generateDefendTask()  
            if gRoleNum["Leader"] ~= leader and leader ~= gRoleNum["Goalie"] then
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
    -- return function()
    --     if MessiStateToString() == "fix" then
    --         return task.goCmuRush(messinew:getLeaderWaitPos(),player.toBallDir,_,DSS)
    --     end
    --     if USE_ZGET then
    --         return task.zget(pos.getPassPos(), _, getPassVel(), getFlag())
    --     elseif ball.inOurPenaltyCheck(0) and ball.velMod() < 100 then
    --         return task.zdrag(messinew:goaliePassPos())
    --     else
    --         return task.zattackNew(pos.getPassPos(), _, getPassVel(), getFlag())  --task.zattackNew(pos.getPassPos(), _, getPassVel(), getFlag())
    --     end
    -- end
    return function ()
        return task.gamepadControl(0)
    end
end

local function receiverTask (p,F)
    return function ()
        if MessiStateToString() == "fix" then
            return task.goCmuRush(messinew:getReceiverPos(),player.toBallDir,_,DSS)
        end
        if MessiStateToString() == "Counter" then
            return task.goCmuRush(sideCounterPos(),player.toBallDir,_,DSS)
        end
        if MessiStateToString() == "GetBall" and USE_HELPER then
            return task.zhelper()
        elseif MessiStateToString() == "GetBall"  then
            return task.goCmuRush(messinew:getReceiverPos(),player.toBallDir,_,DSS)
        elseif (getOurNum() <= 10) and MessiStateToString() == "GetBall" then 
           return task.zmarking("Zero",_,getAttackerNum(0))
        else
            return task.goCmuRush(messinew:getReceiverPos(),player.toBallDir,_,DSS) --return task.zdrag(messinew:getReceiverPos())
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


gPlayTable.CreatePlay{

firstState = "GetBall",

["stop"] = {
    switch = function ()

    end,
    Leader   = task.stop(),
    Receiver = task.stop(),
    Goalie   = task.stop(),
    match    = "[LR]"
},

["initState"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = task.zget(),
    Reciever = task.zdrag(pos.getOtherPos(6)),
    Goalie   = task.zgoalie(),
    match    = "[L][R]"
},

["Substitution"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = function ()
        local leader = leaderNum()
        local receiver = receiverNum()
        if leader ~= receiver and player.valid(receiver) then 
            return  "{LR}"
        else 
            return "{L}[R]"
        end
    end,
},

["GetBall"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = defendTask(1),
    Goalie   = task.zgoalie(goaliePassPos(), 4000),
    match    = getMatch,
},

["Pass"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    Goalie   = task.zgoalie(goaliePassPos(), 4000),
    match    = getMatch,
},

["Mess"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    Goalie   = task.zgoalie(goaliePassPos(), 4000),
    match    = getMatch,
},

["Counter"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(), --task.zget(sideCounterPos(), _, getPassVel(), getFlag()),
    Receiver = receiverTask(),
    Goalie   = task.zgoalie(goaliePassPos(), 4000),
    match    = "{LR}", --"{LATR}(CMD)[FBS]",
},

["fix"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    Goalie   = task.zgoalie(goaliePassPos(), 5000),
    match    = getMatch,
},

name = "GamepadPlay3vs3",
applicable ={
    exp = "A",
    A = true
},
attribute = "attack",
timeout = 99999
}