-- wang lijie write
-- go rectangle and avoid restricted zone to test ground
local testPos = {
    CGeoPoint:new_local(-2500, -3500),
    CGeoPoint:new_local(-2500, 3500),
    CGeoPoint:new_local(-3500, 3500),
    CGeoPoint:new_local(-3500, -3500),
    CGeoPoint:new_local(3500, -3500),
    CGeoPoint:new_local(-3500, -3500),
    CGeoPoint:new_local(3500, -3500),
    CGeoPoint:new_local(-3500, -3500),
    CGeoPoint:new_local(-4050,-1950),
    CGeoPoint:new_local(-4050,1850),
    CGeoPoint:new_local(-6000,1850),
    CGeoPoint:new_local(-6000,4500)
}

gPlayTable.CreatePlay{      

    firstState = "pos1",
    
    -- ["pos1"] = {
    --     switch = function()
    --         if bufcnt(player.toTargetDist('Goalie')<100, 10) then
    --             return "pos2"
    --         end
    --     end,

    --     Goalie = task.goCmuRush(testPos[1], player.toTargetDir(testPos[1], "Goalie")),
    --     match = "[G]"
    -- },
    
    -- ["pos2"] = {
    --     switch = function()
    --         if bufcnt(player.toTargetDist('Goalie')<100, 10) then
    --             return "pos3"
    --         end
    --     end,
    --     Goalie = task.goCmuRush(testPos[2], player.toTargetDir(testPos[2], "Goalie")),
    --     match = "[G]"
    -- },
    
    -- ["pos3"] = {
    --     switch = function()
    --         if bufcnt(player.toTargetDist('Goalie')<100, 10) then
    --             return "pos4"
    --         end
    --     end,
    --     Goalie = task.goCmuRush(testPos[3], player.toTargetDir(testPos[3], "Goalie")),
    --     match = "[G]"
    -- },

    -- ["pos4"] = {
    --     switch = function()
    --         if bufcnt(player.toTargetDist('Goalie')<100, 10) then
    --             return "pos1"
    --         end
    --     end,
    --     Goalie = task.goCmuRush(testPos[4], player.toTargetDir(testPos[4], "Goalie")),
    --     match = "[G]"
    -- },
        ["pos1"] = {
        switch = function()
            if bufcnt(player.toTargetDist('Kicker')<500, 100) then
                return "pos2"
            end
        end,

        Kicker = task.goCmuRush(testPos[1], math.pi * 0.75),
        match = "[K]"
    },
    
    ["pos2"] = {
        switch = function()
            if bufcnt(player.toTargetDist('Kicker')<500, 100) then
                return "pos1"
            end
        end,
        Kicker = task.goCmuRush(testPos[2], 0),
        match = "[K]"
    },
    
    ["pos3"] = {
        switch = function()
            if bufcnt(player.toTargetDist('Goalie')<100, 10) then
                return "pos4"
            end
        end,
        Goalie = task.goCmuRush(testPos[3], math.pi*0.5),
        match = "[G]"
    },

    ["pos4"] = {
        switch = function()
            if bufcnt(player.toTargetDist('Goalie')<100, 10) then
                return "pos5"
            end
        end,
        Goalie = task.goCmuRush(testPos[4], math.pi*0.25),
        match = "[G]"
    },

    ["pos5"] = {
        switch = function()
            if bufcnt(player.toTargetDist('Goalie')<10, 10) then
                return "pos6"
            end
        end,
        Goalie = task.goCmuRush(testPos[5],0),
        match = "[G]"
    },

    ["pos6"] = {
        switch = function()
            if bufcnt(player.toTargetDist('Goalie')<10, 10) then
                return "pos1"
            end
        end,
        Goalie = task.goCmuRush(testPos[6],0),
        match = "[G]"
    },

    ["pos7"] = {
        switch = function()
            if bufcnt(player.toTargetDist('Goalie')<10, 10) then
                return "pos8"
            end
        end,
        Goalie = task.goCmuRush(testPos[7],0),
        match = "[G]"
    },

    ["pos8"] = {
        switch = function()
            if bufcnt(player.toTargetDist('Goalie')<10, 10) then
                return "pos9"
            end
        end,
        Goalie = task.goCmuRush(testPos[8],0),
        match = "[G]"
    },

    ["pos9"] = {
        switch = function()
            if bufcnt(player.toTargetDist('Goalie')<10, 10) then
                return "pos10"
            end
        end,
        Goalie = task.goCmuRush(testPos[9],0),
        match = "[G]"
    },

    ["pos10"] = {
        switch = function()
            if bufcnt(player.toTargetDist('Goalie')<10, 10) then
                return "pos11"
            end
        end,
        Goalie = task.goCmuRush(testPos[10],0),
        match = "[G]"
    },

    ["pos11"] = {
        switch = function()
            if bufcnt(player.toTargetDist('Goalie')<10, 10) then
                return "pos12"
            end
        end,
        Goalie = task.goCmuRush(testPos[11],0),
        match = "[G]"
    },

    ["pos12"] = {
        switch = function()
            if bufcnt(player.toTargetDist('Goalie')<10, 10) then
                return "pos1"
            end
        end,
        Goalie = task.goCmuRush(testPos[12],0),
        match = "[G]"
    },
    name = "TestRectangle",
    applicable ={
        exp = "a",
        a = true
    },
    attribute = "attack",
    timeout = 99999
    }


 
