function BezierRush(task)
	local mpos
	local mdir
	local mvel
	local p1
	local mflag  = task.flag or 0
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
			mdir = task.dir()
		else
			mdir = task.dir
		end

		if type(task.vel) == "function" then
			mvel = task.vel()
		else
			mvel = task.vel
		end

		if type(task.opos) == "function" then
			p1 = task.opos()
		elseif task.opos == nil then
			p1 = CGeoPoint:new_local(9999,9999)
		else
			p1 = task.opos
		end

		if type(task.tpos) == "function" then
			p2 = task.tpos()
		elseif task.tpos == nil then
			p2 = CGeoPoint:new_local(9999,9999)
		else
			p2 = task.tpos
		end

		return CBezierRush(runner, mpos:x(), mpos:y(), mdir, mflag, mvel:x(), mvel:y(), p1:x(), p1:y(), p2:x(), p2:y())
	end

	return execute, matchPos
end

gSkillTable.CreateSkill{
	name = "BezierRush",
	execute = function (self)
		print("This is in skill"..self.name)
	end
}