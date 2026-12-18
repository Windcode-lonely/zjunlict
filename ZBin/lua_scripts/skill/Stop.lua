function Stop(task)	
	local mrole = task.srole or ""

	execute = function(runner)

		if runner >= 0 and runner < param.maxPlayer then
			if mrole ~= "" then
				CRegisterRole(runner, mrole)
			end
		end

		return StopRobot(runner)
	end

	matchPos = function(runner)
		if runner == nil then
			return CGeoPoint:new_local(0,0)
		else
			return player.pos(runner)
		end
	end

	return execute, matchPos
end

gSkillTable.CreateSkill{
	name = "Stop"
}
