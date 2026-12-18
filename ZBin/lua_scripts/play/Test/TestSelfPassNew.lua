	-- 开启SelfPass/testMode

-- local testPos = { -- 全场
-- 	CGeoPoint:new_local(-3500, -3500),
-- 	CGeoPoint:new_local(-3500, 3500),
-- 	CGeoPoint:new_local(-3500, -3500),
-- 	CGeoPoint:new_local(-3500, 3500)
-- }
local testPos = { -- 下半场
	CGeoPoint:new_local(-4800, -3000),
	CGeoPoint:new_local(4800, -3000),
	CGeoPoint:new_local(-3500, -3500),
	CGeoPoint:new_local(-3500, 3500)
}


-- testPos = { -- 半场
-- 	CGeoPoint:new_local(-5000, -3500),
-- 	CGeoPoint:new_local(-1000, -1000),
-- 	CGeoPoint:new_local(-5000, -3500),
-- 	CGeoPoint:new_local(-1000, -1000)
-- }

local selfpass_flag = false

local function findNearestPosIndex()
    local minDist = 9999
    local nearestIdx = 1
    
    for idx = 1, #testPos do
        local dist = (ball.pos() - testPos[idx]):mod()
        if dist < minDist then
            minDist = dist
            nearestIdx = idx
        end
    end
    
    return nearestIdx
end

local i = findNearestPosIndex()

local function nextIndex(current, offset)
    local next = current + offset
    if next > 4 then
        next = ((next - 1) % 4) + 1
    end
    return next
end

gPlayTable.CreatePlay{

firstState = "init",
-- firstState = "selfpass1",

["init"] = {
	switch = function()
		if (ball.pos() - testPos[i]):mod() < 500 then
		  return "selfpass1"
		end
	end,
	a = task.fetchBall(testPos[i],_,true),

	match = "(a)"
  },


["selfpass1"] = {
    switch = function()
        if bufcnt(player.toPointDist("a",testPos[nextIndex(i,1)]) < 500,10) then
            return "selfpass2"
        end
    end,
    a = task.goSelfPass(testPos[nextIndex(i,1)], player.toTargetDir(testPos[nextIndex(i,1)], "a")),
    match = "(a)",
},

["selfpass2"] = {
	switch = function()
		if bufcnt(player.toPointDist("a",testPos[2]) < 1000,10) then
            return "selfpass1"
		end
	end,
    a = task.goSelfPass(testPos[2], player.toTargetDir(testPos[2], "a")),
	match = "(a)",
},

["selfpass3"] = {
	switch = function()
		if bufcnt(player.toPointDist("a",testPos[nextIndex(i,3)]) < 500,10) then
			return "selfpass4"
		end
	end,
	a = task.goSelfPass(testPos[nextIndex(i,3)], player.toTargetDir(testPos[nextIndex(i,3)], "a")),

	match = "(a)",
},

["selfpass4"] = {
	switch = function()
		if bufcnt(player.toPointDist("a",testPos[nextIndex(i,4)]) < 500,10) then
			return "selfpass1"
		end
	end,
	a = task.goSelfPass(testPos[nextIndex(i,4)], player.toTargetDir(testPos[nextIndex(i,4)], "a")),
	match = "(a)",
},

name = "TestSelfPassNew",
applicable ={
	exp = "a",
	a = true
},
attribute = "attack",
timeout = 99999
}

