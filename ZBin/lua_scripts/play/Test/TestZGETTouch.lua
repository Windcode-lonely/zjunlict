

local chip_kick = false
-- local revposes = {
-- 	CGeoPoint:new_local(1300,- 750),
-- 	CGeoPoint:new_local(1300,- 750),
-- 	CGeoPoint:new_local(1300,- 750),
-- }

local revposes = {
	CGeoPoint:new_local(4300, 2300),
	-- CGeoPoint:new_local(1000,    0),
	-- CGeoPoint:new_local(1300, 750),
	-- CGeoPoint:new_local(2000, 1250),
}
-- local revposes = {
-- 	CGeoPoint:new_local(1000,   0),
-- 	CGeoPoint:new_local(1300, 750),
-- 	CGeoPoint:new_local(2000,-1250),
-- 	CGeoPoint:new_local(3000,-1000),
-- }


local goal_point = CGeoPoint:new_local(6000,-600)

local poses = {
	CGeoPoint:new_local(5000,-4300),
}

-- local poses = {
-- 	CGeoPoint:new_local(3500, 2000),
-- }

local function getPassVel()
    local vel = function ()
        if messi:needChip() then 
            return messi:passVel() * 1
        end

        return messi:passVel() * 1
    end
    return vel
end

local function getFlag()
    local flag = function ()
        local f = flag.dribble + flag.safe + flag.rush
        f = f + flag.kick
        return f
    end
    return flag
end

local function getPassVel()
    local vel = function ()
        if messi:needChip() then 
            return messi:passVel() * 1
        end

        return messi:passVel() * 1
    end
    return vel
end

local function getFlag()
    local flag = function ()
        -- local f = flag.dribble + flag.safe + flag.rush
        local f = flag.dribble + flag.safe + flag.rush + flag.kick 
        -- if messi:needChip() then
        --     f = f + flag.chip
        -- end
        -- if messi:needKick() then
        --     f = f + flag.kick
        -- end
        -- if chip_kick then
        --     f = f + flag.chip
        -- else
        --     f = f + flag.kick
        -- end
        return f
    end
    return flag
end

function CanPass()
	if player.dir("Leader") - player.toPlayerDir("Leader", "Receiver") > 0.5 then
		return false
	elseif player.dir("Leader") - player.toPlayerDir("Leader", "Receiver") < -0.5 then
		return false
	else
		return true
	end
end  

local getTarget = function()
	return function()
		return player.pos("Receiver")
	end
end

local cnt_waitpos = 0
local getWaitPos = function()
    return poses[cnt_waitpos]
end

local cnt_revpos = 1
local getRevPos = function()
    return revposes[cnt_revpos]
end

local kickWork = function()
    return task.zget(getTarget(),_,5000,flag.dribble + flag.safe + flag.rush + flag.kick+ flag.chip,_)
end


-- "single" state for one car do zget
-- "init" state for two car 

gPlayTable.CreatePlay{

firstState = "init",

["init"] = {
	switch = function()
        cnt_waitpos = cnt_waitpos + 1
        if cnt_waitpos > #poses then
            cnt_waitpos = 1
            cnt_revpos = cnt_revpos + 1
        end
        if cnt_revpos > #revposes then
            cnt_revpos = 1
        end
		return "fetch"
	end,
	match = ""
},

["fetch"] = {
	switch = function()
		local dis = ball.pos("Leader"):dist(getWaitPos())
		if bufcnt(dis<200, 40) then
			return "pass"
		end
	end,
	Leader = task.fetchBall(getWaitPos,_,true),
	Receiver = task.goCmuRush(getRevPos, player.toBallDir, _, flag.allow_dss),
	match = "(L)(R)"
},

["pass"] = {
	switch = function()
		if player.kickBall("Leader") then
			return "get"
		end
		if ball.inTheirPenaltyCheck(25)==true or ball.inFieldCheck(100)==false then
			return "init"		
		end
	end,
-- zget(target, waitpos, p, f,freekickflag, precision)
	Leader = kickWork,
	Receiver = task.goCmuRush(getRevPos, player.toBallDir, _, flag.allow_dss),
	match = ""
},

["get"] = {
	switch = function()
		local touch_angle = math.abs(Utils.Normalize((ball.pos()-player.pos("Receiver")):dir() - (goal_point-player.pos("Receiver")):dir())) / math.pi * 180
		debugEngine:gui_debug_msg(CGeoPoint:new_local(-1000,1000), string.format("touch_angle: %.2f", touch_angle))
		if bufcnt(true, 300) or player.kickBall("Receiver") then
			return "init"
		end
	end,
	Leader = task.stop(),
	Receiver = task.zget(goal_point, _, 6300, getFlag()),
	match = ""
},

name = "TestZGETTouch",
applicable ={
	exp = "a",
	a = true
},
attribute = "attack",
timeout = 99999
}
