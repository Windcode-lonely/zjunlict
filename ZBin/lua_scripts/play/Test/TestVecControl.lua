local testPos = {
    CGeoPoint:new_local(0, 0),
    CGeoPoint:new_local(-5000, 3000),
    CGeoPoint:new_local(3000, -3000),  -- CGeoPoint:new_local(-2000, 3000),   
    CGeoPoint:new_local(-3000, -3000),
    CGeoPoint:new_local(5000, 3000)
}
local DSS_FLAG = bit:_or(flag.allow_dss, flag.dodge_ball)
local translate_flag = 0
local wait_time = 100
local t = 0
local t_last = 0
local t_total = 0
local count_flag = 0
local count = 0
local real_time_rotate = function (w) -- w为圆周运动角频率
    return function ()
        local time = t
        if math.pi * time / w < math.pi / 2 then
            return math.pi / 2 -- time / w
        elseif math.pi * time / w < math.pi  then   
            return math.pi
        elseif math.pi * time / w < math.pi * 3 / 2 then      
            return math.pi * 3 / 2
        elseif math.pi * time / w < math.pi * 2 then
            return 0
        else
            time = time % (w * 2)
            -- math.pi * time / w
            if math.pi * time / w < math.pi / 2 then
                return math.pi / 2 -- time / w
            elseif math.pi * time / w < math.pi  then   
                return math.pi
            elseif math.pi * time / w < math.pi * 3 / 2 then      
                return math.pi * 3 / 2
            elseif math.pi * time / w < math.pi * 2 then
                return 0
            end
        end
    end
end
local translate = function (m, n)
    
    return function ()
        debugEngine:gui_debug_line(testPos[m],testPos[n],4)
        -- if translate_flag == 1 then
        --     return testPos[m]
        -- else
        --     return testPos[n]
        -- end
        if translate_flag == 1 then
            return task.goCmuRush(testPos[m], 0, _, DSS_FLAG, 0, CVector:new_local(0, 0))--testPos[m]
        else
            return task.goCmuRush(testPos[n], 0, _, DSS_FLAG, 0, CVector:new_local(0, 0)) --testPos[n]
        end
    end
end
local circle_traj = function (r, w) -- r为圆周运动半径，w为圆周运动角频率
    return function ()
        local time = t
        debugEngine:gui_debug_arc(testPos[1], r, 0, 360, 4)
        if math.pi * time / w < math.pi * 2 then
            return CGeoPoint:new_local(r * math.cos(math.pi * time / w), r * math.sin(math.pi * time / w))
        else
            time = time % (w * 2)
            return CGeoPoint:new_local(r * math.cos(math.pi * time / w), r * math.sin(math.pi * time / w))
        end
    end
end
local openspeed_move = function (role, vx, vy, vr)
    return function ()
        if math.abs(player.posX(role)) > 4200 or player.vel(role):x() < 0 then
        --     return task.openSpeed(0, 0, 0, 0)
        -- elseif player.posX(role) > 0 then
            return task.goCmuRush(testPos[4], 0, _, DSS_FLAG)
        else
            return task.openSpeed(vx, vy, vr)
        end
    end
end
local rotateReverse = -1
local backPos = function (role)
    return function ()
        return player.pos(role) + CVector(math.cos(rotateReverse*math.pi/2 + player.rawDir(role)), math.sin(rotateReverse*math.pi/2 + player.rawDir(role))) * (-1000)
    end
end

gPlayTable.CreatePlay{
    -- firstState = "translate",
    -- firstState = "rotate",
    -- firstState = "rotateAndTranslate",
    firstState = "GetBall",
    -- firstState = "passBall1",
    -- firstState = "goBack",
    -- firstState = "sora",
    ["translate"] = {-- 两点平移
        switch = function ()
            t = t + 1
            debugEngine:gui_debug_msg(CGeoPoint(4000, 3500), string.format("Average Time: %f", t_total / count), 3)
            debugEngine:gui_debug_msg(CGeoPoint(4000, 3400), string.format("count: %d", count), 3)
            if player.toTargetDist("Kicker") < 100 then
                if count_flag == 0 and count < 10 then
                    t_total = t_total + t - t_last
                    count = count + 1
                    count_flag = 1
                end
                if bufcnt(true, wait_time) then
                    translate_flag = 1 - translate_flag
                    count_flag = 0
                    t_last = t
                    return "translate"
                end
            end
        end,
        Kicker = translate(2, 5), --task.goCmuRush(translate(2, 5), 0, _, DSS_FLAG, 0, CVector:new_local(0, 0)),
        match = ""
        -- match = ""
    },

    ["rotate"] = {-- 原地旋转
        switch  = function ()
            t = t + 1
            -- return "rotate"
        end,
        Kicker = task.goCmuRush(testPos[2], real_time_rotate(100), _, flag.use_dir),
        -- match = "[K]"
        match = ""
    },

    ["rotateAndTranslate"] = {-- 两点平移+自转
        switch = function ()
            t = t + 1
            if bufcnt(player.toTargetDist("Kicker") < 100, wait_time) then
                translate_flag = 1 - translate_flag
                return "rotateAndTranslate"
            end
        end,
        Kicker = task.goCmuRush(translate(2, 5), real_time_rotate(100), _, DSS_FLAG),
        match = ""
    },

    ["circle"] = {-- 圆圈平移
        switch = function ()
            if player.toTargetDist("Kicker") < 100 then
                t = t + 1
            end
        end,
        Kicker = task.goCmuRush(circle_traj(1000, 5), 0, _, DSS_FLAG),
        match = "[K]"
    },

    ["circleAndRotate"] = {-- 圆圈平移+自转
        switch = function ()
            if player.toTargetDist("Kicker") < 100 then
                t = t + 1
            end
        end,
        Kicker = task.goCmuRush(circle_traj(1000, 1000), real_time_rotate(100), _, DSS_FLAG),
        match = "[K]"
    },

    ["run1"] = {
        switch = function ()
            if bufcnt(player.toTargetDist("Kicker") < 100, wait_time) then
                return "run2"
            end
        end,
        Kicker = task.goCmuRush(testPos[1], 0, _, DSS_FLAG),
        match = "[K]"
    },

    ["run2"] = {
        switch = function ()
            if bufcnt(player.toTargetDist("Kicker") < 100, wait_time) then
                return "run1"
            end
        end,
        Kicker = task.goCmuRush(testPos[2], math.pi, _, DSS_FLAG),
        match = "[K]"
    },

    ["move"] = { -- 调用openSpeed
        switch = function ()
            
        end,
        -- Kicker = openspeed_move("Kicker", 1000, 0, 0),
        Kicker = task.openSpeed(0, 0, 10),
        match = "[K]"
        -- match = ""
    },

    ["GetBall"] = { 
        switch = function ()
            -- if bufcnt(player.infraredOn("Kicker"), 50) then
            --     return "goBack"
            -- end
        end,
        -- Kicker = task.zget(ball.pos(), _, getPassVel(), 0),
        Kicker = task.zget(backPos("Kicker"), _, getPassVel(), 0),
        -- Kicker = task.zget(getPassPos(), _, getPassVel(), flag.kick),
        -- match = "[K]"
        match = ""
    },

    ["passBall1"] = {
        switch = function ()
            if ball.pos():dist(testPos[2]) < 100 then
                return "passBall2"
            end
        end,

        Kicker = task.zget(testPos[2], _, getPassVel(), flag.kick),
        match = "[K]"
    },

    ["passBall2"] = {
        switch = function ()
            if ball.pos():dist(testPos[4]) < 100 then
                return "passBall1"
            end
        end,

        Kicker = task.zget(testPos[4], _, getPassVel(), flag.kick),
        match = "[K]"
    },

    ["goBack"] = {
        switch = function ()
            if bufcnt(player.infraredOn("Kicker") == false, 10) then
                return "GetBall"
            end
        end,
        Kicker = task.goCmuRush(backPos("Kicker"), math.pi, _, DSS_FLAG, 1),
        match = "[K]"
    },

    ["sora"] = {
        switch = function ()
        end,
        match = ""
    },

    ["star"] = {
        switch = function ()
        end,
        
        match = ""

    },

    name = "TestVecControl",
    applicable ={
	exp = "a",
	a = true
    },
    attribute = "attack",
    timeout = 99999
}