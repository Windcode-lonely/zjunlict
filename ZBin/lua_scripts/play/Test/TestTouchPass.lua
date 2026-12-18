local dis = 2000
local touch_power = 4300
local pi = math.pi
local pos_offset = CVector:new_local(0,0)
local angle_offset = 60
local a_angle = 72*0+angle_offset
local b_angle = 72*1+angle_offset
local c_angle = 72*2+angle_offset
local d_angle = 72*3+angle_offset
local e_angle = 72*4+angle_offset
local a_pos = CGeoPoint:new_local(dis*math.cos(a_angle*pi/180),dis*math.sin(a_angle*pi/180))+pos_offset
local b_pos = CGeoPoint:new_local(dis*math.cos(b_angle*pi/180),dis*math.sin(b_angle*pi/180))+pos_offset
local c_pos = CGeoPoint:new_local(dis*math.cos(c_angle*pi/180),dis*math.sin(c_angle*pi/180))+pos_offset
local d_pos = CGeoPoint:new_local(dis*math.cos(d_angle*pi/180),dis*math.sin(d_angle*pi/180))+pos_offset
local e_pos = CGeoPoint:new_local(dis*math.cos(e_angle*pi/180),dis*math.sin(e_angle*pi/180))+pos_offset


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

gPlayTable.CreatePlay{

firstState = "init",

["init"] = {
	switch = function()
		local dis = ball.pos("Leader"):dist(a_pos)
		if bufcnt(dis<200, 40) then
			return "a_pass"
		end
	end,
	a = task.fetchBall(a_pos,_,true),
	b = task.goCmuRush(b_pos, (b_angle+180)*pi/180, _, flag.allow_dss),
    c = task.goCmuRush(c_pos, (c_angle+180)*pi/180, _, flag.allow_dss),
    d = task.goCmuRush(d_pos, (d_angle+180)*pi/180, _, flag.allow_dss),
    e = task.goCmuRush(e_pos, (e_angle+180)*pi/180, _, flag.allow_dss),
	match = "{abcde}"
},

["a_pass"] = {
	switch = function()
		if player.kickBall("a") then
			return "c_pass"
		end
	end,
	a = task.zget(c_pos,_,touch_power,flag.kick),
	b = task.goCmuRush(b_pos, (b_angle+180)*pi/180, _, flag.allow_dss),
    c = task.goCmuRush(c_pos, (c_angle+180)*pi/180, _, flag.allow_dss),
    d = task.goCmuRush(d_pos, (d_angle+180)*pi/180, _, flag.allow_dss),
    e = task.goCmuRush(e_pos, (e_angle+180)*pi/180, _, flag.allow_dss),
	match = "{abcde}"
},
["c_pass"] = {
	switch = function()
		if player.kickBall("c") then
			return "e_pass"
		end
	end,
	c = task.zget(e_pos,_,touch_power,flag.kick),
    a = task.goCmuRush(a_pos, (a_angle+180)*pi/180, _, flag.allow_dss),
	b = task.goCmuRush(b_pos, (b_angle+180)*pi/180, _, flag.allow_dss),
    d = task.goCmuRush(d_pos, (d_angle+180)*pi/180, _, flag.allow_dss),
    e = task.goCmuRush(e_pos, (e_angle+180)*pi/180, _, flag.allow_dss),
	match = "{abcde}"
},
["e_pass"] = {
	switch = function()
		if player.kickBall("e") then
			return "b_pass"
		end
	end,
	e = task.zget(b_pos,_,touch_power,flag.kick),
    a = task.goCmuRush(a_pos, (a_angle+180)*pi/180, _, flag.allow_dss),
	b = task.goCmuRush(b_pos, (b_angle+180)*pi/180, _, flag.allow_dss),
    c = task.goCmuRush(c_pos, (c_angle+180)*pi/180, _, flag.allow_dss),
    d = task.goCmuRush(d_pos, (d_angle+180)*pi/180, _, flag.allow_dss),
	match = "{abcde}"
},
["b_pass"] = {
	switch = function()
		if player.kickBall("b") then
			return "d_pass"
		end
	end,
	b = task.zget(d_pos,_,touch_power,flag.kick),
    a = task.goCmuRush(a_pos, (a_angle+180)*pi/180, _, flag.allow_dss),
    c = task.goCmuRush(c_pos, (c_angle+180)*pi/180, _, flag.allow_dss),
	d = task.goCmuRush(d_pos, (d_angle+180)*pi/180, _, flag.allow_dss),
    e = task.goCmuRush(e_pos, (e_angle+180)*pi/180, _, flag.allow_dss),
	match = "{abcde}"
},
["d_pass"] = {
	switch = function()
		if player.kickBall("d") then
			return "a_pass"
		end
	end,
	d = task.zget(a_pos,_,touch_power,flag.kick),
    a = task.goCmuRush(a_pos, (a_angle+180)*pi/180, _, flag.allow_dss),
	b = task.goCmuRush(b_pos, (b_angle+180)*pi/180, _, flag.allow_dss),
    c = task.goCmuRush(c_pos, (c_angle+180)*pi/180, _, flag.allow_dss),
    e = task.goCmuRush(e_pos, (e_angle+180)*pi/180, _, flag.allow_dss),
	match = "{abcde}"
},


name = "TestTouchPass",
applicable ={
	exp = "a",
	a = true
},
attribute = "attack",
timeout = 99999
}
