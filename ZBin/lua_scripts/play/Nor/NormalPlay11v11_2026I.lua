-- 2026 international normalplay 11v11 script

local DSS = bit:_or(flag.allow_dss,flag.dodge_ball)--avoid_ball_and_shoot_line)
local SCREEN_BLOCK_FLAG = bit:_or(flag.not_avoid_our_vehicle,flag.not_avoid_their_vehicle)
local SCREEN_BLOCK_ARRIVE_DIST = 120
local USE_SCREEN_BLOCK = CGetSettings("MessiNew/USE_SCREEN_BLOCK", "Bool")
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

local fixDefPos = {
    CGeoPoint:new_local(-param.pitchLength/2 + param.penaltyDepth + 500, param.penaltyWidth / 2  + 500),
    CGeoPoint:new_local(-param.pitchLength/2 + param.penaltyDepth + 550, 0),
    CGeoPoint:new_local(-param.pitchLength/2 + param.penaltyDepth + 500, - param.penaltyWidth / 2 - 500),
}

local fixDefPosSpare = {
    CGeoPoint:new_local(-param.pitchLength/2 + param.penaltyDepth / 2, param.penaltyWidth / 2  + 800),
    CGeoPoint:new_local(-param.pitchLength/2 + param.penaltyDepth / 2, - param.penaltyWidth / 2 - 800),
    CGeoPoint:new_local(-param.pitchLength/2 + param.penaltyDepth + 550, param.penaltyWidth / 4),
    CGeoPoint:new_local(-param.pitchLength/2 + param.penaltyDepth + 550, param.penaltyWidth / 4),
}


local ARSENAL_DEFENCE = false -- 11v11中用更多弱侧防守落点

--大巴防守开关
local BUSDEFENSE = false

--使用helper的开关
local USE_HELPER = false

local USE_SIUUU_BACK = false
local SIUUU_CENTER = CGetSettings("ZBack/centerGuardTotal","Int")

--进攻防守测试开关，比赛不！！！要！！！开！！！!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
local ATTACK_TEST = false
local DEFEND_TEST = false

-- pick-up runpos button  wang lijie add
local pickUpRun = false

local laststate = "initState"
local attackerAmount = defenceSquence:attackerAmount()

local leaderNum = function ()
    return messinew:getLeaderNum()
end
local receiverNum = function ()
    return messinew:getReceiverNum()
end
local substituteNum = function ()
    return messinew:getSubstituteNum()
end

local function getPassPos()
    local rPos = function ()
        return messinew:getTarget()
    end
    return rPos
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

local function middlePickPos()
    local mPos = function ()
        return messinew:getMiddlePickupPos()
    end
    return mPos
end

local function getPassVel()
    local vel = function ()
        if messinew:getCanKickNow() then
            return messinew:getPassVel() * (IS_SIMULATION and 1 or 0.85) --1.1
        end
        if not messinew:getIsFlat() then -- chip
            return messinew:getPassVel() * (IS_SIMULATION and 0.9 or 0.80)
        end
        return messinew:getPassVel() * (IS_SIMULATION and 1 or 0.9) --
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


local function isInCornerArea(pos, p)
    -- 确定p所在的区域
    local pY = p:y()
    local cornerX = -param.pitchLength/2 + param.penaltyDepth + 500
    
    if pY > param.penaltyWidth / 2 then
        -- p在上方角落
        return pos:x() < cornerX and pos:y() > param.penaltyWidth / 2
    elseif pY < -param.penaltyWidth / 2 then
        -- p在下方角落
        return pos:x() < cornerX and pos:y() < -param.penaltyWidth / 2
    else
        -- p在中间
        return pos:dist(p) < 1500
    end
end
local function newAreaTask(p)
    local searchRadius = 1500
    for i = 0, 15 do
        local enemy = vision:theirPlayer(i)
        if enemy and enemy:Valid() then
            local epos = enemy:Pos()
            if epos:dist(p) < searchRadius or isInCornerArea(epos, p) then
                return task.zmarking(-1, nil, i), i
            end
        end
    end
    return task.goCmuRush(p, player.toBallDir, _, DSS), nil
end


local areaTaskMiddle = {
    CGeoPoint:new_local(-param.pitchLength/2 + param.penaltyDepth + 500, 500),
    CGeoPoint:new_local(-param.pitchLength/2 + param.penaltyDepth + 500, -500)
}

local function newAreaTaskMiddle(i)
    local searchRadius = 1500
    for i = 0, 15 do
        local enemy = vision:theirPlayer(i)
        if enemy and enemy:Valid() then
            local epos = enemy:Pos()
            if epos:dist(areaTaskMiddle[i]) < searchRadius then
                return task.zmarking(-1, nil, i)
            end
        end
    end
    return task.goCmuRush(areaTaskMiddle[i], player.toBallDir, _, DSS)
end




local markedEnemy = {} -- 已经被marking的敌方数组

local function markEnemy(enemyNum) -- 标记已经被marking的敌方
    if enemyNum ~= nil and enemyNum >= 0 then
        markedEnemy[enemyNum] = true
    end
end

local function isMarked(enemyNum) -- getter
    return enemyNum ~= nil and markedEnemy[enemyNum] == true
end


local function getPotentialAttackPos()
    return CGeoPoint:new_local(1000, ball.posY())
end




local generateDefendTask = function()
    defendTaskTable = {}
    markedEnemy = {}
    matchStr = "{L}"
    local subStr = {"T","M","D","A","B","F","C"}
    local curindex = 1
    -- validNum - goalie - leader
    local supportNum = defenceSquence:supportAmount()
    local dangerAmount = math.max(math.min(2+SIUUU_CENTER+defenceSquence:dangerAmount(), vision:getValidNum()-1),0)
    local attackerAmount = math.min(2+SIUUU_CENTER+defenceSquence:attackerAmount(), 8)
    local receiverMarking = false

    -- 此处认为后卫数量不宜过多，应当分出vehicle站点
    local backNum = math.min(dangerAmount, 3)
    -- back
    matchStr = matchStr.."("
    for i=1, backNum do
        table.insert(defendTaskTable, backTask(dangerAmount, i))
        if curindex > 7 then
            break
        end
        matchStr = matchStr..subStr[curindex]
        curindex = curindex + 1
    end
    matchStr = matchStr..")("

    local skipIdx
    if ball.posY() > param.penaltyWidth / 2 and ball.posX() < -param.pitchLength / 2 + param.penaltyDepth + 1800 then
        skipIdx = 1  -- 球在上方，跳过第一个点
    elseif ball.posY() < -param.penaltyWidth / 2 and ball.posX() < -param.pitchLength / 2 + param.penaltyDepth + 1800 then
        skipIdx = 3  -- 球在下方，跳过第三个点
    else
        skipIdx = 2  -- 球在中间，跳过第二个点
    end
    -- area NEW!!!
    for i = 1, #fixDefPos do
        if i ~= skipIdx then
            local newAreaTarget = fixDefPos[i]
                if skipIdx ~= 2 then
                    newAreaTarget = CGeoPoint:new_local(newAreaTarget:x() - 1300, newAreaTarget:y())
                end
            local areaTask, enemyNum = newAreaTask(newAreaTarget)
            table.insert(defendTaskTable, areaTask)
            if enemyNum ~= nil then
                markEnemy(enemyNum)
            end
            matchStr = matchStr..subStr[curindex]
            curindex = curindex + 1
        end
    end
    matchStr = matchStr..")(R"

    -- Receiver
    if USE_HELPER then
        table.insert(defendTaskTable, 1, task.zhelper())
        if ball.posX() < 0 then
            local receiverEnemy = defenceSquence:getAttackNum(0)
            markEnemy(receiverEnemy)
            receiverMarking = true
        end
        matchStr = matchStr..")("
    elseif ((getOurNum() <= 10 or BUSDEFENSE == 1) and attackerAmount>dangerAmount and messinew:getMessiState() == "GetBall") or DEFEND_TEST then
        table.insert(defendTaskTable, 1, task.zmarking("Zero"))
        attackerAmount = math.max(attackerAmount - 1, dangerAmount)
        local receiverEnemy = defenceSquence:getAttackNum(0)
        markEnemy(receiverEnemy)
        receiverMarking = true
    else
        table.insert(defendTaskTable, 1, task.goCmuRush(pos.getReceivePos(),player.toBallDir,_,DSS))
        matchStr = matchStr..")(S"
    end

    -- New Helper (Special)
    if not USE_HELPER then -- if receiver has no helper task, then set role 'Special' as helper
        table.insert(defendTaskTable, 2, task.zhelper())
        -- matchStr = matchStr..subStr[curindex]
        matchStr = matchStr..")("
        -- curindex = curindex + 1
    end

    -- debugEngine:gui_debug_msg(CGeoPoint:new_local(0, 900), "curindex:"..curindex)
    -- Marking
    -- local realAttackNum = defenceSquence:attackerAmount()
    -- local markingPri = 0

    -- for attackIdx = 0, realAttackNum - 1 do
    --     local enemyNum = defenceSquence:getAttackNum(attackIdx)
    --     if enemyNum ~= nil and enemyNum >= 0 and not isMarked(enemyNum) and curindex < 6 then
    --         table.insert(defendTaskTable, task.zmarking(markingPri, nil, enemyNum))
    --         markEnemy(enemyNum)
    --         matchStr = matchStr .. subStr[curindex]
    --         curindex = curindex + 1
    --         markingPri = markingPri + 1
    --         -- if curindex > 6 then
    --         --     break
    --         -- end
    --     end
    -- end
    -- matchStr = matchStr..")("

    -- debugEngine:gui_debug_msg(CGeoPoint:new_local(0, 300), "markingPri:"..markingPri)
    if ARSENAL_DEFENCE then -- Area: stand in the middle
        for i=1, supportNum do
            table.insert(defendTaskTable, task.goCmuRush(newAreaTaskMiddle(i),player.toBallDir,_,DSS))
            if curindex > 7 then
                break
            end
            matchStr = matchStr..subStr[curindex]
            curindex = curindex + 1
        end

    else -- all player without task will marking
        -- local realAttackNum = defenceSquence:attackerAmount()

        -- for attackIdx = 0, (8 - curindex) do
        --     local enemyNum = defenceSquence:getAttackNum(attackIdx)
        --     if enemyNum ~= nil and enemyNum >= 0 and not isMarked(enemyNum) then
        --         table.insert(defendTaskTable, task.zmarking(markingPri, nil, enemyNum))
        --         markEnemy(enemyNum)
        --         matchStr = matchStr .. subStr[curindex]
        --         curindex = curindex + 1
        --         markingPri = markingPri + 1
        --         if curindex > 7 then
        --             break
        --         end
        --     end
        -- end

        -- local doubleMarkIdx = 0
        -- while curindex <= 7 and realAttackNum > 0 do
        --     local attackIdx = doubleMarkIdx % realAttackNum
        --     local enemyNum = defenceSquence:getAttackNum(attackIdx)
        --     if enemyNum ~= nil and enemyNum >= 0 then
        --         table.insert(defendTaskTable, task.zmarking(markingPri, nil, enemyNum))
        --         matchStr = matchStr .. subStr[curindex]
        --         curindex = curindex + 1
        --         markingPri = markingPri + 1
        --         if curindex > 7 then
        --             break
        --         end
        --     end
        --     doubleMarkIdx = doubleMarkIdx + 1
        -- end
        for i=1, 15 do
            local enemyNum = defenceSquence:getAttackNum(i)
            if enemyNum ~= nil and enemyNum >= 0 and not isMarked(enemyNum) then
                if curindex > 7 then
                    break
                end
                table.insert(defendTaskTable, task.zmarking(markingPri, nil, enemyNum))
                markEnemy(enemyNum)
                matchStr = matchStr .. subStr[curindex]
                curindex = curindex + 1
            end
        end
    end




    -- -- Area (spare)
    -- for i=1, supportNum do
    --     table.insert(defendTaskTable, task.goCmuRush(defenceSquence:getSupportPos(i-1),player.toBallDir,_,DSS))
    --     if curindex > 8 then
    --         break
    --     end
    --     matchStr = matchStr..subStr[curindex]
    --     curindex = curindex + 1
    -- end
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

local ball_vel_cnt = 0
local max_ball_vel = 0
local function get_max_ball_vel()
    ball_vel = ball.velMod()
    if ball_vel > max_ball_vel and ball_vel < 7000 then
        max_ball_vel = ball_vel
    end

    if ball_vel < 2000 then
        ball_vel_cnt = ball_vel_cnt + 1
    else
        ball_vel_cnt = 0
    end

    if ball_vel_cnt > 10 then
        max_ball_vel = 0
        ball_vel_cnt = 0
    end

    return max_ball_vel
end

local function ourBallJumpCond()
    local state = MessiStateToString()
    local leader = leaderNum()
    local receiver = receiverNum()
    local substiute = substituteNum()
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
    elseif false and messinew:getNeedSubstitute() and not IS_SIMULATION then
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
        if DEFEND_TEST then
            state = "GetBall"
        end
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

    if ATTACK_TEST then
        debugEngine:gui_debug_msg(CGeoPoint:new_local(-4000, -1000), "AT_ON!!", 19, 1, 2000, 1)
    end
    if DEFEND_TEST then
        debugEngine:gui_debug_msg(CGeoPoint:new_local(-4000, 1000), "DF_ON!!", 19, 1, 2000, 1)
    end


    debugEngine:gui_debug_msg(CGeoPoint:new_local(-2000,4500), state)
    debugEngine:gui_debug_msg(CGeoPoint:new_local(-2000,4700),laststate)

    if ATTACK_TEST then
       debugEngine:gui_debug_msg(CGeoPoint:new_local(3000, -1000), "max ball vel:" .. get_max_ball_vel())
    end

    if laststate ~= state or needchangestate then
        laststate = state
        return state
    end
    
end

local function leaderTask (t, w, p, f)
    return function()
        if MessiStateToString() == "fix" then
            return task.goCmuRush(messinew:getLeaderWaitPos(),player.toBallDir,_,DSS)
        end
        if USE_ZGET then
            return task.zget(pos.getPassPos(), _, getPassVel(), getFlag())
        elseif ball.inOurPenaltyCheck(0) and ball.velMod() < 100 then
            return task.zdrag(messinew:goaliePassPos())
        else
            return task.zattackNew(pos.getPassPos(), _, getPassVel(), getFlag())  --task.zattackNew(pos.getPassPos(), _, getPassVel(), getFlag())
        end
    end
end

local function receiverTask (p,F)
    return function ()
        if MessiStateToString() == "fix" then
            return task.goCmuRush(messinew:getReceiverPos(),player.toBallDir,_,DSS)
        end
        if USE_SCREEN_BLOCK and messinew:getScreenShootValid() then
            local screenTarget = messinew:getReceiverPos()
            debugEngine:gui_debug_x(screenTarget, 7)
            debugEngine:gui_debug_msg(screenTarget, "screen block")
            if player.toPointDist("Receiver", screenTarget) < SCREEN_BLOCK_ARRIVE_DIST then
                debugEngine:gui_debug_msg(player.pos("Receiver"), "screen hold")
                return task.stop()
            end
            return task.goCmuRush(screenTarget,player.toBallDir,_,SCREEN_BLOCK_FLAG)
        end
        if MessiStateToString() == "Counter" then
            return task.goCmuRush(sideCounterPos(),player.toBallDir,_,DSS)
        end
        if MessiStateToString() == "GetBall" and USE_HELPER and not ATTACK_TEST then
            return task.zhelper()
        elseif MessiStateToString() == "GetBall"  then
            return task.goCmuRush(messinew:getReceiverPos(),player.toBallDir,_,DSS)
        elseif (getOurNum() <= 10 or BUSDEFENSE == 1) and MessiStateToString() == "GetBall" and not ATTACK_TEST then 
           return task.zmarking("Zero",_,getAttackerNum(0))
        else
            return task.zdrag(messinew:getReceiverPos())
            -- return task.goCmuRush(messinew:getReceiverPos(),player.toBallDir,_,DSS) 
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
    Special  = defendTask(2),
    Tier     = defendTask(3),
    Middle   = defendTask(4),
    Defender = defendTask(5),
    Assister = defendTask(6),
    Breaker  = defendTask(7),
    Fronter  = defendTask(8),
    Center   = defendTask(9),
    Goalie   = task.zgoalie(goaliePassPos(), 4000),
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
    Goalie   = task.zgoalie(goaliePassPos(), 4000),
    match    = getMatch,
},

["Mess"] = {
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
    Goalie   = task.zgoalie(goaliePassPos(), 4000),
    match    = getMatch,
},

["Counter"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(), --task.zget(sideCounterPos(), _, getPassVel(), getFlag()),
    Receiver = receiverTask(),
    Tier     = task.goCmuRush(middlePickPos(), player.toBallDir,_,DSS),
    Middle   = defendTask(1),
    Defender = defendTask(2),
    Assister = defendTask(3),
    Special  = defendTask(4),
    Breaker  = defendTask(5),
    Fronter  = defendTask(6),
    Center   = defendTask(7),
    Goalie   = task.zgoalie(goaliePassPos(), 4000),
    match    = "{LR}(TMD)(ASB)(FC)", --"{LATR}(CMD)[FBS]",
},

["fix"] = {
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
    Goalie   = task.zgoalie(goaliePassPos(), 5000),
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
    Goalie   = task.zgoalie(goaliePassPos(), 5000),
    match    = "{L}[BFCTMD][RAS]"


},

name = "NormalPlay11v11_2026I",
applicable ={
    exp = "A",
    A = true
},
attribute = "attack",
timeout = 99999
}
