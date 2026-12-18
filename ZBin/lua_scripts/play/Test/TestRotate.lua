local lockPos = CGeoPoint:new_local(0, 0)  -- 初始化默认位置

gPlayTable.CreatePlay{      

    firstState = "pos1",

    ["pos1"] = {
        switch = function()
            if lockPos:x() == 0 and lockPos:y() == 0 then
                lockPos = player.pos("Goalie")  -- 第一次更新到实际位置
            end
            if bufcnt(math.abs(player.rawDir("Goalie")) < 5, 100) then
                return "pos2"
            end
        end,
        Goalie = task.goCmuRush(lockPos, 0), 
        match = "[G]"
    },

    ["pos2"] = {
        switch = function()
            if bufcnt(math.abs(player.rawDir("Goalie") - math.pi) < 5, 100) then
                return "pos1"
            end
        end,
        Goalie = task.goCmuRush(lockPos, math.pi),
        match = "[G]"
    },

    name = "TestRotate",
    applicable ={
        exp = "a",
        a = true
    },
    attribute = "attack",
    timeout = 99999
    }