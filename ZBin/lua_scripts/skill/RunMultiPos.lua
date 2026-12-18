function RunMultiPos(task)
 	local curIndex = 1
 	local mpos = {}
 	local mdir
 	local mflag = task.flag or 0
 	local msender = task.sender
 	local mclose  = task.close
 	local mdist = task.dist or 20
	local macc = task.acc or 0
	local mrec = task.rec or 0
 	local mvel = task.vel or nil
 	local lastCycle = 0

	execute = function(runner)
		if player.pos(runner):dist(mpos[curIndex]) < mdist then
			local nextIndex = (curIndex) % table.getn(mpos) + 1
			if mclose == nil or mclose then
				curIndex = nextIndex
			else
				if nextIndex > curIndex then
				 	curIndex = nextIndex
				end 
			end
 		end
 		
 		if type(task.sender) == "string" then
 			msender = player.num(task.sender)
 		end

 		if type(task.dir) == "function" then
			mdir = task.dir(runner)
		elseif type(task.dir) == "table" then
			mdir = task.dir[curIndex]
		else
			mdir = task.dir
		end

		local ivel = CVector:new_local(0,0)
		if mvel ~= nil then
			ivel = mvel[curIndex]
		end

		lastCycle = vision:getCycle()
		return CGoCmuRush(runner, mpos[curIndex]:x(), mpos[curIndex]:y(), mdir, mflag, msender, macc, mrec, ivel:x(), ivel:y())
	end

	matchPos = function()
		if vision:getCycle() - lastCycle > 6 then
			curIndex = 1
		end
		for i=1, table.getn(task.pos) do
			if type(task.pos[i]) == "function" then
				mpos[i] = task.pos[i]()
			else	
				mpos[i] = task.pos[i]
			end
		end
		return mpos[curIndex]
	end

	return execute, matchPos
 end

 gSkillTable.CreateSkill{
 	name = "RunMultiPos",
 	execute = function (self)
 		print("This is in skill"..self.name)
 	end
 }
