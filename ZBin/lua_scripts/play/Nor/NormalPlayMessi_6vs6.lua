local DSS = bit:_or(flag.allow_dss,flag.dodge_ball)--avoid_ball_and_shoot_line)
USE_ZGET = CGetSettings("Messi/USE_ZGET", "Bool")

--激进单后卫打法开关
local AGRESSIVE = 1

--大巴防守开关
local BUSDEFENSE = 0

--keep 2 backs at any time
local KEEPBACKS = 1

local leaderNum = function ()
    return messinew:getLeaderNum()
end

local receiverNum = function ()
    return messinew:getReceiverNum()
end

local function getPassPos()
    local rPos = function ()
        return messinew:getTarget()
    end
    return rPos
end

local function goaliePassPos()
    local gPos = function ()
        if player.posX("Leader") > 0 and player.posX("Leader") < param.pitchLength then
            return player.pos("Leader")
        else
            return messinew:goaliePassPos()
        end
    end
    return gPos
end

local function getPassVel()
    local vel = function ()
        if not messinew:getIsFlat() then 
            if IS_SIMULATION then
                return messinew:getPassVel()
            else
                return messinew:getPassVel() * 0.84
            end
        end

        if IS_SIMULATION then
            return messinew:getPassVel()
        else
            return messinew:getPassVel() * 0.82
        end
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
        if messinew:getCanKick() then
            f = f + flag.kick
        end
        return f
    end
    return flag
end

local function ourBallJumpCond()
    local state = messinew:getMessiState()
    local attackerAmount = defenceSquence:attackerAmount()
    if attackerAmount < 0 then 
        attackerAmount = 0
    end
    if attackerAmount > 5 then 
        attackerAmount = 5
    end

    if state == "Pass" and ball.inOurPenaltyCheck(20) and ball.velMod() < 500 then --zak debug: Goalie kick ball
        return "GoalKick"
    end

    if BUSDEFENSE == 1 then
        gRoleNum["Leader"] = leaderNum() 
        return "BusDefense"
    end

    if getOurNum() == 3 then
        gRoleNum["Leader"] = leaderNum() 
        return "4car"
    end

    if getOurNum() == 2 then
        gRoleNum["Leader"] = leaderNum()
        return "3cardefend"
    end
    if getOurNum() == 1 then 
        gRoleNum["Leader"] = leaderNum()
        return "2cardefend"
    end
    if state == "Pass" and AGRESSIVE == 1 then 
        if attackerAmount > 1 then
            attackerAmount = 1
        end
        --绕过match直接赋值
        local leader = leaderNum()
        local receiver = receiverNum()
        -- print("valid:", receiver, player.valid(receiver))
        if getOurNum() > 3 then 
            if leader ~= receiver and player.valid(receiver) then
                gRoleNum["Leader"] = leader
                gRoleNum["Receiver"] = receiver
                
            else
                gRoleNum["Leader"] = leader
            end
        end
        return "APass"..attackerAmount
    end

    if state == "Pass" then 
        if attackerAmount > 2 then
            attackerAmount = 2
        end
        --绕过match直接赋值
        local leader = leaderNum()
        local receiver = receiverNum()
        -- print("valid:", receiver, player.valid(receiver))
        if getOurNum() > 3 then 
            if leader ~= receiver and player.valid(receiver) then
                gRoleNum["Leader"] = leader
                gRoleNum["Receiver"] = receiver
                
            else
                gRoleNum["Leader"] = leader
            end
        end
        return "Pass"..attackerAmount

    elseif state == "GetBall" then
        if KEEPBACKS == 1 then
            if attackerAmount > 3 then 
                attackerAmount = 3
            end
        else
            if attackerAmount > 5 then 
                attackerAmount = 5
            end
        end

        if getOurNum() > 3 then 
            gRoleNum["Leader"] = leaderNum()
        end
        return state..attackerAmount
    elseif state == "fix" then
        gRoleNum["Leader"] = leaderNum()
        return "fix"
    end
end

function ourBallJumpCondTest()
    local leader = leaderNum()
    local receiver = receiverNum()
    local state = messinew:getMessiState()
    if state == "fix" then
        gRoleNum["Leader"] = leader
        return "testFix"
    end
    if leader ~= receiver and player.valid(receiver) then
        gRoleNum["Leader"] = leader
        gRoleNum["Receiver"] = receiver
        return "test4"
    else
        gRoleNum["Leader"] = leader
        return "test3"
    end
end

local function leaderTask (t, w, p, f)
    return function()
        if USE_ZGET then
            return task.zget(pos.getPassPos(), _, getPassVel(), getFlag())
        else
            return task.zattack(pos.getPassPos(), _, getPassVel(), getFlag())
        end
    end
end

local function receiverTask (p,d)
    return function ()
    -- print("_ is :" , _)
        if getOurNum() <= 3 and messinew:getMessiState() == "GetBall" then 
           return task.zmarking("Zero",_,getAttackerNum(0))
        end

        return task.goCmuRush(pos.getReceivePos(),player.toBallDir,_,DSS)
    end
end

gPlayTable.CreatePlay{

firstState = "initState",

["stop"] = {
    switch = function ()

    end,
    Leader   = task.stop(),
    Receiver = task.stop(),
    Center   = task.stop(),
    Assister = task.stop(),
    Defender = task.stop(),
    Goalie   = task.stop(),
    match    = "[LRCAD]"
},

["test3"] = {
    switch = function ()
        return ourBallJumpCondTest()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(), 
    Center   = task.zdrag(pos.getOtherPos(1)),
    Assister = task.zdrag(pos.getOtherPos(2)),
    Defender = task.zdrag(pos.getOtherPos(3)),
    Goalie   = task.zgoalie(),
    match    = "{L}[R][C][A][D]"
},

["test4"] = {
    switch = function ()
        return ourBallJumpCondTest()
    end,
    Leader   = leaderTask(),--task.zattack(pos.getPassPos(), _, getPassVel(), getFlag()),
    Receiver = receiverTask(), --task.goCmuRush(pos.getReceivePos(),player.toBallDir,_,DSS),
    Center  = task.zdrag(pos.getOtherPos(1)),
    Assister = task.zdrag(pos.getOtherPos(2)),
    Defender = task.zdrag(pos.getOtherPos(3)),
    Goalie = task.zgoalie(),
    match    = "{LR}[C][A][D]"
},

["testFix"] = {
    switch = function ()
        local nextState = ourBallJumpCondTest()
        if nextState ~= "testFix" then
            return nextState
        end
    end,
    Leader   = task.goCmuRush(pos.getLeaderWaitPos(),player.toBallDir,_,flag.allow_dss),
    Receiver = receiverTask(),
    Center  = task.zdrag(pos.getOtherPos(2)),
    Assister = task.zdrag(pos.getOtherPos(1)),
    Defender = task.zdrag(pos.getOtherPos(0)),
    Goalie = task.zgoalie(),
    match    = "{L}[R][C][A][D]"
},

["initState"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = task.zget(),
    Special  = task.zback(3, 3),
    Middle   = task.zmarking("Zero",_,getAttackerNum(0)),
    Defender = task.zback(3,1),
    Assister = task.zback(3,2),
    Goalie   = task.zgoalie(),
    match    = "[L][ADMS]"
},

["Pass0"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    Center   = task.zdrag(pos.getOtherPos(1)),
    Defender = task.zback(2,1),
    Assister = task.zback(2,2),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = function ()
        local leader = leaderNum()
        local receiver = receiverNum()

        if getOurNum() <= 3 then
            return "(DA)[L][R][C]"
        elseif leader ~= receiver and player.valid(receiver) then 
            return  "{LR}[DA][C]"
        else 
            return "{L}[DA][R][C]"
        end
    end,--"{LR}[DA][M][F][C]"
},

["Pass1"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    Center   = task.zdrag(pos.getOtherPos(1)),
    Defender = task.zback(2,1),
    Assister = task.zback(2,2),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = function ()
        local leader = leaderNum()
        local receiver = receiverNum()

        if getOurNum() <= 3 then
            return "(DA)[L][R][C]"
        elseif leader ~= receiver and player.valid(receiver) then 
            return  "{LR}[DA][C]"
        else 
            return "{L}[DA][R][C]"
        end
    end,
},

["Pass2"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    Center   = task.zmarking("Zero",_,getAttackerNum(0)),
    Defender = task.zback(2,1),
    Assister = task.zback(2,2),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = function ()
        local leader = leaderNum()
        local receiver = receiverNum()
        
        if getOurNum() <= 3 then
            return "(DA)[L][R][C]"
        elseif leader ~= receiver and player.valid(receiver) then 
            return  "{LR}[DA][C]"
        else 
            return "{L}[DA][R][C]"
        end
    end,
},

["GetBall0"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    Center   = task.zsupport(),
    Defender = task.zback(2,1),
    Assister = task.zback(2,2),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = "{L}[DA][R][C]"
},

["GetBall1"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    Center   = task.zmarking("Zero",_,getAttackerNum(0)),
    Defender = task.zback(2,1),
    Assister = task.zback(2,2),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = "{L}[DA][C][R]"
},

["GetBall2"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = task.zmarking("Zero",_,getAttackerNum(0)),
    Center   = task.zmarking("First",_,getAttackerNum(1)),
    Defender = task.zback(2,1),
    Assister = task.zback(2,2),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = "{L}[DA][RC]"
},

["GetBall3"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = task.zmarking("Zero",_,getAttackerNum(0)),
    Center   = task.zmarking("First",_,getAttackerNum(1)),
    Defender = task.zback(2,1),
    Assister = task.zback(2,2),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = "{L}[DA][RC]"
},

["GetBall4"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = task.zmarking("Zero",_,getAttackerNum(0)),
    Center   = task.zmarking("First",_,getAttackerNum(1)),
    Defender = task.zmarking("Second",_,getAttackerNum(2)),
    Assister = task.zback(1,1),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = "{L}[A][RCD]"
},

["GetBall5"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = task.zmarking("Zero",_,getAttackerNum(0)),
    Center   = task.zmarking("First",_,getAttackerNum(1)),
    Defender = task.zmarking("Second",_,getAttackerNum(2)),
    Assister = task.zmarking("Third",_,getAttackerNum(3)),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = "{L}[RCDA]"
},

["GoalKick"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = task.zdrag(pos.getOtherPos(3)),
    Receiver = task.zdrag(pos.getOtherPos(1)),
    Center   = task.zdrag(pos.getOtherPos(2)),
    Defender = task.zback(2,1),
    Assister = task.zback(2,2),
    Goalie   = task.zgoalie(goaliePassPos(),_,flag.kick + flag.chip),
    match    = "[DA][LRC]"
},

["3cardefend"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = "[L][R]" 
},

["2cardefend"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = "[L]" 
},

["4car"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    -- Center   = task.zback(1, 1),
    Center   = task.zback(1,1),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = "{L}(C)[R]" 
},

["fix"] = {
    switch = function ()
        local nextState = ourBallJumpCond()
        if nextState ~= "fix" then
            return nextState
        end
    end,
    Leader   = task.goCmuRush(pos.getLeaderWaitPos(),player.toBallDir,_,flag.allow_dss),
    Receiver = receiverTask(),
    Center   = task.continue(),
    Defender = task.continue(),
    Assister = task.continue(),
    Goalie   = task.continue(),
    match    = "{L}[R][DA][C]"
},

["BusDefense"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = task.zback(6,1),
    Receiver = task.zback(6,2),
    Center   = task.zback(6,3),
    Defender = task.zback(6,4),
    Assister = task.zback(6,5),
    Goalie   = task.zgoalie(),
    match    = "[LRCDA]"
},

["APass0"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    Center   = task.zdrag(pos.getOtherPos(1)),
    Assister = task.goCmuRush(pos.getBackPos(),player.toBallDir,_,DSS),
    Defender = task.zback(1,1),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = function ()
        local leader = leaderNum()
        local receiver = receiverNum()

        if getOurNum() <= 3 then
            return "(D)[L][R][CA]"
        elseif leader ~= receiver and player.valid(receiver) then 
            return  "{LR}[D][CA]"
        else 
            return "{L}[D][R][CA]"
        end
    end,--"{LR}[DA][M][F][C]"
},

["APass1"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    Center   = task.zmarking("Zero",_,getAttackerNum(0)),
    Assister = task.zdrag(pos.getOtherPos(1)),
    Defender = task.zback(1,1),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = function ()
        local leader = leaderNum()
        local receiver = receiverNum()

        if getOurNum() <= 3 then
            return "(D)[L][R][C][A]"
        elseif leader ~= receiver and player.valid(receiver) then 
            return  "{LR}[D][C][A]"
        else 
            return "{L}[D][R][C][A]"
        end
    end,
},

name = "NormalPlayMessi_6vs6",
applicable ={
    exp = "a",
    a = true
},
attribute = "attack",
timeout = 99999
}