-- 2022 robocup china 绕桩射门
-- 敌方车排成一列 下面是一个球 一辆我方车放最下面 所有成一直线 完成绕桩射门

-- 问题：
-- 车的数量固定吗
-- 会不会禁区

local COLOR_WHITE = 0
local COLOR_RED = 1
local COLOR_ORANGE = 2
local COLOR_YELLOW = 3
local COLOR_GREEN = 4
local COLOR_CYAN = 5
local COLOR_BLUE = 6
local COLOR_PURPLE = 7
local COLOR_GRAY = 8
local COLOR_BLACK = 9
local COLOR_USE_RGB =10

local CAR_SIZE = 180.0 * 3

local myPos = {

}
local enemyPos = {

}

-- 用于测试和黄车跑位
local offx = 0
local offy = 0
local enemyPos_s = {
    CGeoPoint:new_local(-1500 + offx,-1000 + offy),
    CGeoPoint:new_local(-1500 + offx,-200 + offy),
    CGeoPoint:new_local(-1500 + offx,400 + offy),
    CGeoPoint:new_local(-1500 + offx,900 + offy),
    CGeoPoint:new_local(-1500 + offx,1500 + offy),
}
local enemyPos_Y = {
    CGeoPoint:new_local(-enemyPos_s[1]:x(), -enemyPos_s[1]:y()),
    CGeoPoint:new_local(-enemyPos_s[2]:x(), -enemyPos_s[2]:y()),
    CGeoPoint:new_local(-enemyPos_s[3]:x(), -enemyPos_s[3]:y()),
    CGeoPoint:new_local(-enemyPos_s[4]:x(), -enemyPos_s[4]:y()),
    CGeoPoint:new_local(-enemyPos_s[5]:x(), -enemyPos_s[5]:y()),
}

-- 中点
local function midPoint(a, b)
    return CGeoPoint:new_local((a:x() + b:x())/2, (a:y() + b:y())/2)
end

-- 画点列表
local function drawPoints(pos)
    for i = 1,#pos do
        debugEngine:gui_debug_x(pos[i])
    end
end

-- 按y升序
local function fun(p1, p2)
    return p1:y() < p2:y()
end

local function getEnemyPos()
    if #enemyPos>0 then
        for i = 1, #enemyPos do
            table.remove(enemyPos)
        end
    end
    for i = 1, 16 do
        if enemy.valid(i) then
            table.insert(enemyPos, enemy.pos(i))
        end
    end    
    table.sort(enemyPos, fun)
end

-- 生成跑位端点
local function generateMidPos()
    if #myPos > 0 then
        for i = 1, #myPos do
            table.remove(myPos)
        end
    end
    -- local ballp = CGeoPoint:new_local(-1500, -1200)
    -- local ballp = CGeoPoint:new_local(-1500, -1500)
    local ballp = enemyPos[1] + CVector:new_local(0, -500)
    -- local midP = midPoint(ball.pos(), enemyPos[1]) 
    local midP = midPoint(ballp, enemyPos[1]) 
    local dir, dir1, sign
    if #enemyPos % 2 == 1 then
        sign = -1
    else
        sign = 1
    end
    -- table.insert(myPos, ball.pos() + CVector:new_local(0, 0))
    -- dir  = (enemyPos[1] - ball.pos()):dir() - sign * math.pi/2
    table.insert(myPos, ballp + CVector:new_local(0, 0))
    dir  = (enemyPos[1] - ballp):dir() - sign * math.pi/2
    table.insert(myPos, midP + Utils.Polar2Vector(CAR_SIZE, dir))

    for i = 1, #enemyPos-1 do
        midP = midPoint(enemyPos[i], enemyPos[i + 1])
        dir  = (enemyPos[i + 1] - enemyPos[i]):dir() - sign * math.pi/2
        dir1 = (enemyPos[i + 1] - enemyPos[i]):dir() + sign * math.pi/2

        table.insert(myPos, midP + Utils.Polar2Vector(CAR_SIZE, dir))
        table.insert(myPos, midP)
        table.insert(myPos, midP)
        table.insert(myPos, midP + Utils.Polar2Vector(CAR_SIZE, dir1))
        sign = -sign
    end
    table.remove(myPos)
    table.remove(myPos)
    midP = midP + Utils.Polar2Vector(CAR_SIZE * 0.5, dir1) --+ CVector:new_local(0, -100)
    table.insert(myPos, midP)
    local x,y
    if midP:x() > 0 then
        x = 0
    else
        x = midP:x()
    end
    if midP:y()>1800 then
        y = 1800
    elseif midP:y()<-1800 then
        y = -1800
    else 
        y = midP:y()
    end
    midP = CGeoPoint:new_local(x, y)
    
    table.insert(myPos, midP)
    -- table.insert(myPos, CGeoPoint:new_local(1000, 0))
end

-- 贝赛尔曲线
local function getBezier(t, a, b, c, d)
    local x, y
    x = (1-t)^3 * a:x() + 3*(1-t)^2*t * b:x() + 3*(1-t)*t^2 * c:x() + t^3 * d:x()
    y = (1-t)^3 * a:y() + 3*(1-t)^2*t * b:y() + 3*(1-t)*t^2 * c:y() + t^3 * d:y()
    return CGeoPoint:new_local(x, y)
end

local t = 0.0
local step = 1 / 7
local index = 1

local function getPos()
    return function ()
        if index<#enemyPos * 4 - 3 then
            return getBezier(t, myPos[index], myPos[index + 1], myPos[index + 2], myPos[index + 3])
        else
            return myPos[index]
        end
        
    end
end

local function getDir()
    return function ()
        if index + 1<#enemyPos * 4 - 3 then
            return (getBezier(t + step, myPos[index], myPos[index + 1], myPos[index + 2], myPos[index + 3]) - getBezier(t, myPos[index], myPos[index + 1], myPos[index + 2], myPos[index + 3])):dir()
        elseif index<#enemyPos * 4 - 3 then
            return (myPos[index + 1] - getBezier(t, myPos[index], myPos[index + 1], myPos[index + 2], myPos[index + 3])):dir()
        else
            return 0
        end
    end    
end

gPlayTable.CreatePlay{

    firstState = (IS_YELLOW) and "for_yellow" or "ready",
    -- firstState = "zbreak",
    --- initial state ---
    ["zbreak"] = {
        switch = function ()
           
        end,
        a = task.zbreak(),
        match = "[a]"        
    },
    ["for_yellow"] = {
        switch = function ()
            drawPoints(enemyPos_Y)
        end,

        a = task.goCmuRush(enemyPos_Y[1], math.pi),
        b = task.goCmuRush(enemyPos_Y[2], math.pi),
        c = task.goCmuRush(enemyPos_Y[3], math.pi),
        d = task.goCmuRush(enemyPos_Y[4], math.pi),
        e = task.goCmuRush(enemyPos_Y[5], math.pi),
        match = "[abcde]"        
    },
    ["ready"] = {
      switch = function ()
        getEnemyPos()
        generateMidPos()
        drawPoints(enemyPos)
        drawPoints(myPos)
        t = 0
        index = 1
        -- if bufcnt(player.infraredOn("Kicker"), 10) then
            return "run"
        -- end
        -- if bufcnt(player.toTargetDist("Kicker") < 50, 10) then
            -- return "run"
        -- end
      end,
        -- Kicker = task.zget();
    --   Kicker = task.goCmuRush(CGeoPoint:new_local(-1500 + offx, -1900 + offy), math.pi/2, _, DSS_FLAG),
        -- match = "(K)"
      match = "()"
    },

    ["run"] = {
        switch = function ()
            
            drawPoints(enemyPos)
            drawPoints(myPos)

            if index < #enemyPos*4 - 3 then
                debugEngine:gui_debug_x(getBezier(t, myPos[index], myPos[index + 1], myPos[index + 2], myPos[index + 3]), COLOR_CYAN)  
            end

            if player.toTargetDist("Kicker")<200 then
                if index == #enemyPos*4 - 2 then
                    index = 1
                    -- return "ready"
                    return "shoot"
                end
                t = t + step
                if math.abs(t - 1) < 1e-5 then
                    index = index + 4
                    t = 0.0
                end
                if index == #enemyPos*4 + 1 then
                    index = #enemyPos*4 - 2
                end
            end
        end,
        -- Kicker = task.goCmuRush(getPos(), _, _, 0),
        -- Kicker = task.goSimplePos(getPos(), getDir(), flag.dribbling),
        -- Kicker = task.goSimplePos(getPos(), getDir()),
        Kicker = task.goChaseBall(getPos(), getDir(), 1),
        -- Kicker = task.goSelfPass(getPos(), _, 0, 5), --需要在selfpass里开static mode 减除动态避障
        match = "(K)"
    },
    ["shoot"] = {
        switch = function ()
            if  bufcnt(ball.velMod()>4000 or ball.posX()<-5500, 5) then
                return "stop"
            end
        end,
        -- Kicker = task.shoot(),
        Kicker = task.zget(CGeoPoint:new_local(-6000, 0), _, _, flag.kick),
        match = "(K)"
    },
    ["stop"] = {
        switch = function ()
            
        end,
        Kicker = task.stop(),
        match = "(K)"
    },
    name = "TestWindPile",
    applicable ={
      exp = "a",
      a = true
    },
    attribute = "attack",
    timeout = 99999
}