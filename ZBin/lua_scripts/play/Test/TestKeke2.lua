local exist_nums = {}
local state = 0
local next_index = 1
local stand_index = 1
local start_pos = CGeoPoint:new_local(-3000,0)
local distance = CVector:new_local(0, 400)
local speedtable = {
	200,
	500,
	800,
	1500,
	2000
}
local round = 0
local time = 0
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

local get_start_pos = function(num)
	return function()
		local pos = start_pos + distance * num/2 * math.pow(-1, num%2)
		return pos
	end
end

local checkstate = function(delta)
	for key, value in pairs(exist_nums) do
		if player.toPointDist(value, get_start_pos(key)) > 200 then
			print("num:",value," does not arrive")
			return false
		end
	end 
	if time < delta then
		time = time + 1
		return false
	else
		time = 0
		return true
	end
end

local checkover = function()
	for key, value in pairs(exist_nums) do
		if player.posX(value) > 2000 then
			return true
		end
	end 
	return false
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

local getSpeed = function()
	return function()
		return speedtable[round]
	end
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
		if checkstate(100) then
			round = round + 1
			return "test"
		end
	end,
	[get_num(1)] = task.goCmuRush(get_start_pos(1), 0), 
	[get_num(2)] = task.goCmuRush(get_start_pos(2), 0), 
	[get_num(3)] = task.goCmuRush(get_start_pos(3), 0), 
	[get_num(4)] = task.goCmuRush(get_start_pos(4), 0),
	[get_num(5)] = task.goCmuRush(get_start_pos(5), 0),  
	[get_num(6)] = task.goCmuRush(get_start_pos(6), 0), 
	[get_num(7)] = task.goCmuRush(get_start_pos(7), 0), 
	[get_num(8)] = task.goCmuRush(get_start_pos(8), 0), 
	[get_num(9)] = task.goCmuRush(get_start_pos(9), 0), 
	match = ""
},

["test"] = {
	switch = function()
		if checkover() then
			return "start"
		end
	end,
	[get_num(1)] = task.openSpeed(getSpeed(),0,0,_,1), 
	[get_num(2)] = task.openSpeed(getSpeed(),0,0,_,1), 
	[get_num(3)] = task.openSpeed(getSpeed(),0,0,_,1), 
	[get_num(4)] = task.openSpeed(getSpeed(),0,0,_,1),
	[get_num(5)] = task.openSpeed(getSpeed(),0,0,_,1),  
	[get_num(6)] = task.openSpeed(getSpeed(),0,0,_,1),
	[get_num(7)] = task.openSpeed(getSpeed(),0,0,_,1), 
	[get_num(8)] = task.openSpeed(getSpeed(),0,0,_,1),
	[get_num(9)] = task.openSpeed(getSpeed(),0,0,_,1),
	match = ""
},

name = "TestKeke2",
applicable ={
	exp = "a",
	a = true
},
attribute = "attack",
timeout = 99999
}