local DSS = flag.allow_dss + flag.our_ball_placement

local chip = false
local dist = 1500   --player dist to center
local center = CGeoPoint:new_local(3500,2500)
local interval = 1  --接球车和传球车中间间隔的车数

local kicker = 1
local fixBuf = 0
local playerNum = 0

local point = function(num)
    if num > playerNum then
        num = num % playerNum
    end
    return center + Utils.Polar2Vector(dist, Utils.Normalize((num-1)*2*math.pi/playerNum))
end

local getFlag = function()
    if chip then
        return flag.kick + flag.chip
    else
        return flag.kick
    end
end

local power = function()
    if chip then
        return 2 * dist * math.sin(math.pi * 2 / playerNum) / 1.266 * 0.7
    else
        return 2000
    end
end

local available = function(num)
    return function()
        return player.getOnCourtNum(num)
    end
end

local task = function(num)
    return function()
        if fixBuf > 0 then
            return task.goCmuRush(point(num),player.toBallDir,_,DSS)
        end
        if kicker == num then
            return task.zget(point(num + interval), _, power, getFlag)
        else
            return task.goCmuRush(point(num),player.toBallDir,_,DSS)
        end
    end
end

local getKicker = function()
    kicker = kicker + interval
    if kicker > playerNum then
        kicker = kicker % playerNum
    end
end

gPlayTable.CreatePlay{

firstState = "Pass",

["Pass"] = {
    switch = function ()
        playerNum = vision:getValidNum()
        if fixBuf > 0 then
            fixBuf = fixBuf - 1
        end
        if player.kickBall(player.getOnCourtNum(kicker)) then
            getKicker()
            if chip then
                fixBuf = world:chipJumpTimePredict(power()) * param.frameRate
            end
        end
    end,
    [available(1)] = task(1),
    [available(2)] = task(2),
    [available(3)] = task(3),
    [available(4)] = task(4),
    [available(5)] = task(5),
    match    = ""
},

name = "TestPass",
applicable ={
    exp = "a",
    a = true
},
attribute = "attack",
timeout = 99999
}