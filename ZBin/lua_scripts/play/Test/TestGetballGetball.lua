

local chip_kick = false
local revposes = {
	CGeoPoint:new_local(2000,    0),
	CGeoPoint:new_local(2000,- 800),
	CGeoPoint:new_local(2000,-1600),
	CGeoPoint:new_local(2000,-2400),
}

local poses = {
	CGeoPoint:new_local(-3000,2000),
	CGeoPoint:new_local(-2000,2000),
	CGeoPoint:new_local(-1000,2000),
	CGeoPoint:new_local(    0,2000),
	CGeoPoint:new_local( 1000,2000),
	CGeoPoint:new_local( 2000,2000),
	CGeoPoint:new_local( 3000,2000),
}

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
        local f = flag.dribble + flag.safe + flag.rush
        -- if messi:needChip() then
        --     f = f + flag.chip
        -- end
        -- if messi:needKick() then
        --     f = f + flag.kick
        -- end
        if chip_kick then
            f = f + flag.chip
        else
            f = f + flag.kick
        end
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
    return task.zget(getTarget(),_,_,getFlag(),_,1)
end


-- "single" state for one car do zget
-- "init" state for two car 

gPlayTable.CreatePlay{

-- firstState = "fixed",
firstState = "single",

["fixed"] = {
	switch = function()
        cnt_waitpos = cnt_waitpos + 1
        if cnt_waitpos > #poses then
            cnt_waitpos = 1
            cnt_revpos = cnt_revpos + 1
        end
        if cnt_revpos > #revposes then
            cnt_revpos = 1
        end
		return "fixed_fetch"
	end,
	match = ""
},

["fixed_fetch"] = {
	switch = function()
		local dis = player.pos("Leader"):dist(getWaitPos())
		if bufcnt(dis<200, 40) then
			return "fixed_pass"
		end
	end,
	Leader = task.fetchBall(getWaitPos,_,true),
	Receiver = task.goCmuRush(getRevPos, player.toBallDir),
	match = "(L)(R)"
},

["fixed_pass"] = {
	switch = function()
		if player.kickBall("Leader") then
			return "fixed_get"
		end
		if ball.inTheirPenaltyCheck(25)==true or ball.inFieldCheck(100)==false then
			return "fixed"		
		end
	end,
-- zget(target, waitpos, p, f,freekickflag, precision)
	Leader = kickWork,
	Receiver = task.goCmuRush(getRevPos, player.toBallDir),
	match = ""
},

["fixed_get"] = {
	switch = function()
		if bufcnt(true, 80) then
			return "fixed"
		end
	end,
	Leader = task.stop(),
	Receiver = task.zget(pos.getPassPos(), _, getPassVel(), getFlag()),
	match = ""
},
["single"] = {
	switch = function()
		return "single"
	end,
	Receiver = task.zget(pos.getPassPos(), _, getPassVel(), getFlag()),
	match = "[R]"
},

name = "TestGetballGetball",
applicable ={
	exp = "a",
	a = true
},
attribute = "attack",
timeout = 99999
}
