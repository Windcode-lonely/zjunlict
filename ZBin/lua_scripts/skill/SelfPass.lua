function SelfPass(task)
	local mpos
	local angle
	local flag
	local power
	matchPos = function()
		if type(task.pos) == "function" then
			mpos = task.pos()
		else
			mpos = task.pos
		end
		return mpos
	end
	execute = function(runner)
		if type(task.pos) == "function" then
			mpos = task.pos()
		else
			mpos = task.pos
		end

		if type(task.angle) == "function" then
			angle = task.angle()
		else
			angle = task.angle
		end

		if type(task.flag) == "function" then
			flag = task.flag()
		else
			flag = task.flag
		end

		if type(task.power) == "function" then
			power = task.power()
		elseif task.power ~= nil then
			power = task.power
		else
			power = 0
		end
		
		return CSelfPass(runner, mpos:x(), mpos:y(), angle, flag, power)
	end

	return execute, matchPos
end
gSkillTable.CreateSkill{
	name = "SelfPass",
	execute = function (self)
		print("This is in skill"..self.name)
	end
}