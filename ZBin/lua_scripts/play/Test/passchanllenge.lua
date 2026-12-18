local DSS = bit:_or(flag.allow_dss,flag.dodge_ball,flag.our_ball_placement)--avoid_ball_and_shoot_line)

local leaderNum = function ()
    return passrec:getLeaderNum()
end
local receiverNum = function ()
    return passrec:getReceiverNum()
end

local function getPassPos()
    local rPos = function ()
        return passrec:getTarget()
    end
    return rPos
end

local function getPassVel()
    local vel = function ()
        if passrec:getLeaderState() == "Chip" then 
            return passrec:getPassVel() * 0.76
        end
        return passrec:getPassVel() * 0.89 --
    end
    return vel
end

local function getFlag()
    local flag = function ()
        local f = flag.dribble + flag.safe + flag.rush + flag.our_ball_placement
        if passrec:getLeaderState() == "Chip" then
            f = f + flag.chip
        end
        if passrec:getLeaderState() == "Pass" then    --messinew:getCanKick()
            f = f + flag.kick
        end
        return f
    end
    return flag
end


local function ourBallJumpCond()
    Leader = leaderNum()
    Receiver = receiverNum()
    gRoleNum["Leader"] = Leader
    gRoleNum["Receiver"] = Receiver
    local state = passrec:getLeaderState()
    return state
end

local function getOtherPos(i)
	local oPos = function ()
		return passrec:getOtherPos(i)
	end
	return oPos
end

gPlayTable.CreatePlay{

firstState = "GetBall",

["GetBall"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = task.zget(getPassPos(), _, getPassVel(), getFlag()),
    Receiver = task.zhelper(),
    Tier     = task.goCmuRush(getOtherPos(1),player.toBallDir("Tier"),_,DSS),
    Middle   = task.goCmuRush(getOtherPos(2),player.toBallDir("Middle"),_,DSS),
    match    = "{LR}(TM)",
},

["Pass"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = task.zget(getPassPos(), _, getPassVel(), getFlag()),
    Receiver = task.goCmuRush(getOtherPos(3),player.toBallDir("Tier"),_,DSS),
    Tier     = task.goCmuRush(getOtherPos(1),player.toBallDir("Tier"),_,DSS),
    Middle   = task.goCmuRush(getOtherPos(2),player.toBallDir("Middle"),_,DSS),
    match    = "{LR}(TM)",
},

["Chip"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = task.zget(getPassPos(), _, getPassVel(), getFlag()),
    Receiver = task.goCmuRush(getOtherPos(3),player.toBallDir("Tier"),_,DSS),
    Tier     = task.goCmuRush(getOtherPos(1),player.toBallDir("Tier"),_,DSS),
    Middle   = task.goCmuRush(getOtherPos(2),player.toBallDir("Middle"),_,DSS),
    match    = "{LR}(TM)",
},

["Break"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = task.zbreak(getPassPos(), 3000,_), 
    Receiver = task.goCmuRush(getOtherPos(3),player.toBallDir("Tier"),_,DSS),
    Tier     = task.goCmuRush(getOtherPos(1),player.toBallDir("Tier"),_,DSS),
    Middle   = task.goCmuRush(getOtherPos(2),player.toBallDir("Middle"),_,DSS),
    match    = "{LR}(TM)",
},

name = "passchanllenge",
applicable ={
    exp = "A",
    A = true
},
attribute = "attack",
timeout = 99999
}