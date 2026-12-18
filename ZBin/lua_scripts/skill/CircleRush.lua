function CircleRush(task)
	local mpos
	local radius
	local usedir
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
		if type(task.dir) == "function" then
			radius = task.dir()
		else
			radius = task.dir
		end
		if type(task.flag) == "function" then
			usedir = task.flag()
		else
			usedir = task.flag	
		end
		return CCircleMotion(runner, mpos:x(), mpos:y(), radius, usedir)
	end

	return execute, matchPos
end
gSkillTable.CreateSkill{
	name = "CircleRush",
	execute = function (self)
		print("This is in skill"..self.name)
	end
}