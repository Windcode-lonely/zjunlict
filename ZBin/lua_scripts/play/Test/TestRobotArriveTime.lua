local startPos = CGeoPoint:new_local(0, -2000)
local posA = CGeoPoint:new_local(-2000, -1500)
local posB = CGeoPoint:new_local(-1600, -1500)

local startTime = 0
local showtime = true -- 是否显示时间

local function showTime()
  local socket = require("socket")
  local currentTime = socket.gettime()
  local timeDiff = currentTime - startTime
  debugEngine:gui_debug_msg(CGeoPoint:new_local(-700, 1350), string.format("UsedTime: %.2f", timeDiff))
end

gPlayTable.CreatePlay{
    firstState = "init",
    ["init"] = {
        switch = function ()
            if bufcnt(player.toTargetDist("Kicker")<200, 30) then
                return "toA"
            end
        end,
        Kicker = task.goCmuRush(startPos, 1.57),
        match = ""
    },
    ["toA"] = {
        switch = function ()
            if bufcnt(true, 40) then
                if showtime then
                    local socket = require("socket")
                    startTime = socket.gettime()
                end
                return "toB"
            end
        end,
        Kicker = task.goCmuRush(posA, 0),
        match = ""
    },
    ["toB"] = {
        switch = function ()
            if showtime then
                showTime()
            end
        end,
        Kicker = task.goCmuRush(posB, 0),
        match = ""
    },



    name = "TestRobotArriveTime",
    applicable ={
        exp = "a",
        a = true,
    },
    attribute = "attack",
    timeout = 99999
}