-- -- wang lijie test messinewdecision here
-- -- match rule:
-- -- {}  no match and keep the original role
-- -- []  match and change the role every time+
-- -- ()  match when state is changed
-- local FreekickPassPos = CGeoPoint:new_local(3000,3000)
-- local FreekickWaitPos = CGeoPoint:new_local(0,0)

-- -- local function getInfoFromNewMessi()
-- --     FreekickWaitPos = messinew:freeKickWaitPos()
-- --     FreekickPassPos = messinew:freekickPos()
-- -- end

-- gPlayTable.CreatePlay{      

--     firstState = "Gowaitpos",
    
--     ["Gowaitpos"] = {
--         FreekickWaitPos = messinew:freeKickWaitPos(),
--         messinew:showDebug(),
--         switch = function()
--             if bufcnt(player.toTargetDist('Leader')<10, 10) then
--                 return "GoPassPos"
--             end
--         end,
--         --Kicker = task.goCmuRush(FreekickWaitPos,0),
--         Leader = task.goCmuRush(FreekickWaitPos,0),
--         match = "{L}"
--     },
    
--     ["GoPassPos"] = {
--         FreekickPassPos = messinew:freeKickPos(),
--         switch = function()
--             if bufcnt(player.toTargetDist('Leader')<10, 10) then
--                 return "Gowaitpos"
--             end
--         end,
--         --Kicker = task.goCmuRush(FreekickPassPos,0),
--         Leader = task.goCmuRush(FreekickPassPos,0),
--         match = "{L}"
--     },
    
--     ["shoot"] = {
--         Kicker = task.shoot(),
--         match = ""
--     },
--     name = "TestNewMessi",
--     applicable ={
--         exp = "a",

--         a = true
--     },
--     attribute = "attack",
--     timeout = 99999
--     }


 
-- -- gPlayTable.CreatePlay{      

-- -- firstState = "Gowaitpos",

-- -- ["Gowaitpos"] = {
    
-- --     switch = function()
-- --         FreekickWaitPos = messinew:freeKickWaitPos()
-- --         if bufcnt(player.toTargetDist('Leader')<10, 10) then
-- --             return "GoPassPos"
-- --         end
-- --     end,
-- --     --Kicker = task.goCmuRush(FreekickWaitPos,0),
-- --     Leader = task.goCmuRush(FreekickWaitPos,0),
-- --     match = "{L}"
-- -- },

-- -- ["GoPassPos"] = {
-- --     FreekickPassPos = messinew:freeKickPos(),
-- --     switch = function()
-- --         if bufcnt(player.toTargetDist('Leader')<10, 10) then
-- --             return "Gowaitpos"
-- --         end
-- --     end,
-- --     --Kicker = task.goCmuRush(FreekickPassPos,0),
-- --     Leader = task.goCmuRush(FreekickPassPos,0),
-- --     match = "{L}"
-- -- },

-- -- ["shoot"] = {
-- --     Kicker = task.shoot(),
-- --     match = ""
-- -- },
-- -- name = "TestNewMessi",
-- -- applicable ={
-- -- 	exp = "a",
-- -- 	a = true
-- -- },
-- -- attribute = "attack",
-- -- timeout = 99999
-- -- }

local DSS = bit:_or(flag.allow_dss,flag.dodge_ball)--avoid_ball_and_shoot_line)
USE_ZGET = CGetSettings("Messi/USE_ZGET", "Bool")
local QUICK_PASS = CGetSettings("Messi/QUICK_PASS", "Bool")
local matchStr = ""
local lastmatchStr = ""
local needchangestate = false
local defendTaskTable = {}
local attackTaskTable = {}
local threat1 = CGeoPoint:new_local(param.pitchLength/2 - param.penaltyDepth - 1000, param.penaltyWidth/2)
local threat2 = CGeoPoint:new_local(param.pitchLength/2 - param.penaltyDepth - 1000, -param.penaltyWidth/2)
local FixPos = {threat1, threat2} 

--大巴防守开关
local BUSDEFENSE = false

--使用helper的开关
local USE_HELPER = true

local USE_SIUUU_BACK = true
local SIUUU_CENTER = CGetSettings("ZBack/centerGuardTotal","Int")

--进攻防守测试开关，比赛不！！！要！！！开！！！
local ATTACK_TEST = false
local DEFEND_TEST = false

local laststate = "initState"
local attackerAmount = defenceSquence:attackerAmount()

local leaderNum = function ()
    return messinew:getLeaderNum()   --messi:leaderNum()
end
local receiverNum = function ()
    return messinew:getReceiverNum() --messi:receiverNum() 
end

local function getPassPos()
    local rPos = function ()
        return messinew:getTarget()         --messi:passPos()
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
            return messinew:getPassVel()    --messi:passVel()
        end
        if not messinew:getIsFlat() then   --bool getIsFlat()  messi:needChip()
            return messinew:getPassVel() * 1.0
        end

        return messinew:getPassVel() * 1.0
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
    elseif ((getOurNum() <= 10 or BUSDEFENSE == 1) and attackerAmount>dangerAmount and messi:nextState() == "GetBall") or DEFEND_TEST then
        table.insert(defendTaskTable, 1, task.zmarking("Zero"))
        attackerAmount = math.max(attackerAmount - 1, dangerAmount)
        receiverMarking = true
    else
        table.insert(defendTaskTable, 1, task.goCmuRush(pos.getReceivePos(),player.toBallDir,_,DSS))
        matchStr = matchStr..")("
    end
    if QUICK_PASS then
        table.insert(defendTaskTable, task.goCmuRush(threat1,player.toBallDir,_,DSS))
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
        if QUICK_PASS then
            if player.toPointDist("Leader", FixPos[1]) > 1000 or player.toPointDist("Receiver", FixPos[1]) > 1000 then
                matchStr = matchStr..subStr[curindex]
                curindex = curindex + 1
                table.insert(attackTaskTable, task.zdrag(FixPos[1]))
            end
            if curindex <= 8 and (player.toPointDist("Leader", FixPos[1]) > 1000 or player.toPointDist("Receiver", FixPos[1]) > 1000) then
                matchStr = matchStr..subStr[curindex]
                curindex = curindex + 1
                table.insert(attackTaskTable, task.zdrag(FixPos[2]))
            end
        else
            matchStr = matchStr..subStr[curindex]
            curindex = curindex + 1
            table.insert(attackTaskTable, task.zdrag(pos.getOtherPos(1)))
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
    elseif BUSDEFENSE then
        if gRoleNum["Leader"] ~= leader then
            gRoleNum["Leader"] = leader
            needchangestate = true
        end
        state = "BusDefense"
    elseif messi:needSubstitute() then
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
        while gOurIndirectTable.rotationNum == leader or gOurIndirectTable.rotationNum == receiver do
            gOurIndirectTable.rotationNum = player.getNextOnCourt()
        end
        gRoleNum["Assister"] = gOurIndirectTable.rotationNum
        debugEngine:gui_debug_msg(CGeoPoint:new_local(-3000,3000),gOurIndirectTable.rotationNum)
        state = "Substitution"
    else
        -- if getOurNum() <= 7 then    --少车时的特殊脚本
        --     state = "GetBall"
        -- end
        if DEFEND_TEST then
            state = "GetBall"
        end
        if state == "Pass" then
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
    return function()
        if messi:nextState() == "fix" then
            return task.goCmuRush(pos.getLeaderWaitPos(),player.toBallDir,_,DSS)
        end
        if USE_ZGET then
            return task.zget(pos.getPassPos(), _, getPassVel(), getFlag())
        elseif ball.inOurPenaltyCheck(0) and ball.velMod() < 100 then
            return task.zdrag(messinew:goaliePassPos())
        else
            return task.zattack(pos.getPassPos(), _, getPassVel(), getFlag())
        end
    end
end

local function receiverTask (p,F)
    return function ()
        if messi:nextState() == "fix" then
            return task.goCmuRush(pos.getOtherPos(6),player.toBallDir,_,DSS)
        end
        if messi:nextState() == "GetBall" and USE_HELPER and not ATTACK_TEST then
            return task.zhelper()
        elseif (getOurNum() <= 10 or BUSDEFENSE == 1) and messi:nextState() == "GetBall" and not ATTACK_TEST then 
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
    Fronter  = task.stop(),
    Center   = task.stop(),
    Tier     = task.stop(),
    Middle   = task.stop(),
    Defender = task.stop(),   
    Goalie   = task.stop(),
    match    = "[LRASBFCTMD]"
},

["initState"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = task.zget(),
    Reciever = task.zdrag(pos.getOtherPos(6)),
    Assister = task.zdrag(pos.getOtherPos(5)),
    Special  = task.zdrag(pos.getOtherPos(4)),
    Breaker  = task.zdrag(pos.getOtherPos(3)),
    Fronter  = task.zdrag(pos.getOtherPos(2)),
    Center   = task.zdrag(pos.getOtherPos(1)),
    Tier     = backTask(3,1),
    Middle   = backTask(3,2),
    Defender = backTask(3,3),
    Goalie   = task.zgoalie(),
    match    = "[L][R][ASBFCTMD]"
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
    Fronter  = defendTask(8),
    Center   = defendTask(9),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = defendTestMatch,
},

["Substitution"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    Assister = task.substitution(),
    Special  = task.zdrag(pos.getOtherPos(3)),
    Breaker  = task.zdrag(pos.getOtherPos(2)),
    Fronter  = task.zdrag(pos.getOtherPos(1)),
    Center   = backTask(4,4),
    Tier     = backTask(4,3),
    Middle   = backTask(4,2),
    Defender = backTask(4,1),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = function ()
        local leader = leaderNum()
        local receiver = receiverNum()
        if leader ~= receiver and player.valid(receiver) then 
            return  "{LRA}(CTMD)[FBS]"
        else 
            return "{LA}(CTMD)[RFBS]"
        end
    end,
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
    Breaker  = defendTask(7),
    Fronter  = defendTask(8),
    Center   = defendTask(9),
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
    Breaker  = attackTask(6),
    Fronter  = attackTask(7),
    Center   = attackTask(8),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = getMatch,
},

["BusDefense"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    Assister = task.zmarking("First",_,getAttackerNum(1)),
    Special  = task.zmarking("Second",_,getAttackerNum(2)),
    Breaker  = task.zback(6,6),
    Fronter  = task.zback(6,5),
    Center   = task.zback(6,4),
    Tier     = task.zback(6,3),
    Middle   = task.zback(6,2),
    Defender = task.zback(6,1),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = "{L}[BFCTMD][RAS]"
},

name = "TestNewMessi",
applicable ={
    exp = "A",
    A = true
},
attribute = "attack",
timeout = 99999
}