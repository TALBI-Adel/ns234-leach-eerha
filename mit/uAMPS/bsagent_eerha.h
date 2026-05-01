/*************************************************************************
 *
 *SCI6-K-Medoids, H-kdTree, DBSCan, WWWWW, TTTTT, XXXXX Routing Protocols
 *
 *************************************************************************/


#ifdef MIT_uAMPS

#ifndef ns_bsagent_h
#define ns_bsagent_h

#include "math.h"
#include "object.h"
#include "agent.h"
#include "app.h"
#include "trace.h"
#include "packet.h"
#include "mac.h"
#include "random.h"
#include "propagation.h"

#include <stdio.h>
#include <iostream>
#include "dbscan.h"
#include <cstdlib>
#define MINIMUM_POINTS 3   	// minimum number of cluster =3 for 100 nodes, =7 for 200 nodes
#define EPSILON (11.5)  		// radus for clustering,   secen1(3,11.5) for 100nodes, =18 for 200 nodes    (16-3 for 200x200 200n); (8.5-3 for 200n 100x100)


class BSAgent : public Agent {

public:
  BSAgent();
  ~BSAgent();
//[$self agent] sendmsg $data_size $msg $mac_dst $link_dst $dist $code
  void sendmsg(int data_size, const char* meta_data, int destination, int sendto, double dist_to_dest, int code);
  void recv(Packet*, Handler*);
//  void log(const char *msg);
  void BSsetup(void);
  void itoa(int n, char s[]);
  double find_min_dist(double*, double*, int, double*, double*, int, 
                       int*, int*);
  int command(int argc, const char*const* argv);
 int round;
  double nodesX_[201];   // node X-coordinates
  double nodesY_[201];   // node Y-coordinates
  double currentE_[201]; // current node energies
  int p_;                // desired number of clusters per round  
  int iters_;            // num of iters for the sim annealing algorithm
  int nn_;               // total number of nodes in the network
  double max_epsilon_;   // amount of perturbation of CH coeffs
  int recv_code_;        // 0 == packet from ll, 1 == BS setup return
//---------------------------added by DuyTan------------------------
  double anfa_[201]; // current node energies
int NN_;
	int clusterNode1_[201],clusterNode2_[201],clusterNode3_[201],clusterNode4_[201],clusterNode5_[201],clusterTDMA_[201], clusterNodeN_[201], nodeTT_[201]; 
	int clusterNode6_[201],clusterNode7_[201],clusterNode8_[201],clusterNode9_[201],clusterNode10_[201],clusterNode11_[201],clusterNode12_[201];
	int clusterNode13_[201],clusterNode14_[201],clusterNode15_[201],clusterNode16_[201],clusterNode17_[201],clusterNode18_[201],clusterNode19_[201],clusterNode20_[201];


	int d[201], Free[201], traceNode[201], next_node[201], hh[201], allNode_[210],clusters1[201];
	int tree1_[201], tree2_[201], tree3_[201], tree4_[201], tree5_[201], tree6_[201], tree7_[201], tree8_[201], tree9_[201], tree10_[201];
	int path1_[201], path2_[201], path3_[201], path4_[201], path5_[201], path6_[201], path7_[201], path8_[201], path9_[201], path10_[201];

	int CH1,CH2,CH3,CH4,CH5,CH6,CH7,CH8,CH9,CH10,CH11,CH12,CH13,CH14,CH15,CH16,CH17,CH18,CH19,CH20;
	int grid1[200],grid2[200],grid3[200],grid4[200],grid5[200],subCH[200];
	double nodesDist_[201][201];   // node X-coordinates
//	double nodeX[1000];   	// node X-coordinates
//  	double nodeY[1000];   	// node Y-coordinates
	MobileNode  *iNode;
//	double Ne[100],Dist[100][100];
	double iEnergy;
int k1,k2,k3,k4,k5,k6,k7,k8,k9,k10, k11,k12,k13,k14,k15,k16,k17,k18,k19,k20, g1,g2,g3,g4,g5,g6,g7,g8,g9,g10;int tg;
void 		getEnergyDist();
double 		getDist(double x1, double y1,double x2, double y2);
double 		nodeDist(u_int32_t n1, u_int32_t n2);
double 		getAvgEnergy();
double 		getAvgEnergy(int);
double 		getAvgEnergyGrid(int);
int 			find_CH(int i);
int 			nodeInArea(int node,int cl);
void 		treeFormation(int i);
int 			find_CH1(int);
double 		pktEnergy(int nbytes, double d);
int 			getNumberNeighbour(int, int);
int 			getDensity(int node, int cl);
double 		getDistanceRate(int node, int cl);
int 			getDensityAll(int node);
int 			getSimilar(int k1, int k2, int k3);
int 			CH[21];
int round_time_;
//-------------------------------for DBScan----------------------------------
void readBenchmarkData(vector<Point>& points);
void printResults(vector<Point>& points, int num_points);
//-----------------------------------------------------------------
protected:
  int packetMsg_;        // message type
  int packetSize_;       // message size

private:
  NsObject *ll;          // link layer object 
  Mac *mac;              // MAC layer object
  Trace *log_target;     // log target
};

#endif


#endif /* MIT_uAMPS */
