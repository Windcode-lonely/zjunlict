function CircleRushV2(task)
	local mpos
	local radius
	local circle_out_angle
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
		if type(task.radius) == "function" then
			radius = task.radius()
		else
			radius = task.radius
		end
		if type(task.circle_out_angle) == "function" then
			circle_out_angle = task.circle_out_angle()
		else
			circle_out_angle = task.circle_out_angle
		end
		if type(task.flag) == "function" then
			usedir = task.flag()
		else
			usedir = task.flag	
		end
		if type(task.style) == "function" then
			style = task.style()
		else
			style = task.style	
		end
		
		return CCircleMotionV2(runner, mpos:x(), mpos:y(), radius, circle_out_angle, usedir, style)
	end

	return execute, matchPos
end
gSkillTable.CreateSkill{
	name = "CircleRushV2",
	execute = function (self)
		print("This is in skill"..self.name)
	end
}