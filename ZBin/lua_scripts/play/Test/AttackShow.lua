local DSS = bit:_or(flag.allow_dss,flag.dodge_ball)--avoid_ball_and_shoot_line)
USE_ZGET = CGetSettings("Messi/USE_ZGET", "Bool")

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

local function getPassVel()
    local vel = function ()
        if not messinew:getIsFlat() then 
            return messinew:getPassVel() * 0.85
        end

        return messinew:getPassVel() * 0.85
    end
    return vel
end

local function getAttackerNum(i)
    return function ()
        return defenceSquence:getAttackNum(i)
    end
end

function getFlag()
    local flag = function ()
        local f = flag.dribble + flag.safe + flag.rush
        if not messinew:getIsFlat() then
            f = f + flag.chip
        end
        if messiNew:getCanKick() then
            f = f + flag.kick
        end
        return f
    end
    return flag
end

local function ourBallJumpCond()
    local state = messinew:getMessiState()

    if state == 1 then 
        if ball.inOurPenaltyCheck(100) then
            return "GetBall"
        end
        --绕过match直接赋值
        local leader = leaderNum()
        local receiver = receiverNum()
        if leader ~= receiver and player.valid(receiver) then
            gRoleNum["Leader"] = leader
            gRoleNum["Receiver"] = receiver
        else
            gRoleNum["Leader"] = leader
        end
        return "Pass"

    elseif state == 2 then
        gRoleNum["Leader"] = leaderNum()
        return "GetBall"

    elseif state == 3 then
        gRoleNum["Leader"] = leaderNum()
        return "fix"
    end
end

function leaderTask (t, w, p, f)
    return function()
        if USE_ZGET then
            return task.zget(pos.getPassPos(), _, getPassVel(), getFlag())
        else
            return task.zattackNew(pos.getPassPos(), _, getPassVel(), getFlag())
        end
    end
end

function receiverTask (p,d)
    return function ()
        return task.goCmuRush(pos.getReceivePos(),player.toBallDir,_,DSS)
    end
end

function specialtask()
    return function()
        if ball.inTheirPenaltyCheck(100) then
            return task.goCmuRush(CGeoPoint:new_local(-3000,0))
        else
            return task.fetchBall(CGeoPoint:new_local(-3000,0))
        end
    end
end

function goaliePassPos()
    local gPos = function ()
        return messinew:goaliePassPos()
    end
    return gPos
end

gPlayTable.CreatePlay{
firstState = "initState",
["stop"] = {
    switch = function ()

    end,
    Leader   = task.stop(),
    Receiver = task.stop(),
    Center   = task.stop(),
    Breaker  = task.stop(),
    Defender = task.stop(),
    match    = "[LRCBD]"
},

["initState"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    Center   = task.zdrag(pos.getOtherPos(1)),
    Breaker  = task.zdrag(pos.getOtherPos(2)),
    Defender = task.zdrag(pos.getOtherPos(3)),
    match    = "{L}[R][CBD]"
},

["Pass"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    Center   = task.zdrag(pos.getOtherPos(1)),
    Breaker  = task.zdrag(pos.getOtherPos(2)),
    Defender = task.zdrag(pos.getOtherPos(3)),
    match   = "{L}[R][CBD]" 
},

["GetBall"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    Center   = specialtask(),
    Breaker  = task.goCmuRush(CGeoPoint:new_local(0,500)),
    Defender = task.goCmuRush(CGeoPoint:new_local(0,-500)),
    match   = "{L}[R][CBD]" 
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
    Breaker  = task.continue(),
    Defender = task.continue(),
    match   = "{L}[R][CBD]" 
},

name = "AttackShow",
applicable ={
    exp = "a",
    a = true
},
attribute = "attack",
timeout = 99999
}