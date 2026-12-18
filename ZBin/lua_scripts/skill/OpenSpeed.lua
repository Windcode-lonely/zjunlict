function OpenSpeed(task)
	local usedir = task.useDir
	local mflag = task.flag
	local mspeedX = task.speedX or 0
	local mspeedY = task.speedY or 0
	local mspeedW = task.speedW or 0
	local macc = task.acc or 0
	local mpower = task.power
	local targetpos = task.target or CGeoPoint:new_local(4500,0)
	
	execute = function(runner)
		if type(task.speedX) == "function" then
			mspeedX = task.speedX(runner)
		end

		if type(task.speedY) == "function" then
			mspeedY = task.speedY(runner)
		end

		if type(task.speedW) == "function" then
			mspeedW = task.speedW(runner)
		end

		if type(task.acc) == "function" then
			macc = task.acc()
		end

		if type(task.target) == "function" then
			targetpos = task.target()
		end

		if type(task.flag) == "function" then
			mflag = task.flag()
		end

		if type(task.power) == "function" then
			mpower = task.power()
		end

		if type(task.useDir) == "function" then
			usedir = task.useDir()
		end

		if task.dir ~= nil then
			local mdir
			if type(task.dir) == "function" then
				mdir = task.dir(runner)
			else
				mdir = task.dir
			end
			mspeedX = task.mod * math.cos(mdir)
			mspeedY = task.mod * math.sin(mdir)
		end
		return COpenSpeed(runner, mspeedX, mspeedY, mspeedW, macc, usedir, mflag, targetpos:x(), targetpos:y(), mpower)
	end

	matchPos = function()
		return ball.pos()
	end

	return execute, matchPos
end

gSkillTable.CreateSkill{
	name = "OpenSpeed",
	execute = function (self)
		print("This is in skill"..self.name)
	end
}
