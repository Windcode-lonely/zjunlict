-- 测试分档：下发力度和目标接球点的映射是否合适
local isChip = true -- 测试平射or挑射
local power = 5 * (10  +1 +1 +1  +1  +1  +1 +1  +1 +1  +1  +1  +1    ) -- 测试力度，无分档处理

local kickFlag = flag.kick + flag.dribble
if isChip then
    kickFlag = kickFlag + flag.chip
end

local targetAngle = 0
local changeTime = 60

local outputFileName = "dddata.csv"  -- 文件路径

-- 示例数据来源（你应该替换为你真实的测试数据来源）
local function getTestData()
    local d1 = player.posX("Kicker")
    local d2 = player.posY("Kicker")
    local d4 = player.rawVel("Kicker"):x()
    local d5 = player.rawVel("Kicker"):y()
    local d6 = player.rawRotVel("Kicker")
    local d3= player.dir("Kicker")
    return d1, d2, d3, d4, d5, d6
end

-- 数据写入函数
function recorddata()
        local d1, d2, d3, d4, d5, d6 = getTestData()
        local file = io.open(outputFileName, "a")  -- "a" 模式追加写入
        if file then
            file:write(string.format("%.3f,%.3f,%.3f,%.3f,%.3f,%.3f\n", d1, d2, d3, d4, d5, d6))
            file:close()
        end
end


gPlayTable.CreatePlay{
    -- firstState = "dribble",
    firstState = "record",
    -- firstState = "turn",
    ["dribble"] = {
        switch = function ()
            if bufcnt(true,90) then
                return "kick"
            end
        end,
        Leader = task.openSpeed(0,0,0,0,0,function ()
            return flag.dribble
        end,_,_),
        match = "(L)"
    },
    ["kick"] = {
        switch = function ()
            if player.kickBall("Leader") then
                return "stop"
            end
        end,
        Leader = task.openSpeed(0,0,0,0,0,function ()
            return kickFlag
        end,_,power),
        match = "{L}"
    },
    ["stop"] = {
        switch = function ()
            
        end,
        Leader = task.stop(),
        match = "{L}"
    },
    ["record"] = {
        switch = function ()
            recorddata()
        end,
        Kicker = task.stop(),
        match = ""
    },
    ["turn"] = {
        switch = function ()
            if bufcnt(true, changeTime) then
                targetAngle = targetAngle + math.random(-1, 1) * math.pi / 180.0 * 10
                return "turn1"
            end
        end,
        Kicker = task.goCmuRush(function ()
            return CGeoPoint:new_local(player.posX("Kicker"),player.posY("Kicker"))
        end,
        function ()
            return targetAngle
        end,_,flag.use_dir),
        match = ""
    },
    ["turn1"] = {
        switch = function ()
            if bufcnt(true, changeTime) then
                targetAngle = targetAngle + math.random(-1, 1) * math.pi / 180.0 * 10
                return "turn"
            end
        end,
        Kicker = task.goCmuRush(function ()
            return CGeoPoint:new_local(player.posX("Kicker"),player.posY("Kicker"))
        end,
        function ()
            return targetAngle
        end,_,flag.use_dir),
        match = ""
    },
    name = "TestKickStatic",
    applicable ={
        exp = "a",
        a = true,
    },
    attribute = "attack",
    timeout = 99999
}