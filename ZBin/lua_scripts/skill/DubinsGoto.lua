function DubinsGoto(task)
	local mpos
	local angle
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
		
		return CDubinsGoto(runner, mpos:x(), mpos:y(), angle)
	end

	return execute, matchPos
end
gSkillTable.CreateSkill{
	name = "DubinsGoto",
	execute = function (self)
		print("This is in skill"..self.name)
	end
}