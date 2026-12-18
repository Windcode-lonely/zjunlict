function XBox(task)
	local mpos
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
		
		return CXBox(runner, mpos:x(), mpos:y())
	end

	return execute, matchPos
end

gSkillTable.CreateSkill{
	name = "XBox",
	execute = function (self)
		print("This is in skill"..self.name)
	end
}