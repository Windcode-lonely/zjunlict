/******************************
* PRMPathPlanner.h
* Author: zak
* Created on: 2023/6/16
******************************/

#ifndef CPRMPATHPLANNER_H
#define CPRMPATHPLANNER_H
#include "PathPlanner.h"
#include "VisionModule.h"
#include "geometry.h"
#include "ObstacleNew.h"
#include "utility"

class CPRMPathPlanner
{
    bool inited;
    bool isZBreak;
    CGeoPoint circleCenter;
    double circleRadius;
    std::vector<stateNew> pathPoints;
    stateNew start;
    stateNew target;
    ObstaclesNew obs;

    double upperLimit;
    double lowerLimit;
    double leftLimit;
    double rightLimit;

    double maxNodeNum;
    double maxMiddlePointSpeed;
    double maxMiddlePointRotSpeed;

    class node
    {
        CGeoPoint pos;
        std::map<int, double> neighbors;
        double distToTarget;
        double distToStart;
        double priority;
        int parent;
        bool visited;
    public:
        node() : pos(CGeoPoint(0.0, 0.0)), distToTarget(0.0), distToStart(0.0), parent(-1), visited(false){}
        node(const CGeoPoint &pos, const double &distToTarget, /* const double &distToStart */const double &priority=0){
            this->pos = pos;
            this->distToTarget = distToTarget;
            this->distToStart = distToStart;
            this->priority = priority;
            parent = -1;
            visited = false;
        }
        const std::map<int, double> getNeighbors() const { return neighbors; }
        const CGeoPoint getPos() const { return pos; }
        const double getDist() const { return distToTarget; }
        int getParent() const { return parent; }
        bool getVisited() const { return visited; }
        void addNeighbor(const int &index, const double &cost){
            neighbors[index] = cost;
        }
        void setParent(const int &parent){
            this->parent = parent;
        }
        void setVisited(const bool &visited){
            this->visited = visited;
        }
        double getPriority() const{
            // return distToTarget + distToStart;
            return priority;
        }
        void setPriority(const double &priority){
            this->priority = priority;
        }
        bool operator<(const node &other) const{
            return getDist() < other.getDist();
        }
        bool operator==(const node &other) const{
            bool samePos = (pos.x() == other.getPos().x()) && (pos.y() == other.getPos().y());
            bool sameDist = (distToTarget == other.getDist()) && (distToStart == other.distToStart);
            return samePos && sameDist;
        }
        node& operator=(const node& other) {
            this->pos = other.pos;
            this->distToTarget = other.distToTarget;
            this->distToStart = other.distToStart;
            this->priority = other.priority;
            this->parent = other.parent;
            this->visited = other.visited;
            return *this;
        }
    };
    std::vector<node> nodes;

    void generateNodes();
    void generateNodesInCircle();
    bool searchRoute();

    bool drawDebug;
    bool drawAStarDebug;
    bool drawRoute;
public:
    CPRMPathPlanner();
    void initPlanner(const bool &planInOurField = false, const bool &isZBreak = false, const CGeoPoint &circleCenter = CGeoPoint(0.0, 0.0), const double &circleRadius = 0.0);
    void planPath(const ObstaclesNew &obs, const stateNew &start, const stateNew &target);
    const std::vector<stateNew> getPath() const{ return pathPoints; }
    bool plannerInitted() const{ return inited; }
    const std::vector<node> getNodes() const{ return nodes; }

    class CostMap {
        public:
        map<node, double> costMap;

        double& operator[](const node& p) {
            return costMap[p];
        }
        double find(node p) {
            if (costMap.find(p) == costMap.end()) {
                return 0;
            }
            return costMap[p];
        }
        int size() {
            return costMap.size();
        }
        
    };

    class cameFromMap {
        private:
            map<node, node> came_from;
        public:
            cameFromMap() : came_from() {}
            node& operator[](const node& p) {
                return came_from[p];
            }
            node& operator=(const node& p) {
                return came_from[p];
            }
            int size() {
                return came_from.size();
            }
            map<node, node>::iterator begin() {
                return came_from.begin();
            }
            map<node, node>::iterator end() {
                return came_from.end();
            }
    };

    struct cmp {
        bool operator()(node a, node b) {
            return a.getPriority() > b.getPriority();
        }
    };
};


#endif // CPRMPATHPLANNER_H
