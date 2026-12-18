
local exist_nums = {}
local all_num = 0
local start_poses = {}
local end_poses = {}
local time = 50
local target_dir = 0

local RectanglePos  = {
	CGeoPoint:new_local(3000,2000),
	CGeoPoint:new_local(3000,-2000),
	CGeoPoint:new_local(-3000,-2000),
	CGeoPoint:new_local(-3000,2000),
}

local WriteFile = function()
	-- local fileName = "/home/zjunlict/chh/kun_latast/temp/mul_points.txt"
	-- local file = io.open(fileName,"a+")
	-- local contents = ''
	-- for key, value in pairs(exist_nums) do
    --     contents = contents.."["..value.."] "..player.posX(value).." "..player.posY(value).." "

	-- end
	-- file:write(contents..'\n')
    -- file:close()
end

local showdebug = function()
	-- debugEngine:gui_debug_msg(CGeoPoint:new_local(1000,1000),string.format("minacc	%d	%d	%d	%d	%d", min_acc[1],min_acc[2],min_acc[3],min_acc[4],min_acc[5]),3)
	-- debugEngine:gui_debug_msg(CGeoPoint:new_local(1000,1200),string.format("maxacc	%d	%d	%d	%d	%d", max_acc[1],max_acc[2],max_acc[3],max_acc[4],max_acc[5]),3)
	-- debugEngine:gui_debug_msg(CGeoPoint:new_local(1000,1400),string.format("s_num	%d	%d	%d	%d	%d", success_num[1],success_num[2],success_num[3],success_num[4],success_num[5]),3)
	-- debugEngine:gui_debug_msg(CGeoPoint:new_local(1000,1600),string.format("f_num	%d	%d	%d	%d	%d", fail_num[1],fail_num[2],fail_num[3],fail_num[4],fail_num[5]),3)
	-- debugEngine:gui_debug_msg(CGeoPoint:new_local(1000,1800),string.format("failed	%d	%d	%d	%d	%d", if_fail[1],if_fail[2],if_fail[3],if_fail[4],if_fail[5]),3)
	-- debugEngine:gui_debug_msg(CGeoPoint:new_local(1000,2000),string.format("max_v	%d	%d	%d	%d	%d", max_vel[1],max_vel[2],max_vel[3],max_vel[4],max_vel[5]),3)
	-- debugEngine:gui_debug_msg(CGeoPoint:new_local(1000,2200),string.format("max_vl	%d	%d	%d	%d	%d", max_vel_local[1],max_vel_local[2],max_vel_local[3],max_vel_local[4],max_vel_local[5]),3)

end

-- local get_pos = function(car, num)
--     -- debugEngine:gui_debug_msg(CGeoPoint:new_local(1000,2200), ""..num,3)
--     -- local i = (num + car)%4+1
--     return RectanglePos[num]
-- end

local init = function()
	exist_nums = {}
	for i=0,param.maxPlayer-1 do
		if player.valid(i) then
			table.insert(exist_nums,i)
		end
	end
	if table.getn(exist_nums) <= 0 then
		print("Error : no robots in field?")
	end
end

local get_num = function(num)
	return function()
		if num > table.getn(exist_nums) then
			return -1
		end
		if num == table.getn(exist_nums) then
			return exist_nums[num]
		end
		local index = num % table.getn(exist_nums)
		return exist_nums[index]
	end
end

local check_arrive = function(num)
    local i = 0
	for key, value in pairs(exist_nums) do
        i = i + 1
		if player.toPointDist(value, RectanglePos[(i+num+2)%4+1]) > 50 then
			return false
		end
	end 
	return true
end

gPlayTable.CreatePlay{
	firstState = "init",
	["init"] = {
		switch = function()
			init()
			return "start"
		end,
		match = ""
	},
	["start"] = {
		switch = function()
			-- showdebug()
            WriteFile()
			if bufcnt(check_arrive(1),time) then
				return "run"..1
			end
		end,
		[get_num(1)] = task.goCmuRush(RectanglePos[1], target_dir), 
		[get_num(2)] = task.goCmuRush(RectanglePos[2], target_dir), 
		[get_num(3)] = task.goCmuRush(RectanglePos[3], target_dir), 
		[get_num(4)] = task.goCmuRush(RectanglePos[4], target_dir),
		match = ""
	},
	["run1"] = {
		switch = function()
			-- check_fail()
			-- showdebug()
			-- get_max_vel()
            WriteFile()
			if bufcnt(check_arrive(2),time) then
				return "run2"
			end
		end,
		[get_num(1)] = task.goCmuRush(RectanglePos[2], target_dir), 
		[get_num(2)] = task.goCmuRush(RectanglePos[3], target_dir), 
		[get_num(3)] = task.goCmuRush(RectanglePos[4], target_dir), 
		[get_num(4)] = task.goCmuRush(RectanglePos[1], target_dir),
		match = ""
	},
	["run2"] = {
		switch = function()
			-- check_fail()
			-- showdebug()
			-- get_max_vel()
            WriteFile()
			if bufcnt(check_arrive(3),time) then
				return "run3"
			end
		end,
		[get_num(1)] = task.goCmuRush(RectanglePos[3], target_dir), 
		[get_num(2)] = task.goCmuRush(RectanglePos[4], target_dir), 
		[get_num(3)] = task.goCmuRush(RectanglePos[1], target_dir), 
		[get_num(4)] = task.goCmuRush(RectanglePos[2], target_dir),
		match = ""
	},
	["run3"] = {
		switch = function()
			-- check_fail()
			-- showdebug()
			-- get_max_vel()
            WriteFile()
			if bufcnt(check_arrive(4),time) then
				return "run4"
			end
		end,
		[get_num(1)] = task.goCmuRush(RectanglePos[4], target_dir), 
		[get_num(2)] = task.goCmuRush(RectanglePos[1], target_dir), 
		[get_num(3)] = task.goCmuRush(RectanglePos[2], target_dir), 
		[get_num(4)] = task.goCmuRush(RectanglePos[3], target_dir),
		match = ""
	},
	["run4"] = {
		switch = function()
			-- check_fail()
			-- showdebug()
			-- get_max_vel()
            WriteFile()
			if bufcnt(check_arrive(5),time) then
				return "run1"
			end
		end,
		[get_num(1)] = task.goCmuRush(RectanglePos[1], target_dir), 
		[get_num(2)] = task.goCmuRush(RectanglePos[2], target_dir), 
		[get_num(3)] = task.goCmuRush(RectanglePos[3], target_dir), 
		[get_num(4)] = task.goCmuRush(RectanglePos[4], target_dir),
		match = ""
	},

	name = "MulRectagle",
	applicable ={
		exp = "a",
		a = true
	},
	attribute = "attack",
	timeout = 99999
}
