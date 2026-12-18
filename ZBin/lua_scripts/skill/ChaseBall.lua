function ChaseBall(task)
	local mpos
	local angle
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

		if type(task.power) == "function" then
			power = task.power()
		else
			power = task.power
		end
		
		return CChaseBall(runner, mpos:x(), mpos:y(), angle, power)
	end

	return execute, matchPos
end
gSkillTable.CreateSkill{
	name = "ChaseBall",
	execute = function (self)
		print("This is in skill"..self.name)
	end
}