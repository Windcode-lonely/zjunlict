-- 记录球速，以测试球两段减速的加速度 2025.02 tyy

-- 可选参数
local STORE_DATA = true    -- 存储数据
local CONSTPOWER = true    -- 是否固定踢球速度
local const_power = 2000
local start_power = 1000    -- 起始球速
local max_power = 2800
local _flag_flat = flag.kick + flag.dribble
local _flag_chip = flag.kick + flag.chip + flag.dribble
local _flag = _flag_flat    -- 平射/挑射
local posA = CGeoPoint:new_local(4000, -3000)   -- 两点间传球
local posB = CGeoPoint:new_local(4000, 3000)

local gap = 30              -- 加速度计算相关参数
local slidingDiv = 15
local rollingDiv = 2




local i = 0
local SIDE = true
local vel_table = {} 
local x_table = {}
local y_table = {}
local rolling_friction_table = {}
local sliding_friction_table = {}
local average_rolling_friction_table = {}
local average_sliding_friction_table = {}

getTempPower = function()
    return function ()
        if CONSTPOWER then
            return const_power
        end
        if start_power+500*i>max_power then
            i = 0
        end
        return start_power+500*i
    end
end
local pos = CGeoPoint:new_local(0,0)
local function change()
    pos = CGeoPoint:new_local(math.random(-4000,0),math.random(-3500,3500))
end
local function getPos()
    return function()
        -- return function ()
            return pos
        -- end
        -- if SIDE then
        --     return posA
        -- else
        --     return posB
        -- end
    end
end

local function getOppoPos()
    return function()
        -- if SIDE then
        --     return posB
        -- else
        --     return posA
        -- end
            return pos
    end
end

local function getAverage(tab)
    local sum = 0
    for key, i in ipairs(tab) do
        sum = sum + i
    end
    return sum/getNum(tab)
end

gPlayTable.CreatePlay{

firstState = "init",

["init"] = {
    switch = function()
        local ball2target = ball.pos() - getPos()()
        if bufcnt(ball2target:mod() < 300, 100) then
            change()
            return "state1"
        end
    end,
    Kicker = task.fetchBall(getPos(),_,true),
    match = ""
},

["state1"] = {
    switch = function()
        local p = start_power+500*i
        if CONSTPOWER then
            p = const_power
        end
        vel_table = {}
		rolling_friction_table = {}
        sliding_friction_table = {}
		x_table = {}
		y_table = {}
        debugEngine:gui_debug_msg(CGeoPoint:new_local(-1050, -1050),"power: "..p)
        if bufcnt(player.kickBall("Kicker"),1) then -- 视觉中球速刚出嘴有短暂的加速过程，根据实验观察，省略前10帧大概足够
            i = i+1
            SIDE = not SIDE
            return "wait"
        end
    end,
    Kicker = task.zget(CGeoPoint:new_local(6000,0), _, getTempPower, _flag),
    -- Kicker = task.zget(getOppoPos(), _, getTempPower, _flag),
    match = ""
},

["wait"] = {
    switch = function()
        if bufcnt(true, 10) then
            return "stop"
        end
    end,
    Kicker = task.stop(),
    match = ""
},

["stop"] = {
    switch = function()
        table.insert(vel_table, ball.velMod())
		table.insert(x_table, ball.posX())
		table.insert(y_table, ball.posY())
        if bufcnt(ball.velMod() < 100, 10) then
            return "calstate"
        end
    end,
    Kicker = task.stop(),
    match = ""
},
    
["calstate"] = {
    switch = function()
        local ballSpeed = ball.velMod()
        if STORE_DATA then
            local file
            -- 文件格式：球速帧数、球速序列、滑动摩擦加速度、滚动摩擦加速度
            if IS_SIMULATION then
                file = io.open("data/SIMballLog", "a")
            else 
                file = io.open("data/ballLog", "a")
            end

            if getNum(vel_table) < 2*gap + 24 then
                debugEngine:gui_debug_msg(CGeoPoint:new_local(-1050, -1150),"Lack of data, waiting to try again")
                return "state2"
            end

            local datalen = getNum(vel_table)
            local sldlen = math.floor(datalen/slidingDiv)
            local rollen = math.floor(datalen/rollingDiv)
            for i = 1, sldlen-1 do
                delta_x = math.sqrt(math.pow(x_table[i]-x_table[i+1],2) + math.pow(y_table[i]-y_table[i+1],2))
                acc = (math.pow(vel_table[i],2) - math.pow(vel_table[i+1],2)) / (2*delta_x)
                if acc > 0 then
                    table.insert(sliding_friction_table, acc)
                end
            end
            local average_sliding_friction = getAverage(sliding_friction_table)
            table.insert(average_sliding_friction_table, average_sliding_friction)

            for i = datalen-rollen+1, datalen-10-gap do
                delta_x = math.sqrt(math.pow(x_table[i]-x_table[i+gap],2) + math.pow(y_table[i]-y_table[i+gap],2))
                acc = (math.pow(vel_table[i],2) - math.pow(vel_table[i+gap],2)) / (2*delta_x)
                if acc > 0 then
                    table.insert(rolling_friction_table, acc)
                end
            end
            local average_rolling_friction = getAverage(rolling_friction_table)
            table.insert(average_rolling_friction_table, average_rolling_friction)

            file:write(datalen .. "\t"..average_sliding_friction.."\t"..average_rolling_friction.."\n")
            file:close()

            if IS_SIMULATION then
                file = io.open("data/SIMballVelLog", "a")
            else 
                file = io.open("data/ballVelLog", "a")
            end
            for i = 1, datalen do
                file:write(vel_table[i] .. "\n")
            end
            file:close()
        end
        return "state2"
    end,
    Kicker = task.stop(),
    match = ""
},

["state2"] = {
    switch = function()
        local ball2target = ball.pos() - getPos()()
        if bufcnt(ball2target:mod() < 300, 100) then
            change()
            return "state1"
        end
    end,
    Kicker = task.fetchBall(getPos(),_,true),
    match = ""
},

name = "TestBallSpeed",
applicable = {
    exp = "a",
    a = true
},

attribute = "attack",
timeout = 99999
}