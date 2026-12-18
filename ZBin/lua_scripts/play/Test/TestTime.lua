-- 测试接球
local TIME_UPVALUE = 120
local error = 200
local x = -3000
local y = 2500

local last_time = math.random(TIME_UPVALUE)
local last_target = CGeoPoint:new_local(math.random(-1000,4000),math.random(-4000,500))
-- local last_target = CGeoPoint:new_local(math.random(-200-500,200-500),math.random(500,1000))
local last_dir = math.random() * math.pi*2 - math.pi
-- local last_dir = math.random() * math.pi/2 - math.pi/4
local last_vel = CVector:new_local(math.random(-1000,4000),math.random(-4000,1000)) -- cmurush到点速度
-- local last_velx = math.random(3000,4000) -- step阶跃速度

local isChase = false
local kickPos = CGeoPoint:new_local(x,y)
local receivePos = CGeoPoint:new_local(x+500,y) --(-1000,3000)--(0,3700)--(500,1900)--(-650,-1500)--(0,3000)p2000 --(-300,1500)--(-350,1000)    --(-700,0)
local kickPower = 2500 --2000,3000,4000,5000
if isChase then
    kickPower = messinew:getPassVel() * 0.95
end

local function change()
    last_time = math.random(TIME_UPVALUE)
    last_dir = math.random() * math.pi*2 - math.pi
    -- last_dir = math.random() * math.pi/2 - math.pi/4
    last_target = CGeoPoint:new_local(math.random(-1000,4000),math.random(-4000,500))
    -- last_target = CGeoPoint:new_local(math.random(-200-500,200-500),math.random(500,1000))
    last_vel = CVector:new_local(math.random(-4000,4000),math.random(4000,4000))
    -- last_velx = math.random(3000,4000)
end

local function target()
    return last_target
end
local function time()
    return last_time
end
local function vel()
    return last_vel
end
local function velx()
    return last_velx
end

local startTime = 0
local showtime = true -- 是否显示时间

local function showTime()
  local socket = require("socket")
  local currentTime = socket.gettime()
  local timeDiff = currentTime - startTime
  debugEngine:gui_debug_msg(CGeoPoint:new_local(-700, 1350), string.format("UsedTime: %.2f", timeDiff))
end

gPlayTable.CreatePlay{
    firstState = "single",
    -- firstState = "init",
    ["init"] = {
        switch = function ()
            -- debugEngine:gui_debug_arc(target(),error,0,360,3)
            -- debugEngine:gui_debug_line(player.pos("Goalie"),target(),3)
            if bufcnt((ball.pos()-kickPos):mod() < 300, 10) and player.toTargetDist("Assister") < error then
                -- change()

                return "shoot"
            end
        end,
        Leader = function ()
            return task.fetchBall(kickPos, _, true)
            -- return task.goCmuRush(kickPos, 1.57)
        end,
        -- Assister = task.goCmuRush(function ()
        --     return last_target
        -- end, function ()
        --     return last_dir
        --     -- return 0
        -- end,_,_,_
        -- ,function ()
        --     -- return last_vel
        --     return CVector:new_local(0,0)
        -- end),
        Assister = task.goCmuRush(receivePos, 1.57),
        match = "(LA)"
    },
    ["shoot"] = {
        switch = function ()
            -- debugEngine:gui_debug_msg(CGeoPoint:new_local(0,-1000),"last_velx:"..velx(),3)
            -- debugEngine:gui_debug_arc(CGeoPoint:new_local(-500,2000),error,0,360,3)
            -- debugEngine:gui_debug_line(player.pos("Goalie"),CGeoPoint:new_local(-500,2000),3)
            if showtime then
                local socket = require("socket")
                startTime = socket.gettime()
            end

            if player.kickBall("Leader") then
                return "getball"
            end
        end,
        -- Leader = task.zget(function ()
        --     return player.pos("Assister")
        -- end
        -- ,_,kickPower,flag.kick),   -- CGeoPoint:new_local(0,0),_,kickPower,flag.kick),
        Leader = task.zget(CGeoPoint:new_local(x+0,-4500),_,kickPower,flag.kick),
        Assister = task.stop(),
        match = "{LA}"--"[K]"
    },
    ["getball"] = {
        switch = function ()
            -- debugEngine:gui_debug_msg(CGeoPoint:new_local(0,-1000),"time:"..time(),3)
            -- debugEngine:gui_debug_arc(target(),error,0,360,3)
            -- debugEngine:gui_debug_line(player.pos("Goalie"),target(),3)
            if showtime then
                showTime()
            end
            if player.kickBall("Assister") then                --time()) then
                change()
                return "init"
            end
        end,
        Assister = task.zget(_,_,2300,flag.dribble + flag.safe + flag.rush + flag.kick),
        Leader = task.stop(),
        -- match = "[G]"
        match = "{LA}"
    },

    ["single"] = {
        switch = function ()
            -- debugEngine:gui_debug_arc(target(),error,0,360,3)
            -- debugEngine:gui_debug_line(player.pos("Goalie"),target(),3)
            if bufcnt((ball.pos()-kickPos):mod() < 300, 10)then
                -- change()

                return "kick"
            end
        end,
        Leader = function ()
            return task.fetchBall(kickPos, _, true)
            -- return task.goCmuRush(kickPos, 1.57)
        end,
        match = "(L)"
    },
    ["kick"] = {
        switch = function ()
            -- debugEngine:gui_debug_msg(CGeoPoint:new_local(0,-1000),"last_velx:"..velx(),3)
            -- debugEngine:gui_debug_arc(CGeoPoint:new_local(-500,2000),error,0,360,3)
            -- debugEngine:gui_debug_line(player.pos("Goalie"),CGeoPoint:new_local(-500,2000),3)
            if player.kickBall("Leader") then
                return "gocmu"
            end
        end,
        -- Leader = task.zget(function ()
        --     return player.pos("Assister")
        -- end
        -- ,_,kickPower,flag.kick),   -- CGeoPoint:new_local(0,0),_,kickPower,flag.kick),
        Leader = task.zget(CGeoPoint:new_local(x,-4500),_,kickPower,flag.kick),
        match = "{L}"--"[K]"
    },
    ["gocmu"] = {
        switch = function ()
            -- debugEngine:gui_debug_msg(CGeoPoint:new_local(0,-1000),"last_velx:"..velx(),3)
            -- debugEngine:gui_debug_arc(CGeoPoint:new_local(-500,2000),error,0,360,3)
            -- debugEngine:gui_debug_line(player.pos("Goalie"),CGeoPoint:new_local(-500,2000),3)
            if showtime then
                local socket = require("socket")
                startTime = socket.gettime()
            end

            if bufcnt(true,10) then
                return "rush"
            end
        end,
        -- Leader = task.zget(function ()
        --     return player.pos("Assister")
        -- end
        -- ,_,kickPower,flag.kick),   -- CGeoPoint:new_local(0,0),_,kickPower,flag.kick),
        Leader = task.goCmuRush(receivePos, 1.57),
        match = "{L}"--"[K]"
    },
    ["rush"] = {
        switch = function ()
            -- debugEngine:gui_debug_msg(CGeoPoint:new_local(0,-1000),"time:"..time(),3)
            -- debugEngine:gui_debug_arc(target(),error,0,360,3)
            -- debugEngine:gui_debug_line(player.pos("Goalie"),target(),3)
            if showtime then
                showTime()
            end
            if player.kickBall("Leader") then                --time()) then
                change()
                return "single"
            end
        end,
        Leader = task.zget(_,_,2300,flag.dribble + flag.safe + flag.rush + flag.kick),
        -- match = "[G]"
        match = "{L}"
    },


    name = "TestTime",
    applicable ={
        exp = "a",
        a = true,
    },
    attribute = "attack",
    timeout = 99999
}