function FreeKickoff(task)
	local mflag = task.freekickflag
	local mpos = task.pos
	local mpower = task.power
	local mprecision = task.precision
	local isChip
	local mrole = task.srole or ""

	execute = function(runner)
		if not gRoleTask[runner] == nil then
			print("Error : Task Conflict -> ",runner,gRoleTask[runner],"FreeKickoff");
		end
		gRoleTask[runner] = "FreeKickoff"

		if runner >= 0 and runner < param.maxPlayer then
			if mrole ~= "" then
				CRegisterRole(runner, mrole)
			end
		end

		if type(task.pos) == "function" then
			mpos = task.pos(runner)
		end
		if type(task.precision) == "function" then
			mprecision = task.precision(runner)
		end
		if type(task.freekickflag) == "function" then
			mflag = task.freekickflag()
		else
			mflag = task.freekickflag 
		end
		isChip = bit:_and(mflag,flag.chip)

		-- print("task power: ", type(task.power))
		if task.power ~= nil then
			if type(task.power) == "function" then
				mpower = task.power(runner)
				-- print("mpower", mpower)
			end
		elseif mpos ~= nil then
			if task.freekickflag == true then
				mpower = isChip == 0 and kp.toTarget(mpos) or cp.toTargetFreeKick(mpos)
			else
				mpower = isChip == 0 and kp.toTarget(mpos) or cp.toTarget(mpos)
			end
		else
			mpower = isChip == 0 and kp.full() or cp.full()
		end
		if type(mpower) == "function" then
			mpower = mpower(runner)
		end

		return CFreeKickoff(runner, mpos:x(), mpos:y(), mpower, mflag, mprecision)
	end

	matchPos = function(runner)
		local x, y
		if runner == nil then
			x, y = CZGetBallPos()
		else
			x, y = CZGetBallPos(runner)
		end
        return CGeoPoint:new_local(x,y)
	end

	return execute, matchPos
end

gSkillTable.CreateSkill{
	name = "FreeKickoff",
	execute = function (self)
		print("This is in skill"..self.name)
	end
}