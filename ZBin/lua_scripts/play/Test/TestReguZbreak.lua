-- TestReguZbreak

local testPos  = {
	CGeoPoint:new_local(3000,2600),
}
local vel = CVector:new_local(0, 0)
local maxvel=0
local time = 120
local DSS_FLAG = bit:_or(flag.allow_dss, flag.dodge_ball)
gPlayTable.CreatePlay{

firstState = IS_YELLOW and "marking" or "test",
["test"] = {
	switch = function()
	end,
	Kicker = task.zbreak(testPos[1], 6000, _, flag.kick),
    match = ""
},

["marking"] = {
	switch = function()
	end,
	-- Kicker = task.zmarking("Zero",_,11),
	Kicker = task.zget(CGeoPoint:new_local(0,0), 0, 0, flag.kick+flag.rush+flag.safe),
    match = ""
},


name = "TestReguZbreak",
applicable ={
	exp = "a",
	a = true
},
attribute = "attack",
timeout = 99999
}
