local centerPos = CGeoPoint:new_local(0, 0)
local minRadius = 1000
local maxRadius = 2500
local rotateVel = math.pi / 8
local dirVel = math.pi / 4
local radiusVel = 1500

local changeTime = (maxRadius-minRadius)/radiusVel * 2 * 70

local function rectangle(radius, angle, num)
    local points = {}
    points[1] = centerPos + CVector:new_local(radius/2, 0):rotate(angle)
    points[2] = centerPos + CVector:new_local(radius/2, radius/2):rotate(angle)
    points[3] = centerPos + CVector:new_local(0, radius/2):rotate(angle)
    points[4] = centerPos + CVector:new_local(-radius/2, radius/2):rotate(angle)
    points[5] = centerPos + CVector:new_local(-radius/2, 0):rotate(angle)
    points[6] = centerPos + CVector:new_local(-radius/2, -radius/2):rotate(angle)
    points[7] = centerPos + CVector:new_local(0, -radius/2):rotate(angle)
    points[8] = centerPos + CVector:new_local(radius/2, -radius/2):rotate(angle)
    return points[num]
end

local function circle(radius, angle, num)
    local points = {}
    points[1] = centerPos + CVector:new_local(radius/2, 0):rotate(angle)
    points[2] = centerPos + CVector:new_local(radius/2, 0):rotate(angle+math.pi/4)
    points[3] = centerPos + CVector:new_local(radius/2, 0):rotate(angle+math.pi/2)
    points[4] = centerPos + CVector:new_local(radius/2, 0):rotate(angle+3*math.pi/4)
    points[5] = centerPos + CVector:new_local(radius/2, 0):rotate(angle+math.pi)
    points[6] = centerPos + CVector:new_local(radius/2, 0):rotate(angle+5*math.pi/4)
    points[7] = centerPos + CVector:new_local(radius/2, 0):rotate(angle+3*math.pi/2)
    points[8] = centerPos + CVector:new_local(radius/2, 0):rotate(angle+7*math.pi/4)
    return points[num]
end

local robotDir = 0

local startTime = 0
local nowTime = 0

local nowRadius = minRadius
local nowAngle = 0

local function getTime()
  local socket = require("socket")
  local currentTime = socket.gettime()
  local timeDiff = currentTime - startTime
  return timeDiff
end

gPlayTable.CreatePlay{
    firstState = "init",
    ["init"] = {
        switch = function ()
            if bufcnt(player.toTargetDist("a")<200, 60) then
                local socket = require("socket")
                startTime = socket.gettime()
                return "rotate"
            end
        end,
        a = task.goCmuRush(function ()
            return rectangle(minRadius, 0, 1)
        end, 0),
        b = task.goCmuRush(function ()
            return rectangle(minRadius, 0, 2)
        end, 0),
        c = task.goCmuRush(function ()
            return rectangle(minRadius, 0, 3)
        end, 0),
        d = task.goCmuRush(function ()
            return rectangle(minRadius, 0, 4)
        end, 0),
        e = task.goCmuRush(function ()
            return rectangle(minRadius, 0, 5)
        end, 0),
        f = task.goCmuRush(function ()
            return rectangle(minRadius, 0, 6)
        end, 0),
        g = task.goCmuRush(function ()
            return rectangle(minRadius, 0, 7)
        end, 0),
        h = task.goCmuRush(function ()
            return rectangle(minRadius, 0, 8)
        end, 0),
        match = "{abcdefgh}"
    },
    ["rotate"] = {
        switch = function ()
            nowTime = getTime()
            nowRadius = nowRadius + radiusVel / 70
            if nowRadius > maxRadius then
                radiusVel = -radiusVel
                nowRadius = maxRadius
            elseif nowRadius < minRadius then
                radiusVel = -radiusVel
                nowRadius = minRadius
            end
            nowAngle = rotateVel * nowTime
            robotDir = -dirVel * nowTime
            if bufcnt(true, function ()
                return changeTime
            end) then
                return "circle"
            end
        end,
        a = task.goCmuRush(function ()
            return rectangle(nowRadius, nowAngle, 1)
        end, function () return robotDir end),
        b = task.goCmuRush(function ()
            return rectangle(nowRadius, nowAngle, 2)
        end, function () return robotDir end),
        c = task.goCmuRush(function ()
            return rectangle(nowRadius, nowAngle, 3)
        end, function () return robotDir end),
        d = task.goCmuRush(function ()
            return rectangle(nowRadius, nowAngle, 4)
        end, function () return robotDir end),
        e = task.goCmuRush(function ()
            return rectangle(nowRadius, nowAngle, 5)
        end, function () return robotDir end),
        f = task.goCmuRush(function ()
            return rectangle(nowRadius, nowAngle, 6)
        end, function () return robotDir end),
        g = task.goCmuRush(function ()
            return rectangle(nowRadius, nowAngle, 7)
        end, function () return robotDir end),
        h = task.goCmuRush(function ()
            return rectangle(nowRadius, nowAngle, 8)
        end, function () return robotDir end),
        match = "{abcdefgh}"
    },
    ["circle"] = {
        switch = function ()
            nowTime = getTime()
            nowRadius = nowRadius + radiusVel / 70
            if nowRadius > maxRadius then
                radiusVel = -radiusVel
                nowRadius = maxRadius
            elseif nowRadius < minRadius then
                radiusVel = -radiusVel
                nowRadius = minRadius
            end
            nowAngle = rotateVel * nowTime
            robotDir = -dirVel * nowTime
            if bufcnt(true, function ()
                return changeTime
            end) then
                return "rotate"
            end
        end,
        a = task.goCmuRush(function ()
            return circle(nowRadius, nowAngle, 1)
        end, function () return robotDir end),
        b = task.goCmuRush(function ()
            return circle(nowRadius, nowAngle, 2)
        end, function () return robotDir end),
        c = task.goCmuRush(function ()
            return circle(nowRadius, nowAngle, 3)
        end, function () return robotDir end),
        d = task.goCmuRush(function ()
            return circle(nowRadius, nowAngle, 4)
        end, function () return robotDir end),
        e = task.goCmuRush(function ()
            return circle(nowRadius, nowAngle, 5)
        end, function () return robotDir end),
        f = task.goCmuRush(function ()
            return circle(nowRadius, nowAngle, 6)
        end, function () return robotDir end),
        g = task.goCmuRush(function ()
            return circle(nowRadius, nowAngle, 7)
        end, function () return robotDir end),
        h = task.goCmuRush(function ()
            return circle(nowRadius, nowAngle, 8)
        end, function () return robotDir end),
        match = "{abcdefgh}"
    },



    name = "settlementAnimation",
    applicable ={
        exp = "a",
        a = true,
    },
    attribute = "attack",
    timeout = 99999
}