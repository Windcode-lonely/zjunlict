#include "D_Star_planner.h"
//#include <cmath>

D_star_Planner::D_star_Planner(){}

void D_star_Planner::init_d_planner(_area_types _area_type, double* _area_param, size_t dense){
    this->area_type = _area_type;
    this->area_param = _area_param;
    this->density = dense;
}

bool D_star_Planner::Is_in_Dstar_field(CGeoPoint p)
{
    switch(this->area_type){
        case No_constrain : {
            return true;
        }
        case Rectangle : {
///Note:       left = this->area_param[0];
///            up = this->area_param[1];
///            right = this->area_param[2];
///            down = this->area_param[3];
            auto area_len = this->area_param[2] - this->area_param[0];
            auto area_height = this->area_param[1] - this->area_param[3];
            return (abs(p.x())<area_len/2 && abs(p.y())<area_height/2);
        }
        case Circle : {
            CGeoPoint center(this->area_param[0], this->area_param[1]);
            double radius = this->area_param[2];
            return ((p - center).mod() <= radius);
        }
    }
}

void D_star_Planner::planPath_v2(ObstaclesNew *obs, stateNew start, stateNew target)
{
    clean_graph();
    Path.clear();

    this->_obs = obs;
    this->_start = start;
    this->_target = target;

    build_graph_v2();

    A_star_search();
    build_path();
}

void D_star_Planner::build_graph_v2()
{
    this->node_start = new graph_node(_start.pos);
    this->node_target = new graph_node(_target.pos);

    node_target->dist_h = 0; //This should be explicitly set.
    node_start->dist_h = (_start.pos - _target.pos).mod();

//    node_start->is_connect_start = true;

    Graph.push_back(node_start);
    Graph.push_back(node_target);

    if (Is_in_Dstar_field(last_closest_tostart_Point) && _obs->check(last_closest_tostart_Point)){
        this->last_closest_tostart_node = new graph_node(last_closest_tostart_Point);
        this->last_closest_tostart_node->dist_h = (this->last_closest_tostart_Point - node_target->location).mod();
        Graph.push_back(this->last_closest_tostart_node);

    }
    if (Is_in_Dstar_field(last_closest_totarget_Point) && _obs->check(last_closest_totarget_Point)){
        this->last_closest_totarget_node = new graph_node(last_closest_totarget_Point);
        this->last_closest_totarget_node->dist_h = (this->last_closest_totarget_Point - node_target->location).mod();
        Graph.push_back(this->last_closest_totarget_node);
    }

    std::set<int> obs_in_graph;

    for (size_t i = 1; i<Graph.size(); ++i){
        float p1x = Graph[i]->location.x(); float p1y = Graph[i]->location.y();
        for (size_t j=0; j<i; ++j){
            float p2x = Graph[j]->location.x(), p2y = Graph[j]->location.y();
            bool is_direct_reachable = true;
            for (size_t k=0; k<_obs->obs.size(); ++k){
                //Put every obstacle that is on the line between
                //start and target in the obst_onpath_index list.
                if (!_obs->obs[k].check(p1x, p1y, p2x, p2y)){
                    is_direct_reachable = false;
                    //Note that the graph size changes in the following line.
                    //Whether the obstacle is already in the list is judge in the function.
                    add_node_by_obstacle_v2(k, obs_in_graph);
                }
            }
            if (is_direct_reachable){
                Graph[i]->adjacent_list.push_back(Graph[j]);
                Graph[j]->adjacent_list.push_back(Graph[i]);
            }
        }
    }

    for (size_t i = 2; i<Graph.size(); ++i){
        if (Graph[i]->adjacent_list.empty()) Graph.erase(Graph.begin()+i);
    }

    /// Handle the conditions : where the start or end are not connected to other nodes.
    /// Why we handle this explicitly : normally the chances of other parts not connected is almost impossible,
    /// due to the connection rule.
    /// But the starting and finishing point can frequently be separated because it can be very close to obstacles.
    /// This is made to eliminate a lot of cases that the planning fails.
    /// Simply connect them to the nearest node.
    /// But note the cases that the nearset node jumps, so add a epsilon to mitigate this phenomena.
    if (Graph[0]->adjacent_list.size() == 0){
        size_t closest_id = 1;
        double closest_dist = Graph[0]->dist_h; //The distance from start to end
        for (size_t i=2; i<Graph.size(); ++i){
            if ((Graph[i]->location - node_start->location).mod() < closest_dist){
                closest_dist = (Graph[i]->location - node_start->location).mod();
                closest_id = i;
            }
        }
        // Avoid the frequent change between middle points when replanning
        if (abs((Graph[closest_id]->location - last_closest_tostart_Point).mod() -
                (Graph[closest_id]->location - _start.pos).mod()) < 30
                && last_closest_tostart_node != nullptr){
            Graph[0]->adjacent_list.push_back(last_closest_tostart_node);
            last_closest_tostart_node->adjacent_list.push_back(Graph[0]);
        }
        else {
            Graph[0]->adjacent_list.push_back(Graph[closest_id]);
            Graph[closest_id]->adjacent_list.push_back(Graph[0]);
            last_closest_tostart_Point = Graph[closest_id]->location;
        }
    }

    if (Graph[1]->adjacent_list.size() == 0){
        //No connection to the target! Then use the cloest point as the target
        //Only problem here is that the target may be reached somehow. Not verified.
        size_t closest_id = 0; //The Start
        for (size_t i=2; i<Graph.size(); ++i){
            if (Graph[i]->dist_h < Graph[closest_id]->dist_h){
                closest_id = i;
            }
        }

        // Avoid the frequent change between middle points when replanning
        if (abs((_target.pos - last_closest_totarget_Point).mod() - Graph[closest_id]->dist_h) < 30
                && last_closest_totarget_node != nullptr){
            Graph[1]->adjacent_list.push_back(last_closest_totarget_node);
            last_closest_totarget_node->adjacent_list.push_back(Graph[1]);
        }
        else{
            Graph[1]->adjacent_list.push_back(Graph[closest_id]);
            Graph[closest_id]->adjacent_list.push_back(Graph[1]);
            last_closest_totarget_Point = Graph[closest_id]->location;
        }
    }
}

/*
* There are two conditions that an obstacle should be added:
*    1. A node is on an obstacle and therefore not reachable
*    2. An obstacle is on the path from one node to another
*/

void D_star_Planner::add_node_by_obstacle_v2(int obst_id, std::set<int>& obs_in_graph)
{
/*
    The recursion will go to ifinity if the judgement is missed.
*/
    if (obs_in_graph.find(obst_id) != obs_in_graph.end()){
        return;
    }

    obs_in_graph.insert(obst_id); //The only place to make changes to the "obs_in_graph" set.

    ObstacleNew obst(_obs->obs[obst_id]);

    if (obst.getType() == ObstacleNewType::OBS_CIRCLE_NEW){
        CGeoPoint obst_pos = obst.getStart();

        /// This way of building the direction_vec decrease the graph changes,
        /// because the target pos don't change so frequently.
        /// In this way the path is more stable.
        CVector direction_vec = (obst_pos - _target.pos).unit()/*(_start.pos - obst_pos).unit()*/;
        auto obs_radius = obst.getRadius();
        auto car_radius = _obs->getRobotRadius();
        double avoid_radius = obs_radius + car_radius;

        double dense_increase_rate = 1;
        if ((obst_pos - node_start->location).mod() < 1000 || (obst_pos - node_target->location).mod() < 1000){
            dense_increase_rate = 2;
        }

        double angle_delta = 2.0*M_PI /(int)(this->density * dense_increase_rate);
        double expand_rate = 1 / cos(angle_delta / 2); //Wai Jie Duobianxing
        expand_rate *= 1.1; // Expand a little to avoid failure

        CGeoPoint node_pos_list[(int)(this->density * dense_increase_rate)];

        for (int i=0; i < (int)(this->density * dense_increase_rate); ++i){
            node_pos_list[i] = obst_pos + direction_vec.rotate(2.0*M_PI / (int)(this->density * dense_increase_rate) * i)
                    * avoid_radius * expand_rate;

//            GDebugEngine::Instance()->gui_debug_x(node_pos_list[i], 4);

//            CVector Center_to_pos_Vec = node_pos_list[i] - obst_pos;

//            // Compensate the obstacle speed
//            if (Center_to_pos_Vec * obst.getVel() > 0){ // Only this kind of path point can be affected
//                node_pos_list[i] = node_pos_list[i] +
//                        (0.1 * FRAME_PERIOD * Center_to_pos_Vec * obst.getVel()) * Center_to_pos_Vec.unit();
//            }
//            GDebugEngine::Instance()->gui_debug_x(node_pos_list[i],3);
        }

        //The container vector to store the obstacles that make the node_pos unavailable
        std::vector<int> obst_id_to_add;
        for (auto node_pos : node_pos_list){
            if (!Is_in_Dstar_field(node_pos)) {
                continue;
            }

            //Increase efficiency
            obst_id_to_add.clear();

            if (_obs->check(node_pos, obst_id_to_add)){
                //Check whether the node is on an obstacle and record the index of the obstacle.
                graph_node* coner_to_add = new graph_node(node_pos);
                coner_to_add->dist_h = (node_pos - _target.pos).mod();
                Graph.push_back(coner_to_add);
            }
            else{
                for (auto obst : obst_id_to_add)
                    add_node_by_obstacle_v2(obst, obs_in_graph);
            }
        }
    }
    /// The cases for Rectangle and Long circle are similar to above.
    /// The points are relatively more static than circles.
    /// You may improve the choice of node_pos for these two cases.
    else if (obst.getType() == ObstacleNewType::OBS_RECTANGLE_NEW){
        CGeoPoint node_pos_list[4];

        CGeoPoint coner1 = obst.getStart();
        CGeoPoint coner2 = obst.getEnd();

        double x_left = coner1.x()<coner2.x() ? coner1.x() : coner2.x();
        double x_right = coner1.x()<coner2.x() ? coner2.x() : coner1.x();
        double y_up = coner1.y() > coner2.y() ? coner1.y() : coner2.y();
        double y_down = coner1.y() > coner2.y() ? coner2.y() : coner1.y();

        CGeoPoint leftup(x_left, y_up);
        CGeoPoint rightup(x_right, y_up);
        CGeoPoint leftdown(x_left, y_down);
        CGeoPoint rightdown(x_right, y_down);

        CVector direction_vec(1, 0);
        direction_vec = direction_vec.rotate(M_PI/4);
        direction_vec = direction_vec * _obs->getRobotRadius() * 2;

        node_pos_list[0] = leftup + direction_vec.rotate(M_PI/2);
        node_pos_list[1] = rightup + direction_vec;
        node_pos_list[2] = rightdown + direction_vec.rotate(-M_PI/2);
        node_pos_list[3] = leftdown + direction_vec.rotate(M_PI);

        std::vector<int> obst_id_to_add;
        for (auto node_pos : node_pos_list){
            if (!Is_in_Dstar_field(node_pos)) continue;
            obst_id_to_add.clear();
            if (_obs->check(node_pos, obst_id_to_add)){
                graph_node* coner_to_add = new graph_node(node_pos);
                coner_to_add->dist_h = (node_pos - _target.pos).mod();
                Graph.push_back(coner_to_add);
            }
            else{
                for (auto obst : obst_id_to_add)
                    add_node_by_obstacle_v2(obst, obs_in_graph);
            }
        }
    }
    else if(obst.getType() == ObstacleNewType::OBS_LONG_CIRCLE_NEW){
        CGeoPoint node_pos_list[6];

        CGeoPoint center1 = obst.getStart();
        CGeoPoint center2 = obst.getEnd();

        double avoid_len = _obs->getRobotRadius() + obst.getRadius();
        double expand_rate = 1.5;

        CVector direction_vec = (center2 - center1).unit()*avoid_len*expand_rate;

        node_pos_list[0] = center1 + direction_vec.rotate(M_PI/2);
        node_pos_list[1] = center1 + direction_vec.rotate(M_PI);
        node_pos_list[2] = center1 + direction_vec.rotate(-M_PI/2);
        node_pos_list[3] = center2 + direction_vec;
        node_pos_list[4] = center2 + direction_vec.rotate(M_PI/2);
        node_pos_list[5] = center2 + direction_vec.rotate(-M_PI/2);

        std::vector<int> obst_id_to_add;
        for (auto node_pos : node_pos_list){
            if (!Is_in_Dstar_field(node_pos)) continue;
            obst_id_to_add.clear();

            if (_obs->check(node_pos, obst_id_to_add)){
                graph_node* coner_to_add = new graph_node(node_pos);
                coner_to_add->dist_h = (node_pos - _target.pos).mod();
                Graph.push_back(coner_to_add);
            }
            else{
                for (auto obst : obst_id_to_add)
                    add_node_by_obstacle_v2(obst, obs_in_graph);
            }
        }
    }
}

/*
*   Display the graph.
*/
void D_star_Planner::show_graph(int debug_color)
{
    for (size_t i=0; i<Graph.size(); ++i){
        GDebugEngine::Instance()->gui_debug_x(Graph[i]->location);
        for (size_t j=0; j<Graph[i]->adjacent_list.size(); ++j){
            GDebugEngine::Instance()->gui_debug_line(Graph[i]->location, Graph[i]->adjacent_list[j]->location, debug_color);
        }
    }
}

void D_star_Planner::clean_graph()
{
    for (size_t i=0; i<Graph.size(); ++i){
        delete Graph[i];
    }
    Graph.clear();
    last_closest_tostart_node = nullptr;
    last_closest_totarget_node = nullptr;
}


/*
*   A_star_search.
*   The reason for a_star rather than d_star is because the environment is actually completely observable.
*   And D_star increase the efficiency when some obstacles are not seen but later found, the search used the previosly generated info.
*   !! Improvement : Change the priority_queue to multilist. So no need to use the annoying comparing struct (compare_node)
*   !! Also, insertion and deletion should be quicker on average.
*/
void D_star_Planner::A_star_search()
{

    node_start->dist_start = 0; //Set the source

    std::set<graph_node*, compare_node> p_queue; //Search, insert and delete should be O(NlogN) in red-black tree.
//    std::multimap<double, graph_node*> openSet;

    graph_node* current = nullptr;

    p_queue.insert(node_start);
//    openSet.insert(make_pair(node_start->dist_h+node_start->dist_start, node_start));

//    while(!openSet.empty())
    while(!p_queue.empty()){
        current = *(p_queue.begin());
//        current = openSet.begin()->second; ...There are other changes to make...

        if (current == node_target){
            return;
        }
        p_queue.erase(p_queue.begin());

        current->is_closed = true;

        for (auto adj_node : current->adjacent_list){
            double temp_g_dist = current->dist_start + \
                    (current->location - adj_node->location).mod();
            if (temp_g_dist < adj_node->dist_start){
                adj_node->predecessor = current;
                adj_node->dist_start = temp_g_dist;
            }
            if (!adj_node->is_closed){
                auto temp = p_queue.find(adj_node); //An iterator.
                if (temp == p_queue.end()){//The node doesn't exist.
                    p_queue.insert(adj_node);
                }
                else{ //The node already exists. Maintain the tree structure requires deleting and inserting.
                    p_queue.erase(temp);
                    p_queue.insert(adj_node);
                }
            }
        }
    }
}

void D_star_Planner::build_path()
{
    graph_node* iter = node_target;

    while(iter->predecessor != nullptr){
        this->Path.push_back(iter->location);
        if (iter->predecessor == node_start){
            this->NextPoint = iter->location;
        }
        iter = iter->predecessor;
    }
}

void D_star_Planner::Draw_Path()
{
    //The last element in 'Path' is source.
    //If there is no element in the path, then the path planning failed.
    for (int j=Path.size()-2; j>=0; --j){ //Note that you cannot use unsigned number here!!!
        GDebugEngine::Instance()->gui_debug_line(Path[j], Path[j+1], 8);
    }
}
