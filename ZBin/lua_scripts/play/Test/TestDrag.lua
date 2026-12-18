testPos = {
    CGeoPoint:new_local(-500,0),
    CGeoPoint:new_local(-6050,0),
    CGeoPoint:new_local(3000,-100),
    CGeoPoint:new_local(3000,400),
    CGeoPoint:new_local(3000,-400),
	CGeoPoint:new_local(3000,3600),
	CGeoPoint:new_local(3000,-3600),
}

gPlayTable.CreatePlay{

firstState = IS_YELLOW and "drag" or "marking",
["drag"] = {
	switch = function()
	end,
    Leader = task.zdrag(testPos[6]),
	match = "{L}"
},

["marking"] = {
	switch = function()
	end,
	Defender = task.zmarking(),
	match = "{D}"
},


name = "TestDrag",
applicable ={
	exp = "a",
	a = true
},
attribute = "attack",
timeout = 99999
}