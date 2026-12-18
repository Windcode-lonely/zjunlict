local DSS = bit:_or(flag.allow_dss,flag.dodge_ball)--avoid_ball_and_shoot_line)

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
            return messinew:getPassVel() * 0.86
        end

        return messinew:getPassVel() * 0.83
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
    local state = messi:nextState()

    if state == "Pass" then 
        --绕过match直接赋值
        local leader = leaderNum()
        local receiver = receiverNum()
        if leader ~= receiver and player.valid(receiver) then
            gRoleNum["Leader"] = leader
            gRoleNum["Receiver"] = receiver
        else
            gRoleNum["Leader"] = leader
        end
    elseif state == "GetBall" then
        gRoleNum["Leader"] = leaderNum()
    elseif state == "fix" then
        gRoleNum["Leader"] = leaderNum()
    end

    return state
end

local function leaderTask (t, w, p, f)
    return function()
        return task.zattack(pos.getPassPos(), _, getPassVel(), getFlag())
    end
end

local function receiverTask (p,d)
    return function ()
        return task.goCmuRush(pos.getReceivePos(),player.toBallDir,_,DSS)
    end
end

gPlayTable.CreatePlay{

firstState = "GetBall",

["Pass"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    Center   = task.zdrag(pos.getOtherPos(1)),
    match    = function ()
        local leader = leaderNum()
        local receiver = receiverNum()
        if leader ~= receiver and player.valid(receiver) then 
            return  "{LR}[C]"
        else 
            return "{L}[R][C]"
        end
    end,
},

["GetBall"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    -- Receiver = task.zmarking("Zero",_,getAttackerNum(0)),
    Receiver = task.zget(_,_,flag.norush),
    -- Center   = task.zmarking("First",_,getAttackerNum(1)),
    Center = task.zhelper(),
    match    = "{L}[C][R]"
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
    match    = "{L}[R][C]"
},

name = "SkillChallenge2023_3v3",
applicable ={
    exp = "a",
    a = true
},
attribute = "attack",
timeout = 99999
}