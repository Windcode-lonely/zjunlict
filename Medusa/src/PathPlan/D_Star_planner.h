#ifndef D_STAR_PLANNER_H
#define D_STAR_PLANNER_H

#include <ObstacleNew.h>
#include <geometry.h>
#include <PathPlanner.h>
#include <VisionModule.h>
#include <utility>

#include <vector>
#include <set>

namespace{
    double FRAME_PERIOD = 1 / PARAM::Vision::FRAME_RATE;
}

enum _area_types{
    No_constrain = 0,
    Rectangle = 1,
    Circle = 2
};

struct graph_node{
    CGeoPoint location;
    double dist_h; //heuristic distance to target, h score in A*
    //real distance from _start.pos, init value : a big number; g score in A*
    double dist_start = 1e8;
    vector<graph_node*> adjacent_list;
    graph_node* predecessor = nullptr;
    bool is_closed = false;
//    bool is_connect_start = false;
    graph_node(CGeoPoint loc):location(loc){}
};

//Smallest dist nodes at the front of priority_queue
//Change here to modify between Dijkstra or A*
struct compare_node{
    bool operator()(graph_node* node1, graph_node* node2)
    {
        return (node1->dist_h + node1->dist_start) < (node2->dist_h + node2->dist_start);
//        return node1->dist_start < node2->dist_start;
    }
};

class D_star_Planner
{
    ObstaclesNew *_obs;

    stateNew _start;
    stateNew _target;

    ///  Plan area decription.
    /// Area information will only be used when judging if the node is out of bound.
    //!! Had better init the params here
    _area_types area_type;
    //The left up corner & right down corner for rectangle, or the center & radius for circles
    double* area_param;

    std::vector<CGeoPoint> Path;

    CGeoPoint NextPoint;

    bool Is_in_Dstar_field(CGeoPoint p);

    void Shrink_start_or_target();

    /// The number of points around a circle obstacle
    size_t density = 4;

    /// The record of the closest point to start or target
    /// when the start or target is infeasible
    CGeoPoint last_closest_tostart_Point = CGeoPoint(1e5, 1e5);
    CGeoPoint last_closest_totarget_Point = CGeoPoint(1e5, 1e5);

    graph_node* last_closest_tostart_node = nullptr;
    graph_node* last_closest_totarget_node = nullptr;

public:
    //Special graph nodes
    graph_node* node_start = nullptr;
    graph_node* node_target = nullptr;

    std::vector<graph_node*> Graph; //Note: Graph[0] is start, and Graph[1] is finalTargetPos

    D_star_Planner();

    /// @param area_type : including rectangle and circle(for zbreak)
    /// @param area_param :
    ///     for rectangel : double area_param[4]
    ///         area_param[0] : left, area_param[1] : up, area_param[2] : right, area_param[3] : down
    ///     for circle : double area_param[3]
    ///         area_param[0] : center.x(), area_param[1] : center.y(), area_param[2] : radius
    void init_d_planner(_area_types area_type, double* area_param, size_t dense);

    CGeoPoint getTargetPos() const {
        if (this->node_target != nullptr){
            return node_target->location;
        }
        else return CGeoPoint(-5000, -4000);
    }

    CGeoPoint getStartPos() const {
        if (this->node_start != nullptr){
            return node_start->location;
        }
        else return CGeoPoint(5000, 4000);
    }

    void planPath(ObstaclesNew *obs, stateNew start, stateNew target);
    void planPath_v2(ObstaclesNew *obs, stateNew start, stateNew target);
    void build_graph_v2();

    void add_node_by_obstacle_v2(int obst_id, std::set<int>& obs_in_graph);
    void show_graph(int debug_color = 3);

    void clean_graph();

    void A_star_search();
    void build_path();
    void Draw_Path();

    CGeoPoint getViaPoint() const{
        return NextPoint;
    }

    /*From top to bottom: the sequence from start(the next node after the plan start) to end*/
    std::vector<CGeoPoint>& getPath(){
        return Path;
    }

    bool is_Successplan() const{
        return node_target->predecessor; //Note that the node_target may not be finalTargetPos!! See: Build_graph_v2, last few lines.
    }

    bool is_finalPos_reachable() const{
        if (Graph.size()>0){
            return Graph[1]->adjacent_list.size(); //If the size greater than 0, then it must be reachable!
        }
        else return false;
    }

    int get_node_adjlist_len(graph_node* n){
        if (n != nullptr){
            return n->adjacent_list.size();
        }
        else return -1;
    }
};

#endif // D_STAR_PLANNER_H
