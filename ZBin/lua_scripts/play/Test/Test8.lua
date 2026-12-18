local DSS_FLAG = bit:_or(flag.allow_dss, flag.dodge_ball)

local obs_x = 540
local rgx = 2520/2
local rgy = 1440/2
local dddebug = function()
	debugEngine:gui_debug_arc(CGeoPoint:new_local( obs_x,0),100,0,360)
	debugEngine:gui_debug_arc(CGeoPoint:new_local(-obs_x,0),100,0,360)
	debugEngine:gui_debug_line(CGeoPoint:new_local(rgx,rgy),CGeoPoint:new_local(rgx,-rgy))
	debugEngine:gui_debug_line(CGeoPoint:new_local(rgx,-rgy),CGeoPoint:new_local(-rgx,-rgy))
	debugEngine:gui_debug_line(CGeoPoint:new_local(-rgx,-rgy),CGeoPoint:new_local(-rgx,rgy))
	debugEngine:gui_debug_line(CGeoPoint:new_local(-rgx,rgy),CGeoPoint:new_local(rgx,rgy))
end

local of = 95
local of2 = 140
local x1 = 500
local x2 = 850
local y = 400

local multiPos1 = {
	CGeoPoint:new_local(x1,-y-of),
	CGeoPoint:new_local(x2+of,0),
	CGeoPoint:new_local(x1,y+of),
	CGeoPoint:new_local(-of2,0),
	CGeoPoint:new_local(-x1,-y+of),
	CGeoPoint:new_local(-x2+of,0),
	CGeoPoint:new_local(-x1,y-of),
	CGeoPoint:new_local(-of2,0)
}

local multiPos2 = {
	CGeoPoint:new_local(-x1,y+of),
	CGeoPoint:new_local(-x2-of,0),
	CGeoPoint:new_local(-x1,-y-of),
	CGeoPoint:new_local(of2,0),
	CGeoPoint:new_local(x1,y-of),
	CGeoPoint:new_local(x2-of,0),
	CGeoPoint:new_local(x1,-y+of),
	CGeoPoint:new_local(of2,0)
}
local vx = 400
local vy = 200
local vel1 = {
	CVector(vx,vy),
	CVector(-vx,vy),
	CVector(-vx,-vy),
	CVector(-vx,-vy),
	CVector(-vx,vy),
	CVector(vx,vy),
	CVector(vx,-vy),
	CVector(vx,-vy)
}
local vel2 = {
	CVector(-vx,-vy),
	CVector(vx,-vy),
	CVector(vx,vy),
	CVector(vx,vy),
	CVector(vx,-vy),
	CVector(-vx,-vy),
	CVector(-vx,vy),
	CVector(-vx,vy)
}
local dir1 = 0
local dir2 = 0

local d = 200

gPlayTable.CreatePlay{

firstState = "test",
["test"] = {
	switch = function()
		dddebug()
	end,
	Leader = task.runMultiPos(multiPos1,true,d,dir1,nil,DSS_FLAG,vel1),
	Assister = task.runMultiPos(multiPos2,true,d,dir2,nil,DSS_FLAG,vel2),
	match = "{LA}"
},
name = "Test8",
applicable ={
	exp = "a",
	a = true
},
attribute = "attack",
timeout = 99999
}
