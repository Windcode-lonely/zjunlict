-- 如果不想踢球测试前打开zbreak的testMode，测试完后关闭
testPos = {
    CGeoPoint:new_local(3000,-400),
    CGeoPoint:new_local(-4500,3000)
}
local dis = 1000
local pi = 3.14
local shootvel = 6300

TargetPos = CGeoPoint:new_local(0,0)

-- local function targetPos()
--     x = math.random() *6.28 - pi
--     y = math.random() *6.28 - pi
--     -- local gPos = function ()
--     --     return CGeoPoint:new_local(player.posX("Leader")+dis*math.cos(x),player.posY("Leader")+dis*math.sin(x))
--     -- end
--     -- return gPos
--     TargetPos = CGeoPoint:new_local(player.posX("Leader")+dis*math.cos(x),player.posY("Leader")+dis*math.sin(x))
-- end

local vel = 0
local isChip = true -- 测试平射or挑射
local target = CGeoPoint:new_local(4000,3000)

local function targetPos()
    return CGeoPoint:new_local(2000,0)
end
    
gPlayTable.CreatePlay{

    firstState = IS_YELLOW and "defense" or "break", --此处正常测试中取消注释并注释下面一行，黄方防守
    -- firstState = "defense",

    ["init"] = {
        switch = function()
            -- local dis = ball.pos("Leader"):dist(testPos[1])
            if bufcnt(1, 600) then
            -- if bufcnt(dis<200, 40) then
                return "break"
            end
        end,
        Leader = task.fetchBall(testPos[1],_,true),
        -- leader = task.goCmuRush(testPos[1],player.toBallDir,_,DSS),
        match = "{L}"
    },

    ["break"] = {
        switch = function()
            vel = isChip and ballmodel:chipPassVel(ball.pos(), target) or ballmodel:flatPassVel(ball.pos(), target)
            debugEngine:gui_debug_msg(CGeoPoint:new_local(-3000, 1000), "power: "..vel, 3)
            if bufcnt(true, 80) then
                targetPos()
                debugEngine:gui_debug_msg(CGeoPoint:new_local(-3000,-1000), "x:"..TargetPos:x().."y:"..TargetPos:y())
                return "break"
            end
        end,
        -- Leader = task.zbreak(function ()
        --     return TargetPos
        -- end, shootvel, _, flag.kick),
        Kicker = task.zbreak(target, function ()
            return vel
        end, true, _),
        -- Leader = task.zbreak(targetPos(), shootvel, 0),
        match = ""
    },

    ["defense"] = {
        switch = function()
        end,
        -- Tier     = task.siuuuBack(2,1),
        -- Middle   = task.siuuuBack(2,2),
        Tier     = task.siuuuBack(3,1),
        Middle   = task.siuuuBack(3,2),
        Defender = task.siuuuBack(3,3),
        match = "[TMD]"
    },


name = "TestBreak",
applicable ={
	exp = "a",
	a = true
},
attribute = "attack",
timeout = 99999
}