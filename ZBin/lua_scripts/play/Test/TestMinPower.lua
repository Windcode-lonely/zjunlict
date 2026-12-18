local static = false -- true for static test, false for dynamic test --

-- test parameters
local minPower = 25
local maxPower = 50
local desiredDistLow = 400
local desiredDistHigh = 450
local maxDistLow = 200
local maxDistHigh = 400

-- for script to use, don't change
local cycle = 0
local waitFlag = false
local record = false
local currentNum = -1
local ballSpeed = 0
local dist = 0
local power = {
    30,30,30,30,30,30,30,30,30,30,30
}
local finished = {
    false,false,false,false,false,false,false,false,false,false,false
}

local lineUpPos = function(num)
    return CGeoPoint:new_local(-3000, -num*300)
end

local available = function(num)
    return function()
        return player.getOnCourtNum(num)        
    end
end

local getPower = function(num)
    return function()
        return power[num]
    end
end

local kickedNum = function()
    for i = 1, 1 do
        if player.kickBall(player.getOnCourtNum(i)) then
            return i
        end
    end
    return -1
end

local recordDataStatic = function(i)
    dist = ball.toPlayerDist(player.getOnCourtNum(i))
    if dist < desiredDistLow then
        minPower = power[i]
        power[i] = (power[i] + maxPower) / 2
    elseif dist > desiredDistHigh then
        maxPower = power[i]
        power[i] = (power[i] + minPower) / 2
    else
        finished[i] = true
    end
end

local recordDataDynamic = function(i)
    if ball.toPlayerDist(player.getOnCourtNum(i)) > dist then
        dist = ball.toPlayerDist(player.getOnCourtNum(i))
    else
        if dist < maxDistLow then
            minPower = power[i]
            power[i] = (power[i] + maxPower) / 2
        elseif dist > maxDistHigh then
            maxPower = power[i]
            power[i] = (power[i] + minPower) / 2
        else
            finished[i] = true
        end
        record = false
    end
end

local dynamicTask = function(i)
    return function()
        if i == currentNum then
            return task.goChaseBall(lineUpPos(i) + CVector:new_local(2000, 0), 0, getPower(i)) 
        end
        return task.goCmuRush(lineUpPos(i), 0, _, flag.allow_dss)
    end
end

local updateDynamicNum = function()
    for i = 1, 11 do
        if finished[i] == false then
            currentNum = i
            return
        end
    end
end

local showDebug = function()
    for i = 1, 11 do
        debugEngine:gui_debug_msg(lineUpPos(i) + CVector:new_local(300, 0), tostring(player.getOnCourtNum(i)).." "..tostring(power[i]).." "..tostring(finished[i]))
    end
    -- debugEngine:gui_debug_msg(CGeoPoint:new_local(-3000, 0), "recordedballSpeed: "..tostring(ballSpeed))
    debugEngine:gui_debug_msg(CGeoPoint:new_local(-3000, 0), "recordedDist: "..tostring(dist))
    debugEngine:gui_debug_msg(CGeoPoint:new_local(-3000, 200), "currentNum: "..tostring(currentNum))
    debugEngine:gui_debug_msg(CGeoPoint:new_local(-3000, 400), "minPower: "..tostring(minPower))
    debugEngine:gui_debug_msg(CGeoPoint:new_local(-3000, 600), "maxPower: "..tostring(maxPower))
end

gPlayTable.CreatePlay{

firstState = "Prepare",

["Prepare"] = {
    switch = function()
        if bufcnt(true, 100) then
            return static and "Test" or "DynamicTest"
        end
    end,
    [available(1)] = task.goCmuRush(lineUpPos(1), 0, _, flag.allow_dss),
    [available(2)] = task.goCmuRush(lineUpPos(2), 0, _, flag.allow_dss),
    [available(3)] = task.goCmuRush(lineUpPos(3), 0, _, flag.allow_dss),
    [available(4)] = task.goCmuRush(lineUpPos(4), 0, _, flag.allow_dss),
    [available(5)] = task.goCmuRush(lineUpPos(5), 0, _, flag.allow_dss),
    [available(6)] = task.goCmuRush(lineUpPos(6), 0, _, flag.allow_dss),
    [available(7)] = task.goCmuRush(lineUpPos(7), 0, _, flag.allow_dss),
    [available(8)] = task.goCmuRush(lineUpPos(8), 0, _, flag.allow_dss),
    [available(9)] = task.goCmuRush(lineUpPos(9), 0, _, flag.allow_dss),
    [available(10)] = task.goCmuRush(lineUpPos(10), 0, _, flag.allow_dss),
    [available(11)] = task.goCmuRush(lineUpPos(11), 0, _, flag.allow_dss),
    match = ""
},

["Test"] = {
    switch = function()
        if kickedNum() ~= -1 then
            dist = 0
            waitFlag = true
            currentNum = kickedNum() 
            cycle = vision:getCycle() 
        end
        if waitFlag and (vision:getCycle() - cycle > 20) then
            waitFlag = false
            recordDataStatic(currentNum)
        end
        showDebug()
    end,
    [available(1)] = task.openSpeed(0, 0, 0, 0, _, flag.kick, _, getPower(1)),
    -- [available(2)] = task.openSpeed(0, 0, 0, 0, _, flag.kick, _, getPower(2)),
    -- [available(3)] = task.openSpeed(0, 0, 0, 0, _, flag.kick, _, getPower(3)),
    -- [available(4)] = task.openSpeed(0, 0, 0, 0, _, flag.kick, _, getPower(4)),
    -- [available(5)] = task.openSpeed(0, 0, 0, 0, _, flag.kick, _, getPower(5)),
    -- [available(6)] = task.openSpeed(0, 0, 0, 0, _, flag.kick, _, getPower(6)),
    -- [available(7)] = task.openSpeed(0, 0, 0, 0, _, flag.kick, _, getPower(7)),
    -- [available(8)] = task.openSpeed(0, 0, 0, 0, _, flag.kick, _, getPower(8)),
    -- [available(9)] = task.openSpeed(0, 0, 0, 0, _, flag.kick, _, getPower(9)),
    -- [available(10)] = task.openSpeed(0, 0, 0, 0, _, flag.kick, _, getPower(10)),
    -- [available(11)] = task.openSpeed(0, 0, 0, 0, _, flag.kick, _, getPower(11)),
    match = ""
},

["DynamicTest"] = {
    switch = function()
        updateDynamicNum()
        if kickedNum() ~= -1 then
            dist = 0
            waitFlag = true
            cycle = vision:getCycle() 
        end
        if waitFlag and (vision:getCycle() - cycle > 20) then
            record = true
            waitFlag = false
        end
        if record then
            recordDataDynamic(currentNum)
        end
        showDebug()
    end,
    [available(1)] = dynamicTask(1),
    [available(2)] = dynamicTask(2),
    [available(3)] = dynamicTask(3),
    [available(4)] = dynamicTask(4),
    [available(5)] = dynamicTask(5),
    [available(6)] = dynamicTask(6),
    [available(7)] = dynamicTask(7),
    [available(8)] = dynamicTask(8),
    [available(9)] = dynamicTask(9),
    [available(10)] = dynamicTask(10),
    [available(11)] = dynamicTask(11),
    match = ""
},

name = "TestMinPower",
applicable ={
    exp = "a",
    a = true
},
attribute = "attack",
timeout = 99999
}