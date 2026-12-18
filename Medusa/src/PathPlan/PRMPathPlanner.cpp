#include "PRMPathPlanner.h"
#include "GDebugEngine.h"
#include "parammanager.h"
#include <queue>

CPRMPathPlanner::CPRMPathPlanner()
{
    inited = false;
    isZBreak = false;
    circleCenter = CGeoPoint(0.0, 0.0);
    circleRadius = 0.0;
    maxNodeNum = 100;
    maxMiddlePointSpeed = 1000;
    maxMiddlePointRotSpeed = 3;
    // for basic debug
    drawDebug = false;
    drawAStarDebug = true;
    drawRoute = false;
    ZSS::ZParamManager::instance()->loadParam(maxNodeNum, "CGotoPositionV2/PRM_MAX_NODE", 100);
}

void CPRMPathPlanner::initPlanner(const bool &planInOurField, const bool &isZBreak, const CGeoPoint &circleCenter, const double &circleRadius)
{
    srand(time(NULL));
    inited = true;
    if(planInOurField)
    {
        upperLimit = PARAM::Field::PITCH_WIDTH / 2.0 + PARAM::Vehicle::V2::PLAYER_SIZE;
        lowerLimit = -PARAM::Field::PITCH_WIDTH / 2.0 - PARAM::Vehicle::V2::PLAYER_SIZE;
        leftLimit = -PARAM::Field::PITCH_LENGTH / 2.0 - PARAM::Vehicle::V2::PLAYER_SIZE;
        rightLimit = -PARAM::Vehicle::V2::PLAYER_SIZE;
    }
    else
    {
        upperLimit = PARAM::Field::PITCH_WIDTH / 2.0 + PARAM::Vehicle::V2::PLAYER_SIZE;
        lowerLimit = -PARAM::Field::PITCH_WIDTH / 2.0 - PARAM::Vehicle::V2::PLAYER_SIZE;
        leftLimit = -PARAM::Field::PITCH_LENGTH / 2.0 - PARAM::Vehicle::V2::PLAYER_SIZE;
        rightLimit = PARAM::Field::PITCH_LENGTH / 2.0 + PARAM::Vehicle::V2::PLAYER_SIZE;
    }

    this->isZBreak = isZBreak;
    this->circleCenter = circleCenter;
    this->circleRadius = circleRadius;
}

void CPRMPathPlanner::planPath(const ObstaclesNew &obs, const stateNew &start, const stateNew &target)
{
    if(!inited)
    {
        std::cerr << "PRM Path Planner not initted!" << std::endl;
        return;
    }

    pathPoints.clear();
    nodes.clear();
    this->obs = obs;
    this->start = start;
    this->target = target;

    GDebugEngine::Instance()->gui_debug_msg(start.pos, "start", COLOR_CYAN);
    GDebugEngine::Instance()->gui_debug_msg(target.pos, "target", COLOR_CYAN);
    if(isZBreak)
        generateNodesInCircle();
    else
        generateNodes();

    const bool success = searchRoute();
    if(!success)
    {
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0, 0), "PRM Path Planner failed!", COLOR_RED);
        std::cerr << "PRM Path Planner failed!" << std::endl;
        return;
    }
}

void CPRMPathPlanner::generateNodes()
{
    // generate nodes
    for(int i = 0; i < maxNodeNum; i++)
    {
        // adjust limits according to the start and target
        const double xDiff = target.pos.x() - start.pos.x();
        const double yDiff = target.pos.y() - start.pos.y();
        const double width = abs(xDiff) < PARAM::Field::PITCH_LENGTH / 4 ? xDiff / abs(xDiff) * PARAM::Field::PITCH_LENGTH / 4 : xDiff;
        const double height = abs(yDiff) < PARAM::Field::PITCH_WIDTH / 4 ? yDiff / abs(yDiff) * PARAM::Field::PITCH_WIDTH / 4 : yDiff;
        const double leftBound = start.pos.x() - 0.5 * width;
        const double rightBound = target.pos.x() + 0.5 * width;
        const double lowerBound = start.pos.y() - 0.5 * height;
        const double upperBound = target.pos.y() + 0.5 * height;
        const double x = (double)rand() / RAND_MAX * (rightBound - leftBound) + leftBound;
        const double y = (double)rand() / RAND_MAX * (upperBound - lowerBound) + lowerBound;
        const CGeoPoint pos = CGeoPoint(x, y);
        if(pos.x() > leftLimit && pos.x() < rightLimit && pos.y() > lowerLimit && pos.y() < upperLimit)
        {
            // check if the node is too close to the start or target
            const double distToStart = start.pos.dist(pos);
            const double distToTarget = target.pos.dist(pos);
            if(distToStart < 2.0 * PARAM::Vehicle::V2::PLAYER_SIZE || distToTarget < 2.0 * PARAM::Vehicle::V2::PLAYER_SIZE)
            {
                i--;
                continue;
            }
            node newNode(pos, distToTarget);
            nodes.push_back(newNode);
            // add neighbors that does not collide with obstacles
            for(int k = 0; k < nodes.size() - 1; k++)
            {
                if(!obs.check(pos, nodes[k].getPos()))
                    continue;
                newNode.addNeighbor(k, nodes[k].getPos().dist(pos));
                nodes[k].addNeighbor(nodes.size() - 1, nodes[k].getPos().dist(pos));
            }
            if(drawDebug)
            {
                GDebugEngine::Instance()->gui_debug_x(pos, COLOR_ORANGE);
                std::map neighbors = newNode.getNeighbors();
                for(auto it = neighbors.begin(); it != neighbors.end(); it++)
                    GDebugEngine::Instance()->gui_debug_line(pos, nodes[it->first].getPos(), COLOR_ORANGE);
            }
        }
    }
}

void CPRMPathPlanner::generateNodesInCircle()
{
    // generate nodes in circle
    for(int i = 0; i < maxNodeNum; i++)
    {
        const double angle = (double)rand() / RAND_MAX * 2.0 * PARAM::Math::PI;
        const double dist = (double)rand() / RAND_MAX * circleRadius;
        const CGeoPoint pos = circleCenter + CVector(dist * cos(angle), dist * sin(angle));
        if(pos.x() > leftLimit && pos.x() < rightLimit && pos.y() > lowerLimit && pos.y() < upperLimit)
        {
            // check if the node is too close to the start or target
            const double distToStart = start.pos.dist(pos);
            const double distToTarget = target.pos.dist(pos);
            if(distToStart < 2.0 * PARAM::Vehicle::V2::PLAYER_SIZE || distToTarget < 2.0 * PARAM::Vehicle::V2::PLAYER_SIZE)
            {
                i--;
                continue;
            }
            node newNode(pos, distToTarget);
            nodes.push_back(newNode);
            // add neighbors that does not collide with obstacles
            for(int k = 0; k < nodes.size() - 1; k++)
            {
                if(!obs.check(pos, nodes[k].getPos()))
                    continue;
                newNode.addNeighbor(k, nodes[k].getPos().dist(pos));
                nodes[k].addNeighbor(nodes.size() - 1, nodes[k].getPos().dist(pos));
            }
        }
    }
}

bool CPRMPathPlanner::searchRoute()
{
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-2000,-1400), "searching route", COLOR_ORANGE);
    pathPoints.clear();
    // add start node
    node startNode(start.pos, start.pos.dist(target.pos), 0.0);
    // add neighbors to start node
    for(int i = 0; i < nodes.size(); i++)
    {
        if(!obs.check(start.pos, nodes[i].getPos()))
            continue;
        startNode.addNeighbor(i, nodes[i].getPos().dist(start.pos));
        nodes[i].addNeighbor(nodes.size() - 1, nodes[i].getPos().dist(start.pos));
        if(drawDebug)
        {
            GDebugEngine::Instance()->gui_debug_x(start.pos, COLOR_PURPLE);
            std::map neighbors = startNode.getNeighbors();
            for(auto it = neighbors.begin(); it != neighbors.end(); it++)
                GDebugEngine::Instance()->gui_debug_line(start.pos, nodes[it->first].getPos(), COLOR_CYAN);
        }
    }
    nodes.push_back(startNode);
    // add target node
    node targetNode(target.pos, 0.0, 0.0);
    bool targetAvailable = false;
    // add neighbors to target node
    for(int i = 0; i < nodes.size(); i++)
    {
        if(!obs.check(target.pos, nodes[i].getPos()))
            continue;
        targetNode.addNeighbor(i, nodes[i].getPos().dist(target.pos));
        nodes[i].addNeighbor(nodes.size() - 1, nodes[i].getPos().dist(target.pos));
        targetAvailable = true;
        if(drawDebug)
        {
            GDebugEngine::Instance()->gui_debug_x(target.pos, COLOR_PURPLE);
            std::map neighbors = targetNode.getNeighbors();
            for(auto it = neighbors.begin(); it != neighbors.end(); it++)
                GDebugEngine::Instance()->gui_debug_line(target.pos, nodes[it->first].getPos(), COLOR_CYAN);
        }
    }
    
    if(!targetAvailable) // find the closest node to target
    {
        if(drawAStarDebug)
            cout << "target not available!" << endl;
        double minDist = 1000000.0;
        int closestNodeIndex = -1;
        for(int i = nodes.size() - 1; i >= 0; i--)
        {
            if(nodes[i].getDist() < minDist)
            {
                minDist = nodes[i].getDist();
                closestNodeIndex = i;
            }
        }
        if(closestNodeIndex == -1)
        {
            if(drawAStarDebug)
                cout << "closestNodeIndex == -1, no closest node found!" << endl;
            return false;
        }
        if(drawAStarDebug)
            cout << "closestNodeIndex: " << closestNodeIndex << endl;
        // set the closest node to target as the target node
        targetNode = nodes[closestNodeIndex];
    }
    else nodes.push_back(targetNode);

    // // A* search   currently buggy
    // std::list<std::pair<int, double>> openList;
    // openList.push_back(std::make_pair(nodes.size() - 2, start.pos.dist(target.pos)));
    // nodes[nodes.size() - 2].setVisited(true);
    // while(!openList.empty())
    // {
    //     std::cout << "open list size: " << openList.size() << std::endl;
    //     int curNodeIndex = openList.front().first;
    //     double curNodeG = openList.front().second - nodes[curNodeIndex].getDist();
    //     openList.pop_front();
    //     if(curNodeIndex == nodes.size() - 1)
    //     {
    //         //trace back
    //         pathPoints.push_back(target);
    //         int curNodeIndex = nodes.size() - 1;
    //         while(curNodeIndex != nodes.size() - 2)
    //         {
    //             int nextNodeIndex = nodes[curNodeIndex].getParent();
    //             stateNew point(nodes[nextNodeIndex].getPos(), 0.0);
    //             pathPoints.push_back(point);
    //             curNodeIndex = nextNodeIndex;
    //         }
    //         std::reverse(pathPoints.begin(), pathPoints.end());
    //         return true;
    //     }
    //     // add neighbors to open list
    //     std::map neighbors = nodes[curNodeIndex].getNeighbors();
    //     for(auto it = neighbors.begin(); it != neighbors.end(); it++)
    //     {
    //         if(nodes[it->first].getVisited())
    //             continue;
    //         nodes[it->first].setVisited(true);
    //         nodes[it->first].setParent(curNodeIndex);
    //         //insert into open list according to the f value
    //         double f = curNodeG + it->second + nodes[it->first].getDist();
    //         auto it2 = openList.begin();
    //         for(; it2 != openList.end(); it2++)
    //         {
    //             if(it2->second > f)
    //                 break;
    //         }
    //         openList.insert(it2, std::make_pair(it->first, f));
    //     }
    // }
    pathPoints.push_back(start);
    // firstly check if any of target's neighbors is reachable
    std::map targetNeighbors = nodes[nodes.size() - 1].getNeighbors();
    std::map startNeighbors = nodes[nodes.size() - 2].getNeighbors();
    for(auto it = targetNeighbors.begin(); it != targetNeighbors.end(); it++)
    {
        if(startNeighbors.find(it->first) != startNeighbors.end())
        {
            stateNew point(nodes[it->first].getPos(), 0.0);
            pathPoints.push_back(point);
            pathPoints.push_back(target);
            for(int i=1;i<pathPoints.size();i++)
            {
                // draw debug
                GDebugEngine::Instance()->gui_debug_x(pathPoints[i].pos, COLOR_YELLOW);
                CGeoPoint displayPos = pathPoints[i].pos;
                displayPos.setY(pathPoints[i].pos.y() + 100);
                GDebugEngine::Instance()->gui_debug_msg(displayPos, QString("%1").arg(i).toLatin1(), COLOR_YELLOW);
                GDebugEngine::Instance()->gui_debug_line(pathPoints[i-1].pos, pathPoints[i].pos, COLOR_YELLOW);
            }
            return true;
        }
    }
    int search_method = 1;
    if(search_method == 0)
    {
        // greedy best first search
        int curNodeIndex = nodes.size() - 2;
        stateNew lastPoint = start;
        GDebugEngine::Instance()->gui_debug_x(lastPoint.pos, COLOR_BLUE);
        while(curNodeIndex != nodes.size() - 1)
        {
            // find the neighbor with the smallest distance to the target
            std::map neighbors = nodes[curNodeIndex].getNeighbors();
            int nextNodeIndex = -1;
            double minDist = 1000000.0;
            for(auto it = neighbors.begin(); it != neighbors.end(); it++)
            {
                if(nodes[it->first].getVisited())
                    continue;
                if(nodes[it->first].getDist() < minDist)
                {
                    nextNodeIndex = it->first;
                    minDist = nodes[it->first].getDist();
                }
            }
            if(nextNodeIndex == -1){
                return false;
            }
            
            stateNew point(nodes[nextNodeIndex].getPos(), 0.0);
            lastPoint = point;
            pathPoints.push_back(point);
            nodes[curNodeIndex].setVisited(true);
            nodes[nextNodeIndex].setParent(curNodeIndex);
            curNodeIndex = nextNodeIndex;

            if(drawAStarDebug)
            {
                GDebugEngine::Instance()->gui_debug_x(point.pos, COLOR_YELLOW);
                CGeoPoint displayPos = point.pos;
                displayPos.setY(point.pos.y() + 100);
                GDebugEngine::Instance()->gui_debug_msg(displayPos, QString("%1:%2").arg(nextNodeIndex).arg(minDist).toLatin1(), COLOR_YELLOW);
                GDebugEngine::Instance()->gui_debug_line(lastPoint.pos, point.pos, COLOR_YELLOW);
            }
        }
        return true;
    }
    // Astar search
    else if(search_method == 1)
    {
        stateNew lastPoint = start;
        std::priority_queue<node, vector<node>, cmp> openList;

        cameFromMap came_from;
        CostMap cost_so_far;
        cost_so_far[startNode] = 0;
        openList.push(startNode);
        bool pathFound = false;

        node current;
        int curNodeIndex = nodes.size() - 2;

        while(!openList.empty())
        {
            current = openList.top();   // get the node with the smallest priority
            if(drawAStarDebug)
                GDebugEngine::Instance()->gui_debug_x(current.getPos(), COLOR_WHITE);
            openList.pop();

            if((!targetAvailable && current.getDist() < 4 * PARAM::Vehicle::V2::PLAYER_SIZE) ||
                (targetAvailable && current == targetNode)) // target reached
            {
                pathFound = true;
                break;
            }

            // find the index of current node
            curNodeIndex = -1;
            for(int i = 0; i < nodes.size(); i++)
            {
                if(nodes[i] == current)
                {
                    curNodeIndex = i;
                    break;
                }
            }
            if(curNodeIndex == -1)
            {
                if(drawAStarDebug)
                    std::cout << "curNodeIndex == -1, node not found!" << std::endl;
                return false;
            }

            std::map neighbors = nodes[curNodeIndex].getNeighbors();
            static int neighborCount = 0;
            neighborCount = 0;
            for(auto it = neighbors.begin(); it != neighbors.end(); it++)   // iterate through neighbors
            {   
                if(nodes[it->first].getVisited()) continue;

                node next = nodes[it->first];
                double new_cost = cost_so_far[current] + it->second;

                // if the new cost is smaller than the old one or the node is not in the map
                if(cost_so_far.find(next) == 0 || new_cost < cost_so_far[next])
                {
                    cost_so_far[next] = new_cost;
                    double priority = new_cost + next.getPos().dist(target.pos);
                    next.setPriority(priority);                 
                    openList.push(nodes[it->first]);
                    came_from[next] = current;
                    nodes[it->first].setVisited(true);
                }
            }
        }

        // output path
        if(came_from.size() == 0)
        {
            if(drawAStarDebug)
            {
                if(came_from.size() == 0) cout << "path not found: came_from.size() == 0" << endl;
                if(!pathFound) cout << "path not found: !pathFound" << endl;
                GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0,100), "no path found", COLOR_ORANGE);
            }
            return false;
        }
        else
        {
            pathPoints.clear();
            if(drawAStarDebug)
                cout << "path output..." << endl;
            if(!pathFound/*  && !targetAvailable */)  // if no path found
            {
                if(drawAStarDebug)
                    cout << "openList is empty, but path not found!" << endl;

                return false;
                // // search the closest node to target
                // double minDist = 1000000.0;
                // int closestNodeIndex = -1;
                // for(int i = 0; i < nodes.size(); i++)
                // {
                //     if(nodes[i].getDist() < minDist && nodes[i].getVisited())
                //     {
                //         minDist = nodes[i].getDist();
                //         closestNodeIndex = i;
                //     }
                // }
                // if(closestNodeIndex == -1)
                // {
                //     if(drawAStarDebug)
                //         cout << "closestNodeIndex == -1, no closest node found!" << endl;
                //     return false;
                // }
                // current = nodes[closestNodeIndex];
                // if(drawDebug)
                //     cout << "closestNodeIndex: " << closestNodeIndex << endl;

                // if(current == startNode)
                // {
                //     if(drawAStarDebug)
                //         cout << "current == startNode" << endl;
                //     stateNew point(current.getPos(), 0.0);
                //     pathPoints.push_back(point);
                //     return true;
                // }
            }
            int loopTime = 0;
            node last = current;
            while(!(current == startNode))
            {
                loopTime++;
                stateNew point(current.getPos(), 0.0);
                pathPoints.push_back(point);
                if(current == came_from[current] && !(current == startNode))
                {
                    if(drawAStarDebug)
                        cout << "current == came_from[current], loopTime: " << loopTime << ", size of came_from: " << came_from.size() << endl;
                        cout << "current: " << current.getPos().x() << ", " << current.getPos().y() << "last: " << last.getPos().x() << ", " << last.getPos().y() << endl;
                    return false;
                }
                last = current;
                current = came_from[current];
            }
            
            // reverse the path
            pathPoints.push_back(start);
            std::reverse(pathPoints.begin(), pathPoints.end());
            
            if(drawAStarDebug)
            {
                GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0,300), "A star path found", COLOR_ORANGE);
                GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0,400), "Size of pathPoints: " + QString::number(pathPoints.size()).toLatin1(), COLOR_ORANGE);
                // debug display
                for(int i = 1; i < pathPoints.size(); i++)
                {
                    GDebugEngine::Instance()->gui_debug_x(pathPoints[i].pos, COLOR_YELLOW);
                    CGeoPoint displayPos = pathPoints[i].pos;
                    displayPos.setY(pathPoints[i].pos.y() + 100);
                    GDebugEngine::Instance()->gui_debug_msg(displayPos, QString("%1").arg(i).toLatin1(), COLOR_YELLOW);
                    GDebugEngine::Instance()->gui_debug_line(pathPoints[i-1].pos, pathPoints[i].pos, COLOR_YELLOW);
                    if(i == 1)
                    {
                        CGeoPoint displayPos = pathPoints[i-1].pos;
                        displayPos.setY(pathPoints[i-1].pos.y() + 100);
                        GDebugEngine::Instance()->gui_debug_msg(displayPos, QString("%1").arg(i-1).toLatin1(), COLOR_YELLOW);
                    }
                }
            }
            return true;
        }
    }
}
