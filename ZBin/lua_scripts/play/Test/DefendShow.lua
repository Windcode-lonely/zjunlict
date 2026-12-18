local threeBack = true

local leaderNum = function ()
    return messinew:getLeaderNum()
end

local receiverNum = function ()
    return messinew:getReceiverNum()
end

function getPassPos()
    local rPos = function ()
        return messinew:getTarget()
    end
    return rPos
end

function goaliePassPos()
    local gPos = function ()
        return messinew:goaliePassPos()
    end
    return gPos
end

function getAttackerNum(i)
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
        if messinew:getCanKick() then
            f = f + flag.kick
        end
        return f
    end
    return flag
end

local function ourBallJumpCond()
    local state = messinew:getMessiState()

    if state == 1 then 
        gRoleNum["Leader"] = leaderNum()
        return "Passout"

    elseif threeBack then
        return "ThreeBack"
    else
        if state == 2 then
            return "GetBall"
        elseif state == 3  then
            return "fix"
        end
    end
end

function leaderTask (t, w, p, f)
    return function()
        return task.zattackNew(pos.getPassPos(), _, getPassVel(), getFlag())
    end
end

gPlayTable.CreatePlay{

firstState = "GetBall",

["Passout"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = task.zget(CGeoPoint:new_local(3000,0),_,3000,flag.kick + flag.chip),
    Receiver = task.zmarking("Zero",_,getAttackerNum(0)),
    Center   = task.zmarking("First",_,getAttackerNum(1)),
    Defender = task.zback(2,2),
    Fronter  = task.zback(2,1),
    Goalie   = task.zgoalie(_,_, flag.kick+flag.chip),
    match    = "{L}[DFRC]"
},

["GetBall"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = task.zmarking("First",_,getAttackerNum(1)),
    Receiver = task.zmarking("Second",_,getAttackerNum(2)),
    Center   = task.zmarking("Third",_,getAttackerNum(3)),
    Defender = task.zback(2,2),
    Fronter  = task.zback(2,1),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = "(DF)[LRC]"
},

["ThreeBack"] = {
    switch = function()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Center   = task.zmarking("First",_,getAttackerNum(1)),
    Receiver = task.zback(3,3),
    Defender = task.zback(3,2),
    Fronter  = task.zback(3,1),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = "(DFR)[LC]"
},

name = "DefendShow",
applicable ={
    exp = "a",
    a = true
},
attribute = "attack",
timeout = 99999
}