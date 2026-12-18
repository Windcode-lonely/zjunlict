-- ------------------------------------------------------------------
-- --- <1>
-- ------------------------------------------------------------------

-- local leaderNum = function ()
--     return messi:leaderNum()
-- end
-- local receiverNum = function ()
--     return messi:receiverNum()
-- end

-- function receiverTask (p,d)
--     return function ()
--         -- return task.goCmuRush(player.pos("Receiver"),player.toBallDir,_,DSS)
--         return task.goCmuRush(CGeoPoint:new_local(xboxControl:XBox_GetFlag(4), xboxControl:XBox_GetFlag(5)), player.toBallDir, _, DSS)
--     end
-- end

-- local debugPos = function (i)
-- 	return CGeoPoint:new_local(-4000, -120*i)
-- end

-- local i
-- local last_leader = -1
-- local next_leader = -1
-- local can_change_next = 1
-- local kicked = 0
-- -- IsInfraredOn and off for three frame
-- local frare = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}
-- local DEBUG = (xboxControl:XBox_GetFlag(3) == 1)

-- function myKick()
-- 	if frare[1] == 0 and frare[2] == 0 and frare[3] == 1 and frare[4] == 1 and frare[5] == 1 then
-- 		return 1
-- 	else
-- 		return 0
-- 	end
-- end

-- function myKicked()
-- 	if frare[1] == 0 and frare[2] == 0 and frare[3] == 0 and frare[4] == 0 and frare[5] == 1 and frare[6] == 1 and frare[7] == 1 then
-- 		return 1
-- 	else
-- 		return 0
-- 	end
-- end

-- xboxControl:XBox_SetFlag(1, -1)

-- function check()
-- 	if ball.valid() then
-- 		if ball.posX() < 0 then
-- 			return -1
-- 		else
-- 			return 1
-- 		end
-- 	end
-- 	return 0
-- end

-- gPlayTable.CreatePlay{

-- firstState = "run2",

-- ["run1"] = {
-- 	switch = function()

-- 		for i= 1,8 do
-- 			frare[10-i] = frare[9-i]
-- 		end
-- 		if world:IsInfraredOn(last_leader) then
-- 			frare[1] = 1
-- 		else
-- 			frare[1] = 0
-- 		end

-- 		if myKicked() == 1 then -- fix the difference between nl and ll
-- 			next_leader = last_leader
-- 		end

-- 		if last_leader < 0 then
-- 			gRoleNum["Leader"] = leaderNum()
-- 			last_leader = gRoleNum["Leader"]
-- 		end

-- 		if ( next_leader >= 0 and last_leader ~= next_leader )then
-- 			if player.kickBall(last_leader) or ( myKick() == 1 and xboxControl:XBox_GetFlag(0) == 0 and xboxControl:bnX(0) == 1) then
-- 				gRoleNum["Leader"] = next_leader
-- 				last_leader = gRoleNum["Leader"]
-- 				xboxControl:XBox_SetFlag(2, 1)
-- 			end
-- 		end

-- 		-- if (last_leader ~= next_leader) then
-- 		-- 	debugEngine:gui_debug_msg(testPos[22], string.format("setting rec %d", next_leader), 1)
-- 		-- 	gRoleNum["Receiver"] = next_leader
-- 		-- else
-- 		-- 	gRoleNum["Receiver"] = -1
-- 		-- end
-- 		-- -- gRoleNum["Receiver"] = next_leader
-- 		-- if gRoleNum["Receiver"] == last_leader then
-- 		-- 	debugEngine:gui_debug_msg(testPos[21], "deleted rec", 1)
-- 		-- 	gRoleNum["Receiver"] = -1
-- 		-- end

-- 		next_leader = xboxControl:XBox_GetFlag(1)

-- 		if xboxControl:XBox_GetFlag(3) == 1 then
-- 			debugEngine:gui_debug_msg(debugPos(21), string.format("last_leader %d", last_leader), 4)
-- 			debugEngine:gui_debug_msg(debugPos(22), string.format("next_leader %d", next_leader), 4)
-- 			debugEngine:gui_debug_msg(debugPos(23), string.format("can_change_next %d", can_change_next), 4)
-- 			debugEngine:gui_debug_msg(debugPos(24), string.format("kick %s", tostring(player.kickBall(last_leader))), 4)
-- 			debugEngine:gui_debug_msg(debugPos(25), string.format("kicked %d", kicked), 4)
-- 			debugEngine:gui_debug_msg(debugPos(26), string.format("myKick() %d", myKick()), 4)
-- 			debugEngine:gui_debug_msg(debugPos(27), string.format("myKicked() %d", myKicked()), 4)
-- 			debugEngine:gui_debug_msg(debugPos(28), string.format("leaderNum() %d", leaderNum()), 4)

-- 			debugEngine:gui_debug_msg(debugPos(1), string.format("xbox_flag[0]%d", xboxControl:XBox_GetFlag(0)), 4)
-- 			debugEngine:gui_debug_msg(debugPos(2), string.format("xbox_flag[1]%d", xboxControl:XBox_GetFlag(1)), 4)
-- 			debugEngine:gui_debug_msg(debugPos(3), string.format("xbox_flag[2]%d", xboxControl:XBox_GetFlag(2)), 4)
-- 			debugEngine:gui_debug_msg(debugPos(4), string.format("xbox_flag[3]%d", xboxControl:XBox_GetFlag(3)), 4)
-- 			debugEngine:gui_debug_msg(debugPos(5), string.format("xbox_flag[4]%d", xboxControl:XBox_GetFlag(4)), 4)
-- 			debugEngine:gui_debug_msg(debugPos(6), string.format("xbox_flag[5]%d", xboxControl:XBox_GetFlag(5)), 4)
-- 			debugEngine:gui_debug_msg(debugPos(7), string.format("xbox_flag[6]%d", xboxControl:XBox_GetFlag(6)), 4)
-- 			debugEngine:gui_debug_msg(debugPos(8), string.format("xbox_flag[7]%d", xboxControl:XBox_GetFlag(7)), 4)
-- 			debugEngine:gui_debug_msg(debugPos(9), string.format("xbox_flag[8]%d", xboxControl:XBox_GetFlag(8)), 4)
-- 		end
-- 	end,

-- 	Leader = task.xbox(debugPos(0)),
-- 	Receiver = receiverTask(),
-- 	Kicker = task.goCmuRush(CGeoPoint:new_local(9999,-9999), player.toBallDir, _, DSS),
	
-- 	match = ""
-- },


-- ["run2"] = {
-- 	switch = function()
-- 	end,

-- 	Leader = task.xbox(debugPos(0)),
	
-- 	match = "[L]"
-- },

-- name = "TestRunXbox",
-- applicable = {
-- 	exp = "a",
-- 	a = true
-- },
-- attribute = "attack",
-- timeout = 99999

-- }


-- ------------------------------------------------------------------
-- --- </1>
-- ------------------------------------------------------------------

-- ------------------------------------------------------------------
-- --- <2>
-- ------------------------------------------------------------------

-- ------------------------------------------------------------------
-- --- </2>
-- ------------------------------------------------------------------