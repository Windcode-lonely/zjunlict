-- 2026 international normalplay 11v11 script

local DSS = bit:_or(flag.allow_dss,flag.dodge_ball)--avoid_ball_and_shoot_line)
local SCREEN_BLOCK_FLAG = bit:_or(flag.not_avoid_our_vehicle,flag.not_avoid_their_vehicle)
local SCREEN_BLOCK_ARRIVE_DIST = 120
local USE_SCREEN_BLOCK = CGetSettings("MessiNew/USE_SCREEN_BLOCK", "Bool")
USE_ZGET = CGetSettings("MessiNew/USE_ZGET", "Bool")
local useDoubleStriker = CGetSettings("MessiNew/DOUBLE_STRIKER", "Bool")
local useSideCounter = CGetSettings("MessiNew/SIDE_COUNTER", "Bool")
local TUCHEL_ATTACK_X = -param.pitchLength / 12
local TUCHEL_ATTACK_MAX_X = param.pitchLength / 4
local TUCHEL_ATTACK_FOLLOW_BALL_BUFFER = 500
local TUCHEL_ATTACK_FOLLOW_BALL_OFFSET = 1000
local TUCHEL_SIDE_Y_OFFSET = 800
local TUCHEL_SIDE_Y_INNER_OFFSET = 1500
local TUCHEL_SIDE_REGION_X_RANGE = 1200
local TUCHEL_SIDE_REGION_Y_RANGE = 1000
local TUCHEL_LINK_SUPPORT_BACK_X = 1000
local TUCHEL_LINK_SUPPORT_SIDE_Y = 900
local TUCHEL_KEEP_BACK_FRAMES = 5
local ATTACK_DRAG_MIN_X = 300
local KLOPP_RECOVER_SHAPE_X_OFFSET = 1000
local KLOPP_COUNTER_WIDE_MARK_X = -param.pitchLength / 12
local KLOPP_MODE_RECOVER_SHAPE = "RecoverShape"
local KLOPP_MODE_COUNTER_PRESS = "CounterPress"
local matchStr = ""
local lastmatchStr = ""
local needchangestate = false
local defendTaskTable = {}
local attackTaskTable = {}
local lastDefendBackNum = nil
local tuchelKeepBackFrame = 0
local tuchelSideDebug = {}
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

local USE_SIUUU_BACK = true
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
local counterPressReceiverNum = function (leader)
    local goalie = gRoleNum["Goalie"]
    local bestNum = -1
    local bestDist = 99999999
    for i = 0, param.maxPlayer - 1 do
        if i ~= leader and i ~= goalie and player.valid(i) then
            local dist = player.pos(i):dist(ball.pos())
            if dist < bestDist then
                bestDist = dist
                bestNum = i
            end
        end
    end
    if bestNum >= 0 then
        return bestNum
    end
    return receiverNum()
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
            return messinew:getPassVel() * (IS_SIMULATION and 0.85 or 0.80)
        end
        return messinew:getPassVel() * (IS_SIMULATION and 1 or 0.95) --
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
    if int == 6 then
        return "TuchelAttack"
    end
    if int == 7 then
        return "KloppDefense"
    end
end
-- mess时候跑的接应点
local function MessPickupPos()
    local gPos = function ()
        return messinew:getPickupPos()
    end
    return gPos
end

local function frontHalfOtherPos(i)
    local gPos = function ()
        local target = messinew:getOtherPos(i)
        if target:x() < ATTACK_DRAG_MIN_X then
            return CGeoPoint:new_local(ATTACK_DRAG_MIN_X, target:y())
        end
        return target
    end
    return gPos
end

local function kloppRecoverShapePos(i)
    local gPos = function ()
        local target = fixDefPos[i]
        return CGeoPoint:new_local(target:x() + KLOPP_RECOVER_SHAPE_X_OFFSET, target:y())
    end
    return gPos
end

local function tuchelSideAttackPos(i)
    local gPos = function ()
        local baseY = fixDefPos[i]:y()
        local sideY = baseY > 0 and baseY + TUCHEL_SIDE_Y_OFFSET or baseY - TUCHEL_SIDE_Y_OFFSET
        if ball.posY() > param.pitchWidth / 6 and baseY < 0 then
            sideY = -(math.abs(baseY) - TUCHEL_SIDE_Y_INNER_OFFSET)
        elseif ball.posY() < -param.pitchWidth / 6 and baseY > 0 then
            sideY = math.abs(baseY) - TUCHEL_SIDE_Y_INNER_OFFSET
        end
        local sideX = TUCHEL_ATTACK_X
        if ball.posX() > TUCHEL_ATTACK_X - TUCHEL_ATTACK_FOLLOW_BALL_BUFFER then
            sideX = math.min(ball.posX() + TUCHEL_ATTACK_FOLLOW_BALL_OFFSET, TUCHEL_ATTACK_MAX_X)
        end
        return CGeoPoint:new_local(sideX, sideY)
    end
    return gPos
end

local function tuchelLinkSupportPos()
    local supportPos = function()
        local leader = leaderNum()
        if leader == nil or leader < 0 or not player.valid(leader) then
            return tuchelSideAttackPos(1)()
        end
        local leaderPos = player.pos(leader)
        local yOffset
        if math.abs(leaderPos:y()) > 500 then
            yOffset = leaderPos:y() > 0 and -TUCHEL_LINK_SUPPORT_SIDE_Y or TUCHEL_LINK_SUPPORT_SIDE_Y
        else
            yOffset = ball.posY() > 0 and -TUCHEL_LINK_SUPPORT_SIDE_Y or TUCHEL_LINK_SUPPORT_SIDE_Y
        end
        local x = math.max(-param.pitchLength / 6, math.min(leaderPos:x() - TUCHEL_LINK_SUPPORT_BACK_X, TUCHEL_ATTACK_MAX_X))
        local y = math.max(-param.pitchWidth / 2 + 500, math.min(leaderPos:y() + yOffset, param.pitchWidth / 2 - 500))
        local theirPenaltyX = param.pitchLength / 2 - param.penaltyDepth - 200
        if x > theirPenaltyX and math.abs(y) < param.penaltyWidth / 2 + 200 then
            x = theirPenaltyX
        end
        return CGeoPoint:new_local(x, y)
    end
    return supportPos
end

local function dragGoCmuRush(p, d, a, f, r, v)
    local idir = d ~= nil and d or player.toBallDir
    local mexe, mpos = GoCmuRush{pos = p, dir = idir, acc = a, flag = f, rec = r, vel = v, srole = "drag"}
    return {mexe, mpos}
end

local function clampValue(v, lo, hi)
    return math.max(lo, math.min(v, hi))
end

local function clampTuchelSidePoint(target, center)
    local x = clampValue(target:x(), center:x() - TUCHEL_SIDE_REGION_X_RANGE, center:x() + TUCHEL_SIDE_REGION_X_RANGE)
    local y = clampValue(target:y(), center:y() - TUCHEL_SIDE_REGION_Y_RANGE, center:y() + TUCHEL_SIDE_REGION_Y_RANGE)
    local theirPenaltyX = param.pitchLength / 2 - param.penaltyDepth - 200
    if x > theirPenaltyX and math.abs(y) < param.penaltyWidth / 2 + 200 then
        x = theirPenaltyX
    end
    return CGeoPoint:new_local(x, y)
end

local function getTuchelBallStatus()
    if skillUtils ~= nil and skillUtils.getBallStatus ~= nil then
        return skillUtils:getBallStatus()
    end
    return gCurrentBallStatus
end

local function getTuchelBallPossession()
    local ballStatus = getTuchelBallStatus()
    if ballStatus == "TheirHolding" or ballStatus == "Their" or ballStatus == "TheirBall" then
        return "their"
    elseif ballStatus == "OurHolding" or ballStatus == "Our" or ballStatus == "OurBall" then
        return "our"
    end
    return "neutral"
end

local function hasTuchelEnemyNearBall()
    for i = 0, param.maxPlayer - 1 do
        if enemy.valid(i) and enemy.pos(i):dist(ball.pos()) < 800 then
            return true
        end
    end
    return false
end

local function leaderTuchelHoldBall()
    local leader = leaderNum()
    if leader == nil or leader < 0 or not player.valid(leader) then
        return false
    end
    return player.infraredOn(leader) or player.pos(leader):dist(ball.pos()) < 220
end

local function needTuchelLinkSupport()
    local ballStatus = getTuchelBallStatus()
    if not leaderTuchelHoldBall() then
        return false
    end
    return hasTuchelEnemyNearBall()
        or ballStatus == "Both"
        or ballStatus == "BothHolding"
        or ballStatus == "Their"
        or ballStatus == "TheirHolding"
        or ballStatus == "TheirBall"
end

local function nearestTuchelPassTarget(pointIdx, holder, blockedEnemy)
    local center = tuchelSideAttackPos(pointIdx)()
    local bestEnemy = -1
    local bestScore = 99999999
    for i = 0, param.maxPlayer - 1 do
        if i ~= holder and not blockedEnemy[i] and enemy.valid(i) then
            local epos = enemy.pos(i)
            local sidePenalty = (center:y() > 0 and epos:y() > -param.pitchWidth / 6)
                or (center:y() < 0 and epos:y() < param.pitchWidth / 6)
            local score = epos:dist(center)
            if not sidePenalty then
                score = score + 2000
            end
            if score < bestScore then
                bestScore = score
                bestEnemy = i
            end
        end
    end
    if bestEnemy >= 0 then
        blockedEnemy[bestEnemy] = true
    end
    return bestEnemy
end

local function tuchelPassBlockPos(pointIdx, holder, receiverEnemy)
    local blockPos = function()
        local center = tuchelSideAttackPos(pointIdx)()
        if holder == nil or holder < 0 or receiverEnemy == nil or receiverEnemy < 0
            or not enemy.valid(holder) or not enemy.valid(receiverEnemy) then
            return center
        end
        local holderPos = enemy.pos(holder)
        local receiverPos = enemy.pos(receiverEnemy)
        local passDir = (receiverPos - holderPos):dir()
        local passDist = holderPos:dist(receiverPos)
        local rawBlock = holderPos + Utils.Polar2Vector(math.min(passDist * 0.55, 1800), passDir)
        return clampTuchelSidePoint(rawBlock, center)
    end
    return blockPos
end

local function tuchelSideSupportPos(pointIdx)
    local supportPos = function()
        local center = tuchelSideAttackPos(pointIdx)()
        local candidate = messinew:getOtherPos(pointIdx)
        if candidate == nil then
            return center
        end
        return clampTuchelSidePoint(candidate, center)
    end
    return supportPos
end

local function tuchelSideRoleTask(pointIdx, blockedEnemy)
    local possession = getTuchelBallPossession()
    if possession == "their" then
        local holder = CGetTheirHoldingPlayer()
        if holder ~= nil and holder >= 0 and enemy.valid(holder) then
            local receiverEnemy = nearestTuchelPassTarget(pointIdx, holder, blockedEnemy)
            if receiverEnemy ~= nil and receiverEnemy >= 0 then
                return dragGoCmuRush(tuchelPassBlockPos(pointIdx, holder, receiverEnemy), player.toBallDir, nil, DSS)
            end
        end
    elseif possession == "our" then
        return task.zdrag(tuchelSideSupportPos(pointIdx))
    end
    return dragGoCmuRush(tuchelSideAttackPos(pointIdx), player.toBallDir, nil, flag.nothing)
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
    for i = 0, 10 do
        local enemy = vision:theirPlayer(i)
        if enemy and enemy:Valid() then
            local epos = enemy:Pos()
            if epos:dist(p) < searchRadius or isInCornerArea(epos, p) then
                return task.zmarking(-1, nil, i), i
            end
        end
    end
    return dragGoCmuRush(p, player.toBallDir, nil, DSS), nil
end


local areaTaskMiddle = {
    CGeoPoint:new_local(-param.pitchLength/2 + param.penaltyDepth + 500, 500),
    CGeoPoint:new_local(-param.pitchLength/2 + param.penaltyDepth + 500, -500)
}

local function newAreaTaskMiddle(i)
    local searchRadius = 1500
    local target = areaTaskMiddle[i] or areaTaskMiddle[(i - 1) % #areaTaskMiddle + 1]
    for enemyIdx = 0, 15 do
        local enemy = vision:theirPlayer(enemyIdx)
        if enemy and enemy:Valid() then
            local epos = enemy:Pos()
            if epos:dist(target) < searchRadius then
                return task.zmarking(-1, nil, enemyIdx)
            end
        end
    end
    return dragGoCmuRush(target, player.toBallDir, nil, DSS)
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

local function isKloppWideThreatEnemy(enemyNum)
    if enemyNum == nil or enemyNum < 0 or isMarked(enemyNum) then
        return false
    end
    local enemyPlayer = vision:theirPlayer(enemyNum)
    if not enemyPlayer or not enemyPlayer:Valid() then
        return false
    end
    local enemyPos = enemyPlayer:Pos()
    return math.abs(enemyPos:y()) > param.pitchWidth / 4 and enemyPos:x() < KLOPP_COUNTER_WIDE_MARK_X
end

local function getKloppWideThreatEnemy()
    local realAttackNum = defenceSquence:attackerAmount()
    for attackIdx = 0, realAttackNum - 1 do
        local enemyNum = defenceSquence:getAttackNum(attackIdx)
        if isKloppWideThreatEnemy(enemyNum) then
            return enemyNum
        end
    end
    for enemyNum = 0, 15 do
        if isKloppWideThreatEnemy(enemyNum) then
            return enemyNum
        end
    end
    return nil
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

    matchStr = matchStr..")"
end 


local generateTuchelAttackTask = function()
    defendTaskTable = {}
    markedEnemy = {}
    tuchelSideDebug = {}
    matchStr = "{L}"
    local subStr = {"T","M","D","A","S","B","F","C"}
    local defendRoleByIndex = {"Receiver", "Tier", "Middle", "Defender", "Assister", "Special", "Breaker", "Fronter", "Center"}
    local curindex = 1
    -- validNum - goalie - leader
    local supportNum = defenceSquence:supportAmount()
    local dangerAmount = math.max(math.min(2+SIUUU_CENTER+defenceSquence:dangerAmount(), vision:getValidNum()-1),0)
    local attackerAmount = math.min(2+SIUUU_CENTER+defenceSquence:attackerAmount(), 8)
    local receiverMarking = false

    -- 此处认为后卫数量不宜过多，应当分出vehicle站点
    local backNum = math.min(dangerAmount, 3)
    if laststate == "GetBall" and lastDefendBackNum ~= nil then
        tuchelKeepBackFrame = TUCHEL_KEEP_BACK_FRAMES
    end
    if tuchelKeepBackFrame > 0 and lastDefendBackNum ~= nil then
        backNum = lastDefendBackNum
        tuchelKeepBackFrame = tuchelKeepBackFrame - 1
    end
    local backTotal = math.max(dangerAmount, backNum)
    -- back
    matchStr = matchStr.."("
    for i=1, backNum do
        table.insert(defendTaskTable, backTask(backTotal, i))
        if curindex > 8 then
            break
        end
        matchStr = matchStr..subStr[curindex]
        curindex = curindex + 1
    end
    matchStr = matchStr..")("

    -- TuchelAttack先让两侧边路前压跑位；明确球权时切换为封线/接应
    local tuchelBlockedEnemy = {}
    for _, pointIdx in ipairs({1, 3}) do
        if curindex > 8 then
            break
        end
        local attackSideTarget = tuchelSideAttackPos(pointIdx)()
        debugEngine:gui_debug_msg(attackSideTarget, "Tuchel goCmuRush "..pointIdx)
        table.insert(tuchelSideDebug, {
            pointIdx = pointIdx,
            taskIndex = curindex + 1,
            role = defendRoleByIndex[curindex + 1],
            target = attackSideTarget,
        })
        table.insert(defendTaskTable, tuchelSideRoleTask(pointIdx, tuchelBlockedEnemy))
        matchStr = matchStr..subStr[curindex]
        curindex = curindex + 1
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
        matchStr = matchStr..")("
    end

    -- Link support: stand diagonally behind Leader as a safe layoff option
    if curindex <= 8 and needTuchelLinkSupport() then
        local linkSupportTarget = tuchelLinkSupportPos()()
        debugEngine:gui_debug_msg(linkSupportTarget, "Tuchel Link")
        table.insert(defendTaskTable, dragGoCmuRush(tuchelLinkSupportPos(), player.toBallDir, nil, DSS))
        matchStr = matchStr..subStr[curindex]
        curindex = curindex + 1
    end
    matchStr = matchStr..")("

    if ARSENAL_DEFENCE then -- Area: stand in the middle
        for i=1, supportNum do
            table.insert(defendTaskTable, newAreaTaskMiddle(i))
            if curindex > 8 then
                break
            end
            matchStr = matchStr..subStr[curindex]
            curindex = curindex + 1
        end

    else -- mark danger first, then inner defensive fixed points, then mark attackers
        local markingPri = 0
        local realDangerNum = defenceSquence:dangerAmount()
        local realAttackNum = defenceSquence:attackerAmount()

        for dangerIdx = 0, realDangerNum - 1 do
            if curindex > 8 then
                break
            end
            local enemyNum = defenceSquence:getAttackNum(dangerIdx)
            if enemyNum ~= nil and enemyNum >= 0 and not isMarked(enemyNum) then
                table.insert(defendTaskTable, task.zmarking(markingPri, nil, enemyNum))
                markEnemy(enemyNum)
                matchStr = matchStr .. subStr[curindex]
                curindex = curindex + 1
                markingPri = markingPri + 1
            end
        end
        matchStr = matchStr..")("

        local skipIdx
        if ball.posY() > param.penaltyWidth / 2 and ball.posX() < -param.pitchLength / 2 + param.penaltyDepth + 1800 then
            skipIdx = 1
        elseif ball.posY() < -param.penaltyWidth / 2 and ball.posX() < -param.pitchLength / 2 + param.penaltyDepth + 1800 then
            skipIdx = 3
        else
            skipIdx = 2
        end
        for i = 1, #fixDefPos do
            if i ~= skipIdx then
                if curindex > 8 then
                    break
                end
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
        matchStr = matchStr..")("

        for attackIdx = 0, realAttackNum - 1 do
            if curindex > 8 then
                break
            end
            local enemyNum = defenceSquence:getAttackNum(attackIdx)
            if enemyNum ~= nil and enemyNum >= 0 and not isMarked(enemyNum) then
                table.insert(defendTaskTable, task.zmarking(markingPri, nil, enemyNum))
                markEnemy(enemyNum)
                matchStr = matchStr .. subStr[curindex]
                curindex = curindex + 1
                markingPri = markingPri + 1
            end
        end

        local doubleMarkIdx = 0
        while curindex <= 8 and realAttackNum > 0 do
            local attackIdx = doubleMarkIdx % realAttackNum
            local enemyNum = defenceSquence:getAttackNum(attackIdx)
            if enemyNum ~= nil and enemyNum >= 0 then
                table.insert(defendTaskTable, task.zmarking(markingPri, nil, enemyNum))
                matchStr = matchStr .. subStr[curindex]
                curindex = curindex + 1
                markingPri = markingPri + 1
                if curindex > 8 then
                    break
                end
            end
            doubleMarkIdx = doubleMarkIdx + 1
        end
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
    local realAttackerAmount = defenceSquence:attackerAmount()
    local attackerAmount = realAttackerAmount
    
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
                table.insert(attackTaskTable, dragGoCmuRush(FixPos[1], player.toBallDir, nil, DSS))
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
    if realAttackerAmount > 0 and realAttackerAmount <= 2 then
        for i = 0, realAttackerAmount - 1 do
            if curindex > 8 then
                break
            end
            table.insert(attackTaskTable, task.zmarking(i, nil, getAttackerNum(i)))
            matchStr = matchStr..subStr[curindex]
            curindex = curindex + 1
        end
    else
        for i=dangerAmount+1, attackerAmount do
            if curindex > 8 then
                break
            end
            table.insert(attackTaskTable, task.zmarking(i-dangerAmount+1))
            matchStr = matchStr..subStr[curindex]
            curindex = curindex + 1
        end
    end
    matchStr = matchStr..")("
    -- attack
    for i=attackerAmount+1,8 do
        if curindex > 8 then
            break
        end
        table.insert(attackTaskTable, task.zdrag(frontHalfOtherPos(i-attackerAmount+1)))
        matchStr = matchStr..subStr[curindex]
        curindex = curindex + 1
    end
    matchStr = matchStr..")"
end

local getKloppDefenseMode = function()
    if ball.posX() > 0 then
        return KLOPP_MODE_COUNTER_PRESS
    end

    return KLOPP_MODE_RECOVER_SHAPE
end

local getStateDebugText = function(state)
    if state == "KloppDefense" then
        local mode = getKloppDefenseMode()
        if mode == KLOPP_MODE_COUNTER_PRESS then
            return "KloppDefense(Counter)"
        end
        return "KloppDefense(Recover)"
    end
    return state
end

local function debugTuchelRoleAssignment()
    local roles = {"Leader", "Receiver", "Tier", "Middle", "Defender", "Assister", "Special", "Breaker", "Fronter", "Center"}
    local seen = {}
    local duplicated = false
    local text = ""
    local rolesByNum = {}
    for _, role in ipairs(roles) do
        local num = gRoleNum[role]
        text = text..string.sub(role, 1, 1)..":"..tostring(num).." "
        if num ~= nil and num >= 0 then
            if seen[num] then
                duplicated = true
            end
            seen[num] = true
            rolesByNum[num] = rolesByNum[num] or {}
            table.insert(rolesByNum[num], string.sub(role, 1, 1))
        end
    end
    debugEngine:gui_debug_msg(CGeoPoint:new_local(-2000, 4100), "TuchelRoles "..text)
    if duplicated then
        debugEngine:gui_debug_msg(CGeoPoint:new_local(-2000, 3900), "Tuchel duplicate role num!")
    end

    local sideText = ""
    for _, sideInfo in ipairs(tuchelSideDebug) do
        local role = sideInfo.role
        local num = role ~= nil and gRoleNum[role] or nil
        local roleText = role ~= nil and string.sub(role, 1, 1) or "?"
        local task = sideInfo.taskIndex ~= nil and defendTaskTable[sideInfo.taskIndex] or nil
        local taskText = task ~= nil and task[1] ~= nil and "ok" or "nil"
        if num ~= nil and num >= 0 and player.valid(num) then
            local numRoles = rolesByNum[num] ~= nil and table.concat(rolesByNum[num], ",") or roleText
            sideText = sideText..string.format("p%d %s#%d %s d:%d v:%d ",
                sideInfo.pointIdx, numRoles, num, taskText, player.pos(num):dist(sideInfo.target), player.velMod(num))
        else
            sideText = sideText..string.format("p%d %s:nil %s ", sideInfo.pointIdx, roleText, taskText)
        end
    end
    debugEngine:gui_debug_msg(CGeoPoint:new_local(-2000, 3700), "TuchelSide "..sideText)
end

local generateKloppRecoverShapeTask = function()
    local leader = leaderNum()
    local receiver = receiverNum()
    local curindex = 1
    attackTaskTable = {}
    markedEnemy = {}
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
    table.insert(attackTaskTable, task.zdrag(messinew:getReceiverPos()))
    local subStr = {"T","M","D","A","S","B","F","C"}
    -- validNum - goalie - leader
    local dangerAmount = math.max(math.min(2+SIUUU_CENTER+defenceSquence:dangerAmount(), vision:getValidNum()-2),0)
    local realAttackerAmount = defenceSquence:attackerAmount()
    local attackerAmount = realAttackerAmount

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

    -- RecoverShape保留DoubleStriker接口：不开双前锋就不占用这个前场角色
    if useDoubleStriker and curindex <= 8 then
        table.insert(attackTaskTable, task.zdrag(LautaroRunPos()))
        matchStr = matchStr..subStr[curindex]
        curindex = curindex + 1
    end
    matchStr = matchStr..")("

    -- 两个边路落位点：沿用Defend边路点，x向前推进1000，y不变
    for _, pointIdx in ipairs({1, 3}) do
        if curindex > 8 then
            break
        end
        table.insert(attackTaskTable, dragGoCmuRush(kloppRecoverShapePos(pointIdx), player.toBallDir, nil, DSS))
        matchStr = matchStr..subStr[curindex]
        curindex = curindex + 1
    end
    matchStr = matchStr..")("

    -- Marking
    if realAttackerAmount > 0 and realAttackerAmount <= 2 then
        for i = 0, realAttackerAmount - 1 do
            if curindex > 8 then
                break
            end
            table.insert(attackTaskTable, task.zmarking(i, nil, getAttackerNum(i)))
            matchStr = matchStr..subStr[curindex]
            curindex = curindex + 1
        end
    else
        for i=dangerAmount+1, attackerAmount do
            if curindex > 8 then
                break
            end
            table.insert(attackTaskTable, task.zmarking(i-dangerAmount+1))
            matchStr = matchStr..subStr[curindex]
            curindex = curindex + 1
        end
    end
    matchStr = matchStr..")("

    -- attack
    for i=attackerAmount+1,8 do
        if curindex > 8 then
            break
        end
        table.insert(attackTaskTable, task.zdrag(frontHalfOtherPos(i-attackerAmount+1)))
        matchStr = matchStr..subStr[curindex]
        curindex = curindex + 1
    end
    matchStr = matchStr..")"
end

local generateKloppCounterPressTask = function()
    local leader = leaderNum()
    local receiver = counterPressReceiverNum(leader)
    local curindex = 1
    attackTaskTable = {}
    markedEnemy = {}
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

    local receiverEnemy = CGetTheirHoldingPlayer()
    if receiverEnemy == nil or receiverEnemy < 0 then
        receiverEnemy = defenceSquence:getAttackNum(0)
    end
    table.insert(attackTaskTable, task.zhelper(receiverEnemy))
    markEnemy(receiverEnemy)

    local subStr = {"T","M","D","A","S","B","F","C"}
    -- validNum - goalie - leader
    local dangerAmount = math.max(math.min(2+SIUUU_CENTER+defenceSquence:dangerAmount(), vision:getValidNum()-2),0)
    local realAttackerAmount = defenceSquence:attackerAmount()
    local attackerAmount = realAttackerAmount

    if attackerAmount < 2 then
        attackerAmount = 2
    else
        attackerAmount = math.min(2+attackerAmount, 8)
    end

    -- back
    matchStr = matchStr.."("
    for i=1, dangerAmount do
        if curindex > 8 then
            break
        end
        table.insert(attackTaskTable, backTask(dangerAmount, i))
        matchStr = matchStr..subStr[curindex]
        curindex = curindex + 1
    end
    if leader ~= receiver and player.valid(receiver) then
        matchStr = matchStr..")("
    else
        matchStr = matchStr..")[R]("
    end

    -- CounterPress的前场跑位复用TuchelAttack两个边路前压点
    for _, pointIdx in ipairs({1, 3}) do
        if curindex > 8 then
            break
        end
        table.insert(attackTaskTable, dragGoCmuRush(tuchelSideAttackPos(pointIdx), player.toBallDir, nil, DSS))
        matchStr = matchStr..subStr[curindex]
        curindex = curindex + 1
    end
    matchStr = matchStr..")("

    -- 边路威胁先处理：对方边路车压过我方阈值时，优先盯住一个未被mark的敌人
    local markingPri = 0
    local wideEnemy = getKloppWideThreatEnemy()
    if wideEnemy ~= nil and curindex <= 8 then
        table.insert(attackTaskTable, task.zmarking(markingPri, nil, wideEnemy))
        markEnemy(wideEnemy)
        matchStr = matchStr..subStr[curindex]
        curindex = curindex + 1
        markingPri = markingPri + 1
    end

    -- Marking：按attacker优先级补盯人，跳过helper/边路威胁已经mark过的敌人
    for attackIdx = 0, realAttackerAmount - 1 do
        if curindex > 8 then
            break
        end
        local enemyNum = defenceSquence:getAttackNum(attackIdx)
        if enemyNum ~= nil and enemyNum >= 0 and not isMarked(enemyNum) then
            table.insert(attackTaskTable, task.zmarking(markingPri, nil, enemyNum))
            markEnemy(enemyNum)
            matchStr = matchStr..subStr[curindex]
            curindex = curindex + 1
            markingPri = markingPri + 1
        end
    end
    matchStr = matchStr..")("

    -- attack
    for i=attackerAmount+1,8 do
        if curindex > 8 then
            break
        end
        table.insert(attackTaskTable, task.zdrag(frontHalfOtherPos(i-attackerAmount+1)))
        matchStr = matchStr..subStr[curindex]
        curindex = curindex + 1
    end
    matchStr = matchStr..")"
end

local generateKloppDefenseTask = function()
    local mode = getKloppDefenseMode()
    if mode == KLOPP_MODE_COUNTER_PRESS then
        generateKloppCounterPressTask()
    else
        generateKloppRecoverShapeTask()
    end
    debugEngine:gui_debug_msg(CGeoPoint:new_local(-2000, 4900), getStateDebugText("KloppDefense"))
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
        elseif state == "KloppDefense" then
            generateKloppDefenseTask()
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
        elseif state == "TuchelAttack" then
            generateTuchelAttackTask()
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


    debugEngine:gui_debug_msg(CGeoPoint:new_local(-2000,4500), getStateDebugText(state))
    debugEngine:gui_debug_msg(CGeoPoint:new_local(-2000,4700),laststate)
    if state == "TuchelAttack" then
        debugTuchelRoleAssignment()
    end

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
    Tier     = defendTask(2),
    Middle   = defendTask(3),
    Defender = defendTask(4),
    Assister = defendTask(5),
    Special  = defendTask(6),
    Breaker  = defendTask(7),
    Fronter  = defendTask(8),
    Center   = defendTask(9),
    Goalie   = task.zgoalie(goaliePassPos(), 4000),
    match    = getMatch,
},

["TuchelAttack"] = {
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

["KloppDefense"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = attackTask(1),
    Tier     = attackTask(2),
    Middle   = attackTask(3),
    Defender = attackTask(4),
    Assister = attackTask(5),
    Special  = attackTask(6),
    Breaker  = attackTask(7),
    Fronter  = attackTask(8),
    Center   = attackTask(9),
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
    Tier     = dragGoCmuRush(middlePickPos(), player.toBallDir, nil, DSS),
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

name = "TSNormalPlay11v11_2026I",
applicable ={
    exp = "A",
    A = true
},
attribute = "attack",
timeout = 99999
}
