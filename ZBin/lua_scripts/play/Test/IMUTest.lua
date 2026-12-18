local testPos = {
    CGeoPoint:new_local(4000, -3000),
    CGeoPoint:new_local(-4000, 3000),
    CGeoPoint:new_local(-4000, -3000),
    CGeoPoint:new_local(4000, 3000),
    CGeoPoint:new_local(5800, 1800),
}
local randomPos = {
    CGeoPoint:new_local(0, 0),
    CGeoPoint:new_local(0, 0),
    CGeoPoint:new_local(0, 0),
    CGeoPoint:new_local(0, 0),
}
local randomDir = {
    0,
    0,
    0,
    0,
}
local forbidonPos = {
    CGeoPoint:new_local(5500, 2000),
    CGeoPoint:new_local(4000, 0),
    CGeoPoint:new_local(-6000, 0),
}

local carID_list = {15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0}
-- Kicker = 15

local angle = 0
local radius = 2000
local center = CGeoPoint:new_local(0,0)
local t = 1
local counter = 1
local revflag = 0
local ramdomflag = 0
local randompoint = CGeoPoint:new_local(1000, 0)
local randomdir = 0

local getToatalCarNum = function()
    return function()
        local total = 0
        for i = 0, 15, 1 do
            if player.valid(i) then
                total = total + 1
            end
        end
        return total
    end
end

local getRandomPoint = function()
    return function()
        if randomflag == 1 then
            r2 = math.random(-2100, 2100) -- 将范围从-1到1更改为-4000到4000
            if r2 < 1850 and r2 > -1850 then
                r1 = math.random(1000, 4000)
            else
                r1 = math.random(1000, 5800)
            end
            debugEngine:gui_debug_line(randompoint,CGeoPoint:new_local(r1, r2),4)
            randompoint = CGeoPoint:new_local(r1, r2)
            return randompoint
        else
            return randompoint
        end
    end
end

local getRandomDir = function()
    return function()
        if randomflag == 1 then
            r = math.random(-3.14, 3.14)
            randomdir = r
            return randomdir
        else
            return randomdir
        end
    end
end

local car = function(n)
    return function()
        return carID_list[n]
    end
end

local getTurnPoint = function(n)
    return function()
        -- local x = -4000 + 500 * (n-1)
        local x = 4000
        local y = -4000 + 500 * (n-1)
        return CGeoPoint:new_local(x, y)
    end
end

local getTurnDir = function()
    return function()
        local dir = (counter-1) / t * 3.14
        if revflag == 1 then
            dir = -dir
        end
        return dir
    end
end

local runPointEnd = function()
    local cnt = 0
    local total = getToatalCarNum()()
    return function()
        for i = 15, 0, -1 do
            if player.valid(i) then
                local aimindex = 15 - i + 1
                -- if aimindex > total then
                --     aimindex = aimindex - total
                -- end
                if (player.pos(i):dist(getTurnPoint(aimindex)()) < 50) then
                    cnt = cnt + 1
                end
            end
        end
        debugEngine:gui_debug_msg(CGeoPoint:new_local(-2000, 2000), cnt, string.format("%d", cnt))
        if cnt == total then
            return true
        end
        return false
    end
end

function show_rectangle_raw()
    debugEngine:gui_debug_line(testPos[1], testPos[2], 4)
    debugEngine:gui_debug_line(testPos[2], testPos[3], 4)
    debugEngine:gui_debug_line(testPos[3], testPos[4], 4)
    debugEngine:gui_debug_line(testPos[4], testPos[1], 4)
    debugEngine:gui_debug_line(testPos[1], testPos[3], 4)
    debugEngine:gui_debug_line(testPos[2], testPos[4], 4)

    debugEngine:gui_debug_line(randomPos[3], randomPos[4], 4)
    debugEngine:gui_debug_line(randomPos[4], randomPos[1], 4)
    debugEngine:gui_debug_line(randomPos[1], randomPos[3], 4)
    debugEngine:gui_debug_line(randomPos[2], randomPos[4], 4)

    debugEngine:gui_debug_msg(CGeoPoint:new_local(-2000, 1800), t, string.format("%d", t))
end

gPlayTable.CreatePlay {

    -- firstState = "goRandomPos", --全场地随机跑点测试
    -- firstState = "TurnArr", --原地旋转角度PID测试
    firstState = "goForbidon", --禁区边缘跑点测试
    -- firstState = "goRandomPos2",

    ["goRandomPos"] = {
        switch = function()
            debugEngine:gui_debug_msg(CGeoPoint:new_local(-2000, 1800), t, string.format("%d", t))
            if (bufcnt(player.pos(1):dist(randompoint) < 50, 30)) then
                return "upDateRandomPos"
            end
        end,
        Kicker = task.goCmuRush(getRandomPoint(), getRandomDir(), _, false),
        match = ""
    },

    ["upDateRandomPos"] = {
        switch = function()
            randomflag = 1
            randomPos[t] = getRandomPoint()()
            randomDir[t] = getRandomDir()()
            randomflag = 0
            return "goRandomPos"
        end,
        match = ""
    },

    ["goRandomPos2"] = {
        switch = function()
            debugEngine:gui_debug_msg(CGeoPoint:new_local(-2000, 1800), t, string.format("%d", t))
            if (bufcnt(player.pos(1):dist(randompoint) < 50, 30) or bufcnt(true, 100)) then
                return "upDateRandomPos2"
            end
        end,
        Kicker = task.goCmuRush(getRandomPoint(), getRandomDir(), _, false),
        match = ""
    },

    ["upDateRandomPos2"] = {
        switch = function()
            randomflag = 1
            randomPos[t] = getRandomPoint()()
            randomDir[t] = getRandomDir()()
            randomflag = 0
            return "goRandomPos2"
        end,
        match = ""
    },

    ["goForbidon"] = {
        switch = function()
            debugEngine:gui_debug_msg(CGeoPoint:new_local(-2000, 1800), t, string.format("%d", t))
            if (bufcnt(player.pos(2):dist(forbidonPos[3]) < 50, 30)) then
                return "goForbidon2"
            end
        end,
        -- Kicker = task.goCmuRush(forbidonPos[3], 0, _, false),
        Goalie = task.goCmuRush(forbidonPos[3], 0, _, false),
        match = ""
    },

    ["goForbidon2"] = {
        switch = function()
            debugEngine:gui_debug_msg(CGeoPoint:new_local(-2000, 1800), t, string.format("%d", t))
            if (bufcnt(player.pos(4):dist(forbidonPos[2]) < 50, 30)) then
                return "goForbidon"
            end
        end,
        Kicker = task.goCmuRush(forbidonPos[2], 3.14, _, false),
        match = ""
    },

    ["TurnArr"] = {
        switch = function()
            -- debugEngine:gui_debug_msg(CGeoPoint:new_local(-2000, 1800), t, string.format("%d", t))
            local total = getToatalCarNum()()
            debugEngine:gui_debug_msg(CGeoPoint:new_local(-2000, 1800), total, string.format("%d", total))
            if (bufcnt(runPointEnd()(), 30)) then
                return "Turn"
            end
        end,
        [car(1)] = task.goCmuRush(getTurnPoint(1),0,_,false),
        [car(2)] = task.goCmuRush(getTurnPoint(2),0,_,false),
        [car(3)] = task.goCmuRush(getTurnPoint(3),0,_,false),
        [car(4)] = task.goCmuRush(getTurnPoint(4),0,_,false),
        [car(5)] = task.goCmuRush(getTurnPoint(5),0,_,false),
        [car(6)] = task.goCmuRush(getTurnPoint(6),0,_,false),
        [car(7)] = task.goCmuRush(getTurnPoint(7),0,_,false),
        [car(8)] = task.goCmuRush(getTurnPoint(8),0,_,false),
        [car(9)] = task.goCmuRush(getTurnPoint(9),0,_,false),
        [car(10)] = task.goCmuRush(getTurnPoint(10),0,_,false),
        [car(11)] = task.goCmuRush(getTurnPoint(11),0,_,false),
        [car(12)] = task.goCmuRush(getTurnPoint(12),0,_,false),
        [car(13)] = task.goCmuRush(getTurnPoint(13),0,_,false),
        [car(14)] = task.goCmuRush(getTurnPoint(14),0,_,false),
        [car(15)] = task.goCmuRush(getTurnPoint(15),0,_,false),
        [car(16)] = task.goCmuRush(getTurnPoint(16),0,_,false),

        match = ""
    },

    ["Turn"] = {
        switch = function()
            debugEngine:gui_debug_msg(CGeoPoint:new_local(-2000, 2000), counter, string.format("%d", counter))
            debugEngine:gui_debug_msg(CGeoPoint:new_local(-2000, 1800), t, string.format("%d", t))
            if (bufcnt(true, 200)) then
                counter = counter + 1
                if counter > t + 1 then
                    counter = 1
                    t = t + 1
                    if t > 10 then
                        t = 1
                        revflag = 1
                        return "TurnRev"
                    end
                end
                return "Turn"
            end
        end,
        [car(1)] = task.goCmuRush(getTurnPoint(1),getTurnDir(),_,false),
        [car(2)] = task.goCmuRush(getTurnPoint(2),getTurnDir(),_,false),
        [car(3)] = task.goCmuRush(getTurnPoint(3),getTurnDir(),_,false),
        [car(4)] = task.goCmuRush(getTurnPoint(4),getTurnDir(),_,false),
        [car(5)] = task.goCmuRush(getTurnPoint(5),getTurnDir(),_,false),
        [car(6)] = task.goCmuRush(getTurnPoint(6),getTurnDir(),_,false),
        [car(7)] = task.goCmuRush(getTurnPoint(7),getTurnDir(),_,false),
        [car(8)] = task.goCmuRush(getTurnPoint(8),getTurnDir(),_,false),
        [car(9)] = task.goCmuRush(getTurnPoint(9),getTurnDir(),_,false),
        [car(10)] = task.goCmuRush(getTurnPoint(10),getTurnDir(),_,false),
        [car(11)] = task.goCmuRush(getTurnPoint(11),getTurnDir(),_,false),
        [car(12)] = task.goCmuRush(getTurnPoint(12),getTurnDir(),_,false),
        [car(13)] = task.goCmuRush(getTurnPoint(13),getTurnDir(),_,false),
        [car(14)] = task.goCmuRush(getTurnPoint(14),getTurnDir(),_,false),
        [car(15)] = task.goCmuRush(getTurnPoint(15),getTurnDir(),_,false),
        [car(16)] = task.goCmuRush(getTurnPoint(16),getTurnDir(),_,false),

        match = ""
    },

    ["TurnRev"] = {
        switch = function()
            debugEngine:gui_debug_msg(CGeoPoint:new_local(-2000, 2000), counter, string.format("%d", counter))
            debugEngine:gui_debug_msg(CGeoPoint:new_local(-2000, 1800), t, string.format("%d", t))
            if (bufcnt(true, 200)) then
                counter = counter + 1
                if counter > t + 1 then
                    counter = 1
                    t = t + 1
                    if t > 10 then
                        t = 1
                        revflag = 0
                        return "Turn"
                    end
                end
                return "TurnRev"
            end
        end,
        [car(1)] = task.goCmuRush(getTurnPoint(1),getTurnDir(),_,false),
        [car(2)] = task.goCmuRush(getTurnPoint(2),getTurnDir(),_,false),
        [car(3)] = task.goCmuRush(getTurnPoint(3),getTurnDir(),_,false),
        [car(4)] = task.goCmuRush(getTurnPoint(4),getTurnDir(),_,false),
        [car(5)] = task.goCmuRush(getTurnPoint(5),getTurnDir(),_,false),
        [car(6)] = task.goCmuRush(getTurnPoint(6),getTurnDir(),_,false),
        [car(7)] = task.goCmuRush(getTurnPoint(7),getTurnDir(),_,false),
        [car(8)] = task.goCmuRush(getTurnPoint(8),getTurnDir(),_,false),
        [car(9)] = task.goCmuRush(getTurnPoint(9),getTurnDir(),_,false),
        [car(10)] = task.goCmuRush(getTurnPoint(10),getTurnDir(),_,false),
        [car(11)] = task.goCmuRush(getTurnPoint(11),getTurnDir(),_,false),
        [car(12)] = task.goCmuRush(getTurnPoint(12),getTurnDir(),_,false),
        [car(13)] = task.goCmuRush(getTurnPoint(13),getTurnDir(),_,false),
        [car(14)] = task.goCmuRush(getTurnPoint(14),getTurnDir(),_,false),
        [car(15)] = task.goCmuRush(getTurnPoint(15),getTurnDir(),_,false),
        [car(16)] = task.goCmuRush(getTurnPoint(16),getTurnDir(),_,false),

        match = ""
    },
    

    name = "IMUTest",
    applicable = {
        exp = "a",
        a = true
    },
    attribute = "attack",
    timeout = 99999

}
