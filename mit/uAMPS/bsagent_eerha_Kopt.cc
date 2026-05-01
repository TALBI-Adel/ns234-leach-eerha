/*************************************************************************
 *
 *  SCI6-K-Medoids,  SCI5----DB-SCAN , WWWWW, TTTTT, XXXXX Routing Protocols
 *
 *************************************************************************/

#ifdef MIT_uAMPS

#include "bsagent.h"
#include "mobilenode.h"
static class BSAgentClass : public TclClass {
public:
  BSAgentClass() : TclClass("Agent/BSAgent") {}
  TclObject* create(int, const char*const*) {
    return (new BSAgent());
  }
} class_bs_agent;

BSAgent::BSAgent() : Agent(PT_RCA)
{
 	ll = 0;
 	round =0;
//	k1=0,k2=0,k3=0,k4=0,k5=0;int tg=-1;
//	for (int i = 0; i < nn_; i++) {clusterNode1_[i]=-1;clusterNode2_[i]=-1;clusterNode3_[i]=-1;clusterNode4_[i]=-1;clusterNode5_[i]=-1;}
  bind("packetSize_", &size_);
  bind("packetMsg_", &packetMsg_);
  bind("recv_code_", &recv_code_);
}

BSAgent::~BSAgent()
{
}

int
BSAgent::command(int argc, const char*const* argv)
{
  TclObject *obj;  
  Tcl& tcl = Tcl::instance();

  if (argc == 2) {
    if(strcmp(argv[1], "BSsetup") == 0) {
      BSAgent::BSsetup();
      return TCL_OK;
    }
  } else if (argc == 3) {
    if(strcmp(argv[1], "log-target") == 0) {
      log_target = (Trace*) TclObject::lookup(argv[2]);
      if(log_target == 0)
        return TCL_ERROR;
      return TCL_OK;
    } else if(strcmp(argv[1], "log") == 0) {
      //log(argv[2]);
      return TCL_OK;
    }
  } else if (argc == 4)  {
    if (strcasecmp(argv[1], "add-ll") == 0) {
      if( (obj = TclObject::lookup(argv[2])) == 0) {
        fprintf(stderr, "BSAgent: %s lookup of %s failed\n", argv[1],
          argv[2]);
        return TCL_ERROR;
      }
      ll = (NsObject*) obj;
      if( (obj = TclObject::lookup(argv[3])) == 0) {
        fprintf(stderr, "BSAgent: %s lookup of %s failed\n", argv[1],
          argv[2]);
        return TCL_ERROR;
      }
      mac = (Mac*) obj;
      return TCL_OK;
    }
  }
  if (strcmp(argv[1], "transfer_info") == 0) {
    if (argc == 6) {
      nn_ = atoi(argv[2]);
      p_ = atoi(argv[3]);
//p_ is num clusters
      iters_ = atoi(argv[4]);
      max_epsilon_ = atof(argv[5]);
      return TCL_OK;
    } else {
      fprintf(stderr, "BSAgent: %s needs argc == 6\n", argv[1]);
      return TCL_ERROR;
    }
  } else if (strcmp(argv[1], "append_info") == 0) {
    if (argc == 6) {
      nodesX_[atoi(argv[2])] = atof(argv[3]);
      nodesY_[atoi(argv[2])] = atof(argv[4]);
      currentE_[atoi(argv[2])] = atof(argv[5]);
      return TCL_OK;
    } else {
      fprintf(stderr, "BSAgent: %s needs argc == 6\n", argv[1]);
      return TCL_ERROR;
    }
  } 
  
 if (strcmp(argv[1], "sendmsg") == 0) {
    if (argc < 5) {
      fprintf(stderr, "BSAgent: %s needs argc >= 5\n", argv[1]);
      return TCL_ERROR;
    }
    int mac_dst;
    if (Tcl_GetInt(tcl.interp(),(char *)argv[4], &mac_dst) != TCL_OK) {
        fprintf(stderr, "BSAgent: could not convert %s to int\n", argv[4]);
       return TCL_ERROR;
    }
    if (argc == 5) {
        BSAgent::sendmsg(atoi(argv[2]), argv[3], mac_dst, -1, 10, 0);
        return (TCL_OK);
    }
    int link_dst;
    if (Tcl_GetInt(tcl.interp(),(char *)argv[5], &link_dst) != TCL_OK) {
        fprintf(stderr, "BSAgent: could not convert %s to int\n", argv[5]);
       return TCL_ERROR;
    }
    if (argc == 6) {
        BSAgent::sendmsg(atoi(argv[2]), argv[3], mac_dst, link_dst, 10, 0);
         return (TCL_OK);
    }
    double dist_to_dest;
    if (Tcl_GetDouble(tcl.interp(),(char *)argv[6], &dist_to_dest) != TCL_OK) {
        fprintf(stderr, "BSAgent: could not convert %s to double\n", argv[6]);
        return TCL_ERROR;
    }
    if (argc == 7) {
        BSAgent::sendmsg(atoi(argv[2]),argv[3],mac_dst,link_dst,dist_to_dest,0);
        return (TCL_OK);
    }
    int code;
    if (Tcl_GetInt(tcl.interp(),(char *)argv[7], &code) != TCL_OK) {
        fprintf(stderr, "BSAgent: could not convert %s to int\n", argv[7]);
         return TCL_ERROR;
    }
    if (argc == 8) {
        BSAgent::sendmsg(atoi(argv[2]), argv[3], mac_dst, link_dst, dist_to_dest, code);
        return (TCL_OK);
    } else {
        fprintf(stderr, "BSAgent: %s needs argc <= 8\n", argv[1]);
        return TCL_ERROR;
    }
  }

  return Agent::command(argc, argv);
}

/* ======================================================================
   This function is used when the base station sends a message to the
   sensor nodes.  The appropriate packet header information is set and
   the packet is passed to the link-layer.
   ====================================================================== */
void BSAgent::sendmsg(int data_size, const char* meta_data, int mac_dst, 
                      int link_dst, double dist_to_dest, int code) 
{

  Packet *p = allocpkt();
  hdr_cmn *hdr = HDR_CMN(p);
  hdr->size() = data_size;

  hdr_rca *rca_hdr = HDR_RCA(p);
  rca_hdr->msg_type() = packetMsg_;
  rca_hdr->set_meta(meta_data);
  rca_hdr->rca_mac_dst() = mac_dst;
  rca_hdr->rca_link_dst() = link_dst;
  rca_hdr->rca_src() = mac->addr();
  rca_hdr->get_dist() = dist_to_dest;
  rca_hdr->get_code() = code;

  hdr_mac* mh = HDR_MAC(p);
  mh->set(MF_DATA, mac->addr(), mac_dst);

  /*
  printf("Sending: Type=%d data_size=%d\n\tMeta=%s\n\tSource=%d\n\t
          Target=%d\n ",rca_hdr->msg_type(), hdr->size(), rca_hdr->meta(),
          rca_hdr->rca_src(),rca_hdr-> rca_mac_dst());
  fflush(stdout);
  Packet::PrintRcHeader(p,"BSAgent");
  */

  Scheduler::instance().schedule(ll, p, 0); 
  
  return;
}

/* ======================================================================
   This function is called when the base station receives a packet from
   the link-layer that must be passed up to the application. 
   ====================================================================== */
void BSAgent::recv(Packet* p, Handler*)
{
  hdr_cmn *hdr = HDR_CMN(p);
  hdr_rca *rca_hdr = HDR_RCA(p);

  packetMsg_ = rca_hdr->msg_type();

  /*
  printf("Receiving: Link_dst = %d, Type=%d data_size=%d\n\tMeta = %s, 
          source = %d\n",rca_hdr->rca_link_dst(),rca_hdr->msg_type(), 
          hdr->size(), rca_hdr->meta(),rca_hdr->rca_src());
  fflush(stdout);
  */

  /*
   * Recv_code: 0 == packet from ll, 1 == BS setup return.
   */
  recv_code_ = 0;
  if (app_)
    app_->recv(rca_hdr->rca_link_dst(), hdr->size(), rca_hdr->meta(),
               rca_hdr->rca_src());

  Packet::free(p);
}

/*void BSAgent::log(const char *msg)
{
  if (!log_target) return;
  Scheduler& s = Scheduler::instance();
  sprintf(log_target->buffer(), "C %.5f %s", s.clock(), msg);
  log_target->dump();
}*/

/* ======================================================================
   The TCL application calls this function to find clusters for the 
   centralized algorithm.  The base station runs a simulated annealing 
   algorithm to determine the set of nodes that minimize the sum of
   squared distances between the non-cluster-head nodes and the
   cluster-head nodes.  Only nodes with energy above the mean 
   are eligible to become cluster-heads. 
   ====================================================================== */
void BSAgent::BSsetup(void)
{
  int randnode, last_iter = 0;
  double ck, cost, min_cost;    // parameters for the sim ann alg
  double *prob;                 // sim ann probs for iteration k
  double *ch_X, *ch_Y;          // current CH node coordinates
  double *new_X, *new_Y;        // randomly perturbed (X,Y) corrds
  double *new_ch_X, *new_ch_Y;  // possible new CH node coordinates
  int *eligible, *all_nodes;    // nodes that can be CH for current round
  int *clusters;                // cluster numbers 
  int *cluster_index;           // node number of CH for each node
  int *ch_index;                // CH node number 
  int *new_ch_index;            // possible new CH node number 

//int *tree1_, *tree2_, *tree3_, *tree4_,*tree5_,*d,*Free,*Trace,*next_node,*hh;int *allNode_;

//tree1_=new int[101];tree2_=new int[101];tree3_=new int[101];tree4_=new int[101];tree5_=new int[101];
//d=new int[101];Free=new int[101];Trace=new int[101];next_node=new int[101]; hh=new int[101];allNode_=new int[110];

  prob = new double[iters_]; 
  ch_X = new double[p_];
  ch_Y = new double[p_];
  new_ch_X = new double[p_];
  new_ch_Y = new double[p_];
  new_X = new double[p_];
  new_Y = new double[p_];




  eligible = new int[nn_];
  all_nodes = new int[nn_];
  cluster_index = new int[nn_];
  clusters = new int[nn_];
  ch_index = new int[p_];
  new_ch_index = new int[p_];

  /* 
   * Compute the average energy per node.  Only nodes with energy above
   * the average are eligible to be cluster-head nodes during this round. 
   */
  double avg_energy=0; 
  for (int i = 0; i < nn_; i++)
    avg_energy += currentE_[i];
  avg_energy /= nn_;

  for (int i = 0; i < nn_; i++) {
    all_nodes[i] = 1;
    if (currentE_[i] < avg_energy) 
      eligible[i] = 0;
    else
      eligible[i] = 1;
  }
//--------------------------Added by DuyTan---------------------------------
int tk[20], checkCB[20];
int k=5, Mn=17; if(nn_>111){k=8;}
double anfa1[201];
int N=0, clusterID[201], clusterIDOK[201], density[201];
	for (int i = 0; i < nn_; i++) {clusterNode1_[i]=-1;clusterNode2_[i]=-1;clusterNode3_[i]=-1;clusterNode4_[i]=-1;clusterNode5_[i]=-1;    nodeTT_[i]=i; density[i]=0;
		clusterNode6_[i]=-1;clusterNode7_[i]=-1;clusterNode8_[i]=-1;clusterNode9_[i]=-1;clusterNode10_[i]=-1;clusterNodeN_[i]=-1; clusterID[i]=-1;clusterIDOK[i]=-1;
		clusterNode11_[i]=-1;clusterNode12_[i]=-1;clusterNode13_[i]=-1;clusterNode14_[i]=-1;clusterNode15_[i]=-1;clusterNode16_[i]=-1;
		clusterNode17_[i]=-1;clusterNode18_[i]=-1;clusterNode19_[i]=-1;clusterNode20_[i]=-1; anfa1[i]=0.0;
		 if (currentE_[i]>0){N++;}
	}
int nk=(int) (N/k);
printf("------------------So nut con song cho moi cum N=%d, k=%d, nk =%d,  ",N,k, nk);
//------------------------------------------------------------------
//Get distance for all node
		//Get the position of BS
double bx=0.0,by=0.0,dBS=0.0;
//printf("\n---Da chay den day-------------------------------nn_=%d-----",nn_);
				iNode = (MobileNode *) (Node::get_node_by_address(nn_));
				iNode->update_position();		
				bx = iNode->X();
				by = iNode->Y();
//printf("\n---Da chay den day------------------------------------BS(%.2f,%.2f)",bx,by);
for (int i=0; i<nn_; i++) {for (int j=0; j<nn_; j++) {nodesDist_[i][j]=0.0;nodesDist_[i][j]=getDist(nodesX_[i],nodesY_[i],nodesX_[j],nodesY_[j]);}}
for (int i=0; i<nn_; i++) {dBS=getDist(nodesX_[i],nodesY_[i],bx, by); nodesDist_[i][nn_]=dBS;nodesDist_[nn_][i]=dBS; 
	 if (currentE_[i]>0){density[i]= getDensityAll(i);}
}

//Display Dist -->OK
//for (int i=0; i<nn_; i++) { printf("%d:\n",i);  for (int j=0; j<nn_; j++) printf("%.1f\t",nodesDist_[i][j]);}
int  aa=1;
int M1=-1,M2=-1,M3=-1,M4=-1,M5=-1,M6=-1,M7=-1,M8=-1,M9=-1,M10=-1,M11=-1,M12=-1,M13=-1,M14=-1,M15=-1,M16=-1,M17=-1,M18=-1,M19=-1,M20=-1, Mmin=-1;
double totalDistmink[201], totalDistmin=9999999.9, totalDist, mindn=19999; totalDist=0; 
double dn[21]; 
round++;
//Get density of all node 
//printf("Before sort i, density, nodeTT_[i]\n"); for (int i=0; i<nn_; i++) {printf("[%d, %d, %d]",i, nodeTT_[i],density[i]); }

int O,vt, minO, dth=0,tgO=0, kk=1; 
//Sort for finding density of clusters
	for (int i = 0; i < nn_-1; i++) {O=density[i]; minO=density[i];vt=i; totalDistmink[i]=0;
	for (int j = i+1; j < nn_; j++) {
		if (density[j]>minO){minO=density[j]; vt=j;}		
	}
		dth=density[vt];  
		if (vt != i) {tgO=density[i];density[i]=density[vt];density[vt]=tgO;  tg=nodeTT_[i];nodeTT_[i]=nodeTT_[vt];nodeTT_[vt]=tg;}
	}
printf("\nAfter sort i, density, nodeTT_[i]\n"); for (int i=0; i<nn_; i++) {printf("[i=%d, Node=%d, density=%d]\n",i, nodeTT_[i],density[i]); }
for (k=1;k<=Mn;k++){
//***Step 0 Inititalation some variables
for (int i = 0; i <= 20; i++) {dn[i]=0.0;tk[i]=0;  }  
CH1=-1;CH2=-1;CH3=-1;CH4=-1;CH5=-1;CH6=-1;CH7=-1;CH8=-1;CH9=-1;CH10=-1;CH11=-1;CH12=-1;CH13=-1;CH14=-1;CH15=-1;CH16=-1;CH17=-1;CH18=-1;CH19=-1;CH20=-1; 
aa=0; vt=0;totalDistmin=9999999.9; 
for (int i = 0; i < nn_; i++) {clusterID[i]=-1; }
M1=-1;M2=-1;M3=-1;M4=-1;M5=-1;M6=-1;M7=-1;M8=-1;M9=-1;M10=-1;M11=-1;M12=-1;M13=-1;M14=-1;M15=-1;M16=-1;M17=-1;M18=-1;M19=-1;M20=-1;
k1=0,k2=0,k3=0,k4=0,k5=0,k6=0,k7=0,k8=0,k9=0,k10=0;k11=0;k12=0;k13=0;k14=0;k15=0;k16=0;k17=0;k18=0;k19=0;k20=0;
	for (int i = 0; i < nn_; i++) {clusterNode1_[i]=-1;clusterNode2_[i]=-1;clusterNode3_[i]=-1;clusterNode4_[i]=-1;clusterNode5_[i]=-1; clusterNode6_[i]=-1;clusterNode7_[i]=-1;clusterNode8_[i]=-1; clusterNode9_[i]=-1;clusterNode10_[i]=-1;clusterNode11_[i]=-1;clusterNode12_[i]=-1;clusterNode13_[i]=-1;clusterNode14_[i]=-1;clusterNode15_[i]=-1;clusterNode16_[i]=-1;clusterNode17_[i]=-1;clusterNode18_[i]=-1;clusterNode19_[i]=-1;clusterNode20_[i]=-1;
	}
if (N>=2*k+2){while (true){
printf("\n Begin with while ...---------------------------------------------------------------------------------------------");
//**Step 1: Choose random k node for k-medoids
	vt=1;    
	if (k==1){
	    M1= nodeTT_[vt];
	}//end if of k=1
	if (k==2){
	    M1= nodeTT_[vt];
	   do { vt++;if (vt>99){vt=vt-42;}
		M2= nodeTT_[vt];
	    } while (nodesDist_[M1][M2]<= 50);	
	}//end if of k=2
	if (k==3){
	    M1= nodeTT_[vt];
	   do { vt++;if (vt>99){vt=vt-42;}
		M2= nodeTT_[vt];
	    } while (nodesDist_[M1][M2]<= 30);
	    do {vt++;if (vt>99){vt=vt-42;}
		M3= nodeTT_[vt];
	    } while (nodesDist_[M3][M1]<= 30|| nodesDist_[M3][M2]<= 30);
	}//end if of k=3
	if (k==4){
	    M1= nodeTT_[vt];
	   do { vt++;if (vt>99){vt=vt-42;}
		M2= nodeTT_[vt];
	    } while (nodesDist_[M1][M2]<= 28);
	    do {vt++;if (vt>99){vt=vt-42;}
		M3= nodeTT_[vt];
	    } while (nodesDist_[M3][M1]<= 28|| nodesDist_[M3][M2]<= 28);
	    do {vt++; if (vt>99){vt=vt-42;}
	       M4 =nodeTT_[vt];
	    } while (nodesDist_[M4][M1]<= 28|| nodesDist_[M4][M2]<= 28|| nodesDist_[M4][M3]<= 28);
	}//end if of k=4
	if (k==5){
	    M1= nodeTT_[vt];
	   do { vt++;if (vt>99){vt=vt-42;}
		M2= nodeTT_[vt];
	    } while (nodesDist_[M1][M2]<= 25);
	    do {vt++;if (vt>99){vt=vt-42;}
		M3= nodeTT_[vt];
	    } while (nodesDist_[M3][M1]<= 25|| nodesDist_[M3][M2]<= 25);

	    do {vt++; if (vt>99){vt=vt-42;}
	       M4 =nodeTT_[vt];
	    } while (nodesDist_[M4][M1]<= 25|| nodesDist_[M4][M2]<= 25|| nodesDist_[M4][M3]<= 25);

	    do {vt++; if (vt>99){vt=vt-42;}
		M5= nodeTT_[vt];
	    } while (nodesDist_[M5][M1]<= 25|| nodesDist_[M5][M2]<= 25 || nodesDist_[M5][M3]<= 25|| nodesDist_[M5][M4]<= 25);
	}//end if of k=5
	if (k==6){
	    M1= nodeTT_[vt];
	   do { vt++;if (vt>99){vt=vt-42;}
		M2= nodeTT_[vt];
	    } while (nodesDist_[M1][M2]<= 22);
	    do {vt++;if (vt>99){vt=vt-42;}
		M3= nodeTT_[vt];
	    } while (nodesDist_[M3][M1]<= 22|| nodesDist_[M3][M2]<= 22);

	    do {vt++; if (vt>99){vt=vt-42;}
	       M4 =nodeTT_[vt];
	    } while (nodesDist_[M4][M1]<= 22|| nodesDist_[M4][M2]<= 22|| nodesDist_[M4][M3]<= 22);

	    do {vt++; if (vt>99){vt=vt-42;}
		M5= nodeTT_[vt];
	    } while (nodesDist_[M5][M1]<= 22|| nodesDist_[M5][M2]<= 22 || nodesDist_[M5][M3]<= 22|| nodesDist_[M5][M4]<= 22);
	    do {vt++; if (vt>99){vt=vt-42;}
		M6= nodeTT_[vt];
	    } while (nodesDist_[M6][M1]<= 22|| nodesDist_[M6][M2]<= 22 || nodesDist_[M6][M3]<= 22 || nodesDist_[M6][M4]<= 22 || nodesDist_[M6][M5]<= 22);
	}//end if of k=6
	if (k==7){
	    M1= nodeTT_[vt];
	   do { vt++;if (vt>99){vt=vt-42;}
		M2= nodeTT_[vt];
	    } while (nodesDist_[M1][M2]<= 20);
	    do {vt++;if (vt>99){vt=vt-42;}
		M3= nodeTT_[vt];
	    } while (nodesDist_[M3][M1]<= 20|| nodesDist_[M3][M2]<= 20);
	    do {vt++; if (vt>99){vt=vt-42;}
	       M4 =nodeTT_[vt];
	    } while (nodesDist_[M4][M1]<= 20|| nodesDist_[M4][M2]<= 20|| nodesDist_[M4][M3]<= 20);
	    do {vt++; if (vt>99){vt=vt-42;}
		M5= nodeTT_[vt];
	    } while (nodesDist_[M5][M1]<= 20|| nodesDist_[M5][M2]<= 20 || nodesDist_[M5][M3]<= 20|| nodesDist_[M5][M4]<= 20);
	    do {vt++; if (vt>99){vt=vt-42;}
		M6= nodeTT_[vt];
	    } while (nodesDist_[M6][M1]<= 20|| nodesDist_[M6][M2]<= 20 || nodesDist_[M6][M3]<= 20 || nodesDist_[M6][M4]<= 20 || nodesDist_[M6][M5]<= 20);
	    do {vt++; if (vt>99){vt=vt-42;}
		M7= nodeTT_[vt];
	    } while (nodesDist_[M7][M1]<= 20|| nodesDist_[M7][M2]<= 20 || nodesDist_[M7][M3]<= 20 || nodesDist_[M7][M4]<= 20 || nodesDist_[M7][M5]<= 20|| nodesDist_[M7][M6]<= 20);
	}//end if of k=7
	//------------------for k-8 clusters-------------------------------------------------------------
	if (k==8){M1= nodeTT_[vt]; if (N>50) {dth=38;} else {dth=5;}
	   do { vt++;if (vt>99){vt=vt-72;}
		M2= nodeTT_[vt];
	    } while (nodesDist_[M1][M2]<= dth);
	    do {vt++;if (vt>99){vt=vt-72;}
		M3= nodeTT_[vt];
	    } while (nodesDist_[M3][M1]<= dth && nodesDist_[M3][M2]<= dth);
	    do {vt++; if (vt>99){vt=vt-72;}
	       M4 =nodeTT_[vt];
	    } while (nodesDist_[M4][M1]<= dth && nodesDist_[M4][M2]<= dth && nodesDist_[M4][M3]<= dth);
	    do {vt++; if (vt>99){vt=vt-72;}
		M5= nodeTT_[vt];
	    } while (nodesDist_[M5][M1]<= dth && nodesDist_[M5][M2]<= dth && nodesDist_[M5][M3]<= dth && nodesDist_[M5][M4]<= dth);
	    do {vt++; if (vt>99){vt=vt-72;}
		M6= nodeTT_[vt];
	    } while (nodesDist_[M6][M1]<= dth && nodesDist_[M6][M2]<= dth && nodesDist_[M6][M3]<= dth && nodesDist_[M6][M4]<= dth && nodesDist_[M6][M5]<= dth);
	    do {vt++; if (vt>99){vt=vt-72;}
		M7= nodeTT_[vt];
	    } while (nodesDist_[M7][M1]<= dth && nodesDist_[M7][M2]<= dth && nodesDist_[M7][M3]<= dth && nodesDist_[M7][M4]<= dth && nodesDist_[M7][M5]<= dth&& nodesDist_[M7][M6]<= dth);
	    do {vt++; if (vt>99){vt=vt-72;}
		M8= nodeTT_[vt];
	    } while (nodesDist_[M8][M1]<= dth&& nodesDist_[M8][M2]<= dth && nodesDist_[M8][M3]<= dth && nodesDist_[M8][M4]<= dth && nodesDist_[M8][M5]<= dth && nodesDist_[M8][M6]<= dth&& nodesDist_[M8][M7]<= dth);
	}//end if of k=8---------------------------------------------------------

	if (k==9){
	    M1= nodeTT_[vt];
	   do { vt++;if (vt>99){vt=vt-42;}
		M2= nodeTT_[vt];
	    } while (nodesDist_[M1][M2]<= 15);
	    do {vt++;if (vt>99){vt=vt-42;}
		M3= nodeTT_[vt];
	    } while (nodesDist_[M3][M1]<= 15|| nodesDist_[M3][M2]<= 15);
	    do {vt++; if (vt>99){vt=vt-42;}
	       M4 =nodeTT_[vt];
	    } while (nodesDist_[M4][M1]<= 15|| nodesDist_[M4][M2]<= 15|| nodesDist_[M4][M3]<= 15);
	    do {vt++; if (vt>99){vt=vt-42;}
		M5= nodeTT_[vt];
	    } while (nodesDist_[M5][M1]<= 15|| nodesDist_[M5][M2]<= 15 || nodesDist_[M5][M3]<= 15|| nodesDist_[M5][M4]<= 15);
	    do {vt++; if (vt>99){vt=vt-42;}
		M6= nodeTT_[vt];
	    } while (nodesDist_[M6][M1]<= 15|| nodesDist_[M6][M2]<= 15 || nodesDist_[M6][M3]<= 15 || nodesDist_[M6][M4]<= 15 || nodesDist_[M6][M5]<= 15);
	    do {vt++; if (vt>99){vt=vt-42;}
		M7= nodeTT_[vt];
	    } while (nodesDist_[M7][M1]<= 15|| nodesDist_[M7][M2]<= 15 || nodesDist_[M7][M3]<= 15 || nodesDist_[M7][M4]<= 15 || nodesDist_[M7][M5]<= 15|| nodesDist_[M7][M6]<= 15);
	    do {vt++; if (vt>99){vt=vt-42;}
		M8= nodeTT_[vt];
	    } while (nodesDist_[M8][M1]<= 15|| nodesDist_[M8][M2]<= 15 || nodesDist_[M8][M3]<= 15 || nodesDist_[M8][M4]<= 15 || nodesDist_[M8][M5]<= 15 || nodesDist_[M8][M6]<= 15|| nodesDist_[M8][M7]<= 15);
	    do {vt++; if (vt>99){vt=vt-42;}
		M9= nodeTT_[vt];
	    } while (nodesDist_[M9][M1]<= 15|| nodesDist_[M9][M2]<= 15 || nodesDist_[M9][M3]<= 15 || nodesDist_[M9][M4]<= 15 || nodesDist_[M9][M5]<= 15 || nodesDist_[M9][M6]<= 15|| nodesDist_[M9][M7]<= 15|| nodesDist_[M9][M8]<= 15);
	}//end if of k=9
	if (k==10){
	    M1= nodeTT_[vt];
	   do { vt++;if (vt>99){vt=vt-42;}
		M2= nodeTT_[vt];
	    } while (nodesDist_[M1][M2]<= 12);
	    do {vt++;if (vt>99){vt=vt-42;}
		M3= nodeTT_[vt];
	    } while (nodesDist_[M3][M1]<= 12|| nodesDist_[M3][M2]<= 12);
	    do {vt++; if (vt>99){vt=vt-42;}
	       M4 =nodeTT_[vt];
	    } while (nodesDist_[M4][M1]<= 12|| nodesDist_[M4][M2]<= 12|| nodesDist_[M4][M3]<= 12);
	    do {vt++; if (vt>99){vt=vt-42;}
		M5= nodeTT_[vt];
	    } while (nodesDist_[M5][M1]<= 12|| nodesDist_[M5][M2]<= 12 || nodesDist_[M5][M3]<= 12|| nodesDist_[M5][M4]<= 12);
	    do {vt++; if (vt>99){vt=vt-42;}
		M6= nodeTT_[vt];
	    } while (nodesDist_[M6][M1]<= 12|| nodesDist_[M6][M2]<= 12 || nodesDist_[M6][M3]<= 12 || nodesDist_[M6][M4]<= 12 || nodesDist_[M6][M5]<= 12);
	    do {vt++; if (vt>99){vt=vt-42;}
		M7= nodeTT_[vt];
	    } while (nodesDist_[M7][M1]<= 12|| nodesDist_[M7][M2]<= 12 || nodesDist_[M7][M3]<= 12 || nodesDist_[M7][M4]<= 12 || nodesDist_[M7][M5]<= 12|| nodesDist_[M7][M6]<= 12);
	    do {vt++; if (vt>99){vt=vt-42;}
		M8= nodeTT_[vt];
	    } while (nodesDist_[M8][M1]<= 12|| nodesDist_[M8][M2]<= 12 || nodesDist_[M8][M3]<= 12 || nodesDist_[M8][M4]<= 12 || nodesDist_[M8][M5]<= 12 || nodesDist_[M8][M6]<= 12|| nodesDist_[M8][M7]<= 12);
	    do {vt++; if (vt>99){vt=vt-42;}
		M9= nodeTT_[vt];
	    } while (nodesDist_[M9][M1]<= 12|| nodesDist_[M9][M2]<= 12 || nodesDist_[M9][M3]<= 12 || nodesDist_[M9][M4]<= 12 || nodesDist_[M9][M5]<= 12 || nodesDist_[M9][M6]<= 12|| nodesDist_[M9][M7]<= 12|| nodesDist_[M9][M8]<= 12);
	    do {vt++; if (vt>99){vt=vt-42;}
		M10= nodeTT_[vt];
	    } while (nodesDist_[M10][M1]<= 12|| nodesDist_[M10][M2]<= 12 || nodesDist_[M10][M3]<= 12 || nodesDist_[M10][M4]<= 12 || nodesDist_[M10][M5]<= 12 || nodesDist_[M10][M6]<= 12|| nodesDist_[M10][M7]<= 12|| nodesDist_[M10][M8]<= 12|| nodesDist_[M10][M9]<= 12);
	}//end if of k=10
	if (k==11){
	    M1= nodeTT_[vt];
	   do { vt++;if (vt>99){vt=vt-42;}
		M2= nodeTT_[vt];
	    } while (nodesDist_[M1][M2]<= 10);
	    do {vt++;if (vt>99){vt=vt-42;}
		M3= nodeTT_[vt];
	    } while (nodesDist_[M3][M1]<= 10|| nodesDist_[M3][M2]<= 10);
	    do {vt++; if (vt>99){vt=vt-42;}
	       M4 =nodeTT_[vt];
	    } while (nodesDist_[M4][M1]<= 10|| nodesDist_[M4][M2]<= 10|| nodesDist_[M4][M3]<= 10);
	    do {vt++; if (vt>99){vt=vt-42;}
		M5= nodeTT_[vt];
	    } while (nodesDist_[M5][M1]<= 10|| nodesDist_[M5][M2]<= 10 || nodesDist_[M5][M3]<= 10|| nodesDist_[M5][M4]<= 10);
	    do {vt++; if (vt>99){vt=vt-42;}
		M6= nodeTT_[vt];
	    } while (nodesDist_[M6][M1]<= 10|| nodesDist_[M6][M2]<= 10 || nodesDist_[M6][M3]<= 10 || nodesDist_[M6][M4]<= 10 || nodesDist_[M6][M5]<= 10);
	    do {vt++; if (vt>99){vt=vt-42;}
		M7= nodeTT_[vt];
	    } while (nodesDist_[M7][M1]<= 10|| nodesDist_[M7][M2]<= 10 || nodesDist_[M7][M3]<= 10 || nodesDist_[M7][M4]<= 10 || nodesDist_[M7][M5]<= 10|| nodesDist_[M7][M6]<= 10);
	    do {vt++; if (vt>99){vt=vt-42;}
		M8= nodeTT_[vt];
	    } while (nodesDist_[M8][M1]<= 10|| nodesDist_[M8][M2]<= 10 || nodesDist_[M8][M3]<= 10 || nodesDist_[M8][M4]<= 10 || nodesDist_[M8][M5]<= 10 || nodesDist_[M8][M6]<= 10|| nodesDist_[M8][M7]<= 10);
	    do {vt++; if (vt>99){vt=vt-42;}
		M9= nodeTT_[vt];
	    } while (nodesDist_[M9][M1]<= 10|| nodesDist_[M9][M2]<= 10 || nodesDist_[M9][M3]<= 10 || nodesDist_[M9][M4]<= 10 || nodesDist_[M9][M5]<= 10 || nodesDist_[M9][M6]<= 10|| nodesDist_[M9][M7]<= 10|| nodesDist_[M9][M8]<= 10);
	    do {vt++; if (vt>99){vt=vt-42;}
		M10= nodeTT_[vt];
	    } while (nodesDist_[M10][M1]<= 10|| nodesDist_[M10][M2]<= 10 || nodesDist_[M10][M3]<= 10 || nodesDist_[M10][M4]<= 10 || nodesDist_[M10][M5]<= 10 || nodesDist_[M10][M6]<= 10|| nodesDist_[M10][M7]<= 10|| nodesDist_[M10][M8]<= 10|| nodesDist_[M10][M9]<= 10);

	    do {vt++; if (vt>99){vt=vt-42;}
		M11= nodeTT_[vt];
	    } while (nodesDist_[M11][M1]<= 10|| nodesDist_[M11][M2]<= 10 || nodesDist_[M11][M3]<= 10 || nodesDist_[M11][M4]<= 10 || nodesDist_[M11][M5]<= 10 || nodesDist_[M11][M6]<= 10|| nodesDist_[M11][M7]<= 10|| nodesDist_[M11][M8]<= 10|| nodesDist_[M11][M9]<= 10|| nodesDist_[M11][M10]<= 10);
	}//end if of k=11
	if (k==12){
	    M1= nodeTT_[vt];
	   do { vt++;if (vt>99){vt=vt-42;}
		M2= nodeTT_[vt];
	    } while (nodesDist_[M1][M2]<= 8);
	    do {vt++;if (vt>99){vt=vt-42;}
		M3= nodeTT_[vt];
	    } while (nodesDist_[M3][M1]<= 8|| nodesDist_[M3][M2]<= 8);
	    do {vt++; if (vt>99){vt=vt-42;}
	       M4 =nodeTT_[vt];
	    } while (nodesDist_[M4][M1]<= 8|| nodesDist_[M4][M2]<= 8|| nodesDist_[M4][M3]<= 8);
	    do {vt++; if (vt>99){vt=vt-42;}
		M5= nodeTT_[vt];
	    } while (nodesDist_[M5][M1]<= 8|| nodesDist_[M5][M2]<= 8 || nodesDist_[M5][M3]<= 8|| nodesDist_[M5][M4]<= 8);
	    do {vt++; if (vt>99){vt=vt-42;}
		M6= nodeTT_[vt];
	    } while (nodesDist_[M6][M1]<= 8|| nodesDist_[M6][M2]<= 8 || nodesDist_[M6][M3]<= 8 || nodesDist_[M6][M4]<= 8 || nodesDist_[M6][M5]<= 8);
	    do {vt++; if (vt>99){vt=vt-42;}
		M7= nodeTT_[vt];
	    } while (nodesDist_[M7][M1]<= 8|| nodesDist_[M7][M2]<= 8 || nodesDist_[M7][M3]<= 8 || nodesDist_[M7][M4]<= 8 || nodesDist_[M7][M5]<= 8|| nodesDist_[M7][M6]<= 8);
	    do {vt++; if (vt>99){vt=vt-42;}
		M8= nodeTT_[vt];
	    } while (nodesDist_[M8][M1]<= 8|| nodesDist_[M8][M2]<= 8 || nodesDist_[M8][M3]<= 8 || nodesDist_[M8][M4]<= 8 || nodesDist_[M8][M5]<= 8 || nodesDist_[M8][M6]<= 8|| nodesDist_[M8][M7]<= 8);
	    do {vt++; if (vt>99){vt=vt-42;}
		M9= nodeTT_[vt];
	    } while (nodesDist_[M9][M1]<= 8|| nodesDist_[M9][M2]<= 8 || nodesDist_[M9][M3]<= 8 || nodesDist_[M9][M4]<= 8 || nodesDist_[M9][M5]<= 8 || nodesDist_[M9][M6]<= 8|| nodesDist_[M9][M7]<= 8|| nodesDist_[M9][M8]<= 8);
	    do {vt++; if (vt>99){vt=vt-42;}
		M10= nodeTT_[vt];
	    } while (nodesDist_[M10][M1]<= 8|| nodesDist_[M10][M2]<= 8 || nodesDist_[M10][M3]<= 8 || nodesDist_[M10][M4]<= 8 || nodesDist_[M10][M5]<= 8 || nodesDist_[M10][M6]<= 8|| nodesDist_[M10][M7]<= 8|| nodesDist_[M10][M8]<= 8|| nodesDist_[M10][M9]<= 8);

	    do {vt++; if (vt>99){vt=vt-42;}
		M11= nodeTT_[vt];
	    } while (nodesDist_[M11][M1]<= 8|| nodesDist_[M11][M2]<= 8 || nodesDist_[M11][M3]<= 8 || nodesDist_[M11][M4]<= 8 || nodesDist_[M11][M5]<= 8 || nodesDist_[M11][M6]<= 8|| nodesDist_[M11][M7]<= 8|| nodesDist_[M11][M8]<= 8|| nodesDist_[M11][M9]<= 8|| nodesDist_[M11][M10]<= 8);
	    do {vt++; if (vt>99){vt=vt-42;}
		M12= nodeTT_[vt];
	    } while (nodesDist_[M12][M1]<= 8|| nodesDist_[M12][M2]<= 8 || nodesDist_[M12][M3]<= 8 || nodesDist_[M12][M4]<= 8 || nodesDist_[M12][M5]<= 8 || nodesDist_[M12][M6]<= 8|| nodesDist_[M12][M7]<= 8|| nodesDist_[M12][M8]<= 8|| nodesDist_[M12][M9]<= 8|| nodesDist_[M12][M10]<= 8|| nodesDist_[M12][M11]<= 8);
	}//end if of k=12
	if (k==13){
	    M1= nodeTT_[vt];
	   do { vt++;if (vt>99){vt=vt-42;}
		M2= nodeTT_[vt];
	    } while (nodesDist_[M1][M2]<= 7);
	    do {vt++;if (vt>99){vt=vt-42;}
		M3= nodeTT_[vt];
	    } while (nodesDist_[M3][M1]<= 7|| nodesDist_[M3][M2]<= 7);
	    do {vt++; if (vt>99){vt=vt-42;}
	       M4 =nodeTT_[vt];
	    } while (nodesDist_[M4][M1]<= 7|| nodesDist_[M4][M2]<= 7|| nodesDist_[M4][M3]<= 7);
	    do {vt++; if (vt>99){vt=vt-42;}
		M5= nodeTT_[vt];
	    } while (nodesDist_[M5][M1]<= 7|| nodesDist_[M5][M2]<= 7 || nodesDist_[M5][M3]<= 7|| nodesDist_[M5][M4]<= 7);
	    do {vt++; if (vt>99){vt=vt-42;}
		M6= nodeTT_[vt];
	    } while (nodesDist_[M6][M1]<= 7|| nodesDist_[M6][M2]<= 7 || nodesDist_[M6][M3]<= 7 || nodesDist_[M6][M4]<= 7 || nodesDist_[M6][M5]<= 7);
	    do {vt++; if (vt>99){vt=vt-42;}
		M7= nodeTT_[vt];
	    } while (nodesDist_[M7][M1]<= 7|| nodesDist_[M7][M2]<= 7 || nodesDist_[M7][M3]<= 7 || nodesDist_[M7][M4]<= 7 || nodesDist_[M7][M5]<= 7|| nodesDist_[M7][M6]<= 7);
	    do {vt++; if (vt>99){vt=vt-42;}
		M8= nodeTT_[vt];
	    } while (nodesDist_[M8][M1]<= 7|| nodesDist_[M8][M2]<= 7 || nodesDist_[M8][M3]<= 7 || nodesDist_[M8][M4]<= 7 || nodesDist_[M8][M5]<= 7 || nodesDist_[M8][M6]<= 7|| nodesDist_[M8][M7]<= 7);
	    do {vt++; if (vt>99){vt=vt-42;}
		M9= nodeTT_[vt];
	    } while (nodesDist_[M9][M1]<= 7|| nodesDist_[M9][M2]<= 7 || nodesDist_[M9][M3]<= 7 || nodesDist_[M9][M4]<= 7 || nodesDist_[M9][M5]<= 7 || nodesDist_[M9][M6]<= 7|| nodesDist_[M9][M7]<= 7|| nodesDist_[M9][M8]<= 7);
	    do {vt++; if (vt>99){vt=vt-42;}
		M10= nodeTT_[vt];
	    } while (nodesDist_[M10][M1]<= 7|| nodesDist_[M10][M2]<= 7 || nodesDist_[M10][M3]<= 7 || nodesDist_[M10][M4]<= 7 || nodesDist_[M10][M5]<= 7 || nodesDist_[M10][M6]<= 7|| nodesDist_[M10][M7]<= 7|| nodesDist_[M10][M8]<= 7|| nodesDist_[M10][M9]<= 7);

	    do {vt++; if (vt>99){vt=vt-42;}
		M11= nodeTT_[vt];
	    } while (nodesDist_[M11][M1]<= 7|| nodesDist_[M11][M2]<= 7 || nodesDist_[M11][M3]<= 7 || nodesDist_[M11][M4]<= 7 || nodesDist_[M11][M5]<= 7 || nodesDist_[M11][M6]<= 7|| nodesDist_[M11][M7]<= 7|| nodesDist_[M11][M8]<= 7|| nodesDist_[M11][M9]<= 7|| nodesDist_[M11][M10]<= 7);
	    do {vt++; if (vt>99){vt=vt-42;}
		M12= nodeTT_[vt];
	    } while (nodesDist_[M12][M1]<= 7|| nodesDist_[M12][M2]<= 7 || nodesDist_[M12][M3]<= 7 || nodesDist_[M12][M4]<= 7 || nodesDist_[M12][M5]<= 7 || nodesDist_[M12][M6]<= 7|| nodesDist_[M12][M7]<= 7|| nodesDist_[M12][M8]<= 7|| nodesDist_[M12][M9]<= 7|| nodesDist_[M12][M10]<= 7|| nodesDist_[M12][M11]<= 7);
	    do {vt++; if (vt>99){vt=vt-42;}
		M13= nodeTT_[vt];
	    } while (nodesDist_[M13][M1]<= 7|| nodesDist_[M13][M2]<= 7 || nodesDist_[M13][M3]<= 7 || nodesDist_[M13][M4]<= 7 || nodesDist_[M13][M5]<= 7 || nodesDist_[M13][M6]<= 7|| nodesDist_[M13][M7]<= 7|| nodesDist_[M13][M8]<= 7|| nodesDist_[M13][M9]<= 7|| nodesDist_[M13][M10]<= 7|| nodesDist_[M13][M11]<= 7|| nodesDist_[M13][M12]<= 7);
	}//end if of k=13
	if (k==14){
	    M1= nodeTT_[vt];
	   do { vt++;if (vt>99){vt=vt-42;}
		M2= nodeTT_[vt];
	    } while (nodesDist_[M1][M2]<= 5);
	    do {vt++;if (vt>99){vt=vt-42;}
		M3= nodeTT_[vt];
	    } while (nodesDist_[M3][M1]<= 5|| nodesDist_[M3][M2]<= 5);
	    do {vt++; if (vt>99){vt=vt-42;}
	       M4 =nodeTT_[vt];
	    } while (nodesDist_[M4][M1]<= 5|| nodesDist_[M4][M2]<= 5|| nodesDist_[M4][M3]<= 5);
	    do {vt++; if (vt>99){vt=vt-42;}
		M5= nodeTT_[vt];
	    } while (nodesDist_[M5][M1]<= 5|| nodesDist_[M5][M2]<= 5 || nodesDist_[M5][M3]<= 5|| nodesDist_[M5][M4]<= 5);
	    do {vt++; if (vt>99){vt=vt-42;}
		M6= nodeTT_[vt];
	    } while (nodesDist_[M6][M1]<= 5|| nodesDist_[M6][M2]<= 5 || nodesDist_[M6][M3]<= 5 || nodesDist_[M6][M4]<= 5 || nodesDist_[M6][M5]<= 5);
	    do {vt++; if (vt>99){vt=vt-42;}
		M7= nodeTT_[vt];
	    } while (nodesDist_[M7][M1]<= 5|| nodesDist_[M7][M2]<= 5 || nodesDist_[M7][M3]<= 5 || nodesDist_[M7][M4]<= 5 || nodesDist_[M7][M5]<= 5|| nodesDist_[M7][M6]<= 5);
	    do {vt++; if (vt>99){vt=vt-42;}
		M8= nodeTT_[vt];
	    } while (nodesDist_[M8][M1]<= 5|| nodesDist_[M8][M2]<= 5 || nodesDist_[M8][M3]<= 5 || nodesDist_[M8][M4]<= 5 || nodesDist_[M8][M5]<= 5 || nodesDist_[M8][M6]<= 5|| nodesDist_[M8][M7]<= 5);
	    do {vt++; if (vt>99){vt=vt-42;}
		M9= nodeTT_[vt];
	    } while (nodesDist_[M9][M1]<= 5|| nodesDist_[M9][M2]<= 5 || nodesDist_[M9][M3]<= 5 || nodesDist_[M9][M4]<= 5 || nodesDist_[M9][M5]<= 5 || nodesDist_[M9][M6]<= 5|| nodesDist_[M9][M7]<= 5|| nodesDist_[M9][M8]<= 5);
	    do {vt++; if (vt>99){vt=vt-42;}
		M10= nodeTT_[vt];
	    } while (nodesDist_[M10][M1]<= 5|| nodesDist_[M10][M2]<= 5 || nodesDist_[M10][M3]<= 5 || nodesDist_[M10][M4]<= 5 || nodesDist_[M10][M5]<= 5 || nodesDist_[M10][M6]<= 5|| nodesDist_[M10][M7]<= 5|| nodesDist_[M10][M8]<= 5|| nodesDist_[M10][M9]<= 5);

	    do {vt++; if (vt>99){vt=vt-42;}
		M11= nodeTT_[vt];
	    } while (nodesDist_[M11][M1]<= 5|| nodesDist_[M11][M2]<= 5 || nodesDist_[M11][M3]<= 5 || nodesDist_[M11][M4]<= 5 || nodesDist_[M11][M5]<= 5 || nodesDist_[M11][M6]<= 5|| nodesDist_[M11][M7]<= 5|| nodesDist_[M11][M8]<= 5|| nodesDist_[M11][M9]<= 5|| nodesDist_[M11][M10]<= 5);
	    do {vt++; if (vt>99){vt=vt-42;}
		M12= nodeTT_[vt];
	    } while (nodesDist_[M12][M1]<= 5|| nodesDist_[M12][M2]<= 5 || nodesDist_[M12][M3]<= 5 || nodesDist_[M12][M4]<= 5 || nodesDist_[M12][M5]<= 5 || nodesDist_[M12][M6]<= 5|| nodesDist_[M12][M7]<= 5|| nodesDist_[M12][M8]<= 5|| nodesDist_[M12][M9]<= 5|| nodesDist_[M12][M10]<= 5|| nodesDist_[M12][M11]<= 5);
	    do {vt++; if (vt>99){vt=vt-42;}
		M13= nodeTT_[vt];
	    } while (nodesDist_[M13][M1]<= 5|| nodesDist_[M13][M2]<= 5 || nodesDist_[M13][M3]<= 5 || nodesDist_[M13][M4]<= 5 || nodesDist_[M13][M5]<= 5 || nodesDist_[M13][M6]<= 5|| nodesDist_[M13][M7]<= 5|| nodesDist_[M13][M8]<= 5|| nodesDist_[M13][M9]<= 5|| nodesDist_[M13][M10]<= 5|| nodesDist_[M13][M11]<= 5|| nodesDist_[M13][M12]<= 5);
	    do {vt++; if (vt>99){vt=vt-42;}
		M14= nodeTT_[vt];
	    } while (nodesDist_[M14][M1]<= 5|| nodesDist_[M14][M2]<= 5 || nodesDist_[M14][M3]<= 5 || nodesDist_[M14][M4]<= 5 || nodesDist_[M14][M5]<= 5 || nodesDist_[M14][M6]<= 5|| nodesDist_[M14][M7]<= 5|| nodesDist_[M14][M8]<= 5|| nodesDist_[M14][M9]<= 5|| nodesDist_[M14][M10]<= 5|| nodesDist_[M14][M11]<= 5|| nodesDist_[M14][M12]<= 5|| nodesDist_[M14][M13]<= 5);
	}//end if of k=14
	if (k==15){
	    M1= nodeTT_[vt];
	   do { vt++;if (vt>99){vt=vt-42;}
		M2= nodeTT_[vt];
	    } while (nodesDist_[M1][M2]<= 5);
	    do {vt++;if (vt>99){vt=vt-42;}
		M3= nodeTT_[vt];
	    } while (nodesDist_[M3][M1]<= 5|| nodesDist_[M3][M2]<= 5);
	    do {vt++; if (vt>99){vt=vt-42;}
	       M4 =nodeTT_[vt];
	    } while (nodesDist_[M4][M1]<= 5|| nodesDist_[M4][M2]<= 5|| nodesDist_[M4][M3]<= 5);
	    do {vt++; if (vt>99){vt=vt-42;}
		M5= nodeTT_[vt];
	    } while (nodesDist_[M5][M1]<= 5|| nodesDist_[M5][M2]<= 5 || nodesDist_[M5][M3]<= 5|| nodesDist_[M5][M4]<= 5);
	    do {vt++; if (vt>99){vt=vt-42;}
		M6= nodeTT_[vt];
	    } while (nodesDist_[M6][M1]<= 5|| nodesDist_[M6][M2]<= 5 || nodesDist_[M6][M3]<= 5 || nodesDist_[M6][M4]<= 5 || nodesDist_[M6][M5]<= 5);
	    do {vt++; if (vt>99){vt=vt-42;}
		M7= nodeTT_[vt];
	    } while (nodesDist_[M7][M1]<= 5|| nodesDist_[M7][M2]<= 5 || nodesDist_[M7][M3]<= 5 || nodesDist_[M7][M4]<= 5 || nodesDist_[M7][M5]<= 5|| nodesDist_[M7][M6]<= 5);
	    do {vt++; if (vt>99){vt=vt-42;}
		M8= nodeTT_[vt];
	    } while (nodesDist_[M8][M1]<= 5|| nodesDist_[M8][M2]<= 5 || nodesDist_[M8][M3]<= 5 || nodesDist_[M8][M4]<= 5 || nodesDist_[M8][M5]<= 5 || nodesDist_[M8][M6]<= 5|| nodesDist_[M8][M7]<= 5);
	    do {vt++; if (vt>99){vt=vt-42;}
		M9= nodeTT_[vt];
	    } while (nodesDist_[M9][M1]<= 5|| nodesDist_[M9][M2]<= 5 || nodesDist_[M9][M3]<= 5 || nodesDist_[M9][M4]<= 5 || nodesDist_[M9][M5]<= 5 || nodesDist_[M9][M6]<= 5|| nodesDist_[M9][M7]<= 5|| nodesDist_[M9][M8]<= 5);
	    do {vt++; if (vt>99){vt=vt-42;}
		M10= nodeTT_[vt];
	    } while (nodesDist_[M10][M1]<= 5|| nodesDist_[M10][M2]<= 5 || nodesDist_[M10][M3]<= 5 || nodesDist_[M10][M4]<= 5 || nodesDist_[M10][M5]<= 5 || nodesDist_[M10][M6]<= 5|| nodesDist_[M10][M7]<= 5|| nodesDist_[M10][M8]<= 5|| nodesDist_[M10][M9]<= 5);

	    do {vt++; if (vt>99){vt=vt-42;}
		M11= nodeTT_[vt];
	    } while (nodesDist_[M11][M1]<= 5|| nodesDist_[M11][M2]<= 5 || nodesDist_[M11][M3]<= 5 || nodesDist_[M11][M4]<= 5 || nodesDist_[M11][M5]<= 5 || nodesDist_[M11][M6]<= 5|| nodesDist_[M11][M7]<= 5|| nodesDist_[M11][M8]<= 5|| nodesDist_[M11][M9]<= 5|| nodesDist_[M11][M10]<= 5);
	    do {vt++; if (vt>99){vt=vt-42;}
		M12= nodeTT_[vt];
	    } while (nodesDist_[M12][M1]<= 5|| nodesDist_[M12][M2]<= 5 || nodesDist_[M12][M3]<= 5 || nodesDist_[M12][M4]<= 5 || nodesDist_[M12][M5]<= 5 || nodesDist_[M12][M6]<= 5|| nodesDist_[M12][M7]<= 5|| nodesDist_[M12][M8]<= 5|| nodesDist_[M12][M9]<= 5|| nodesDist_[M12][M10]<= 5|| nodesDist_[M12][M11]<= 5);
	    do {vt++; if (vt>99){vt=vt-42;}
		M13= nodeTT_[vt];
	    } while (nodesDist_[M13][M1]<= 5|| nodesDist_[M13][M2]<= 5 || nodesDist_[M13][M3]<= 5 || nodesDist_[M13][M4]<= 5 || nodesDist_[M13][M5]<= 5 || nodesDist_[M13][M6]<= 5|| nodesDist_[M13][M7]<= 5|| nodesDist_[M13][M8]<= 5|| nodesDist_[M13][M9]<= 5|| nodesDist_[M13][M10]<= 5|| nodesDist_[M13][M11]<= 5|| nodesDist_[M13][M12]<= 5);
	    do {vt++; if (vt>99){vt=vt-42;}
		M14= nodeTT_[vt];
	    } while (nodesDist_[M14][M1]<= 5|| nodesDist_[M14][M2]<= 5 || nodesDist_[M14][M3]<= 5 || nodesDist_[M14][M4]<= 5 || nodesDist_[M14][M5]<= 5 || nodesDist_[M14][M6]<= 5|| nodesDist_[M14][M7]<= 5|| nodesDist_[M14][M8]<= 5|| nodesDist_[M14][M9]<= 5|| nodesDist_[M14][M10]<= 5|| nodesDist_[M14][M11]<= 5|| nodesDist_[M14][M12]<= 5|| nodesDist_[M14][M13]<= 5);
	    do {vt++; if (vt>99){vt=vt-42;}
		M15= nodeTT_[vt];
	    } while (nodesDist_[M15][M1]<= 5|| nodesDist_[M15][M2]<= 5 || nodesDist_[M15][M3]<= 5 || nodesDist_[M15][M4]<= 5 || nodesDist_[M15][M5]<= 5 || nodesDist_[M15][M6]<= 5|| nodesDist_[M15][M7]<= 5|| nodesDist_[M15][M8]<= 5|| nodesDist_[M15][M9]<= 5|| nodesDist_[M15][M10]<= 5|| nodesDist_[M15][M11]<= 5|| nodesDist_[M15][M12]<= 5|| nodesDist_[M15][M13]<= 5|| nodesDist_[M15][M14]<= 5);
	}//end if of k=15
	if (k==16){
	    M1= nodeTT_[vt];
	   do { vt++;if (vt>99){vt=vt-42;}
		M2= nodeTT_[vt];
	    } while (nodesDist_[M1][M2]<= 5);
	    do {vt++;if (vt>99){vt=vt-42;}
		M3= nodeTT_[vt];
	    } while (nodesDist_[M3][M1]<= 5|| nodesDist_[M3][M2]<= 5);
	    do {vt++; if (vt>99){vt=vt-42;}
	       M4 =nodeTT_[vt];
	    } while (nodesDist_[M4][M1]<= 5|| nodesDist_[M4][M2]<= 5|| nodesDist_[M4][M3]<= 5);
	    do {vt++; if (vt>99){vt=vt-42;}
		M5= nodeTT_[vt];
	    } while (nodesDist_[M5][M1]<= 5|| nodesDist_[M5][M2]<= 5 || nodesDist_[M5][M3]<= 5|| nodesDist_[M5][M4]<= 5);
	    do {vt++; if (vt>99){vt=vt-42;}
		M6= nodeTT_[vt];
	    } while (nodesDist_[M6][M1]<= 5|| nodesDist_[M6][M2]<= 5 || nodesDist_[M6][M3]<= 5 || nodesDist_[M6][M4]<= 5 || nodesDist_[M6][M5]<= 5);
	    do {vt++; if (vt>99){vt=vt-42;}
		M7= nodeTT_[vt];
	    } while (nodesDist_[M7][M1]<= 5|| nodesDist_[M7][M2]<= 5 || nodesDist_[M7][M3]<= 5 || nodesDist_[M7][M4]<= 5 || nodesDist_[M7][M5]<= 5|| nodesDist_[M7][M6]<= 5);
	    do {vt++; if (vt>99){vt=vt-42;}
		M8= nodeTT_[vt];
	    } while (nodesDist_[M8][M1]<= 5|| nodesDist_[M8][M2]<= 5 || nodesDist_[M8][M3]<= 5 || nodesDist_[M8][M4]<= 5 || nodesDist_[M8][M5]<= 5 || nodesDist_[M8][M6]<= 5|| nodesDist_[M8][M7]<= 5);
	    do {vt++; if (vt>99){vt=vt-42;}
		M9= nodeTT_[vt];
	    } while (nodesDist_[M9][M1]<= 5|| nodesDist_[M9][M2]<= 5 || nodesDist_[M9][M3]<= 5 || nodesDist_[M9][M4]<= 5 || nodesDist_[M9][M5]<= 5 || nodesDist_[M9][M6]<= 5|| nodesDist_[M9][M7]<= 5|| nodesDist_[M9][M8]<= 5);
	    do {vt++; if (vt>99){vt=vt-42;}
		M10= nodeTT_[vt];
	    } while (nodesDist_[M10][M1]<= 5|| nodesDist_[M10][M2]<= 5 || nodesDist_[M10][M3]<= 5 || nodesDist_[M10][M4]<= 5 || nodesDist_[M10][M5]<= 5 || nodesDist_[M10][M6]<= 5|| nodesDist_[M10][M7]<= 5|| nodesDist_[M10][M8]<= 5|| nodesDist_[M10][M9]<= 5);

	    do {vt++; if (vt>99){vt=vt-42;}
		M11= nodeTT_[vt];
	    } while (nodesDist_[M11][M1]<= 5|| nodesDist_[M11][M2]<= 5 || nodesDist_[M11][M3]<= 5 || nodesDist_[M11][M4]<= 5 || nodesDist_[M11][M5]<= 5 || nodesDist_[M11][M6]<= 5|| nodesDist_[M11][M7]<= 5|| nodesDist_[M11][M8]<= 5|| nodesDist_[M11][M9]<= 5|| nodesDist_[M11][M10]<= 5);
	    do {vt++; if (vt>99){vt=vt-42;}
		M12= nodeTT_[vt];
	    } while (nodesDist_[M12][M1]<= 5|| nodesDist_[M12][M2]<= 5 || nodesDist_[M12][M3]<= 5 || nodesDist_[M12][M4]<= 5 || nodesDist_[M12][M5]<= 5 || nodesDist_[M12][M6]<= 5|| nodesDist_[M12][M7]<= 5|| nodesDist_[M12][M8]<= 5|| nodesDist_[M12][M9]<= 5|| nodesDist_[M12][M10]<= 5|| nodesDist_[M12][M11]<= 5);
	    do {vt++; if (vt>99){vt=vt-42;}
		M13= nodeTT_[vt];
	    } while (nodesDist_[M13][M1]<= 5|| nodesDist_[M13][M2]<= 5 || nodesDist_[M13][M3]<= 5 || nodesDist_[M13][M4]<= 5 || nodesDist_[M13][M5]<= 5 || nodesDist_[M13][M6]<= 5|| nodesDist_[M13][M7]<= 5|| nodesDist_[M13][M8]<= 5|| nodesDist_[M13][M9]<= 5|| nodesDist_[M13][M10]<= 5|| nodesDist_[M13][M11]<= 5|| nodesDist_[M13][M12]<= 5);
	    do {vt++; if (vt>99){vt=vt-42;}
		M14= nodeTT_[vt];
	    } while (nodesDist_[M14][M1]<= 5|| nodesDist_[M14][M2]<= 5 || nodesDist_[M14][M3]<= 5 || nodesDist_[M14][M4]<= 5 || nodesDist_[M14][M5]<= 5 || nodesDist_[M14][M6]<= 5|| nodesDist_[M14][M7]<= 5|| nodesDist_[M14][M8]<= 5|| nodesDist_[M14][M9]<= 5|| nodesDist_[M14][M10]<= 5|| nodesDist_[M14][M11]<= 5|| nodesDist_[M14][M12]<= 5|| nodesDist_[M14][M13]<= 5);
	    do {vt++; if (vt>99){vt=vt-42;}
		M15= nodeTT_[vt];
	    } while (nodesDist_[M15][M1]<= 5|| nodesDist_[M15][M2]<= 5 || nodesDist_[M15][M3]<= 5 || nodesDist_[M15][M4]<= 5 || nodesDist_[M15][M5]<= 5 || nodesDist_[M15][M6]<= 5|| nodesDist_[M15][M7]<= 5|| nodesDist_[M15][M8]<= 5|| nodesDist_[M15][M9]<= 5|| nodesDist_[M15][M10]<= 5|| nodesDist_[M15][M11]<= 5|| nodesDist_[M15][M12]<= 5|| nodesDist_[M15][M13]<= 5|| nodesDist_[M15][M14]<= 5);
	    do {vt++; if (vt>99){vt=vt-42;}
		M16= nodeTT_[vt];
	    } while (nodesDist_[M16][M1]<= 5|| nodesDist_[M16][M2]<= 5 || nodesDist_[M16][M3]<= 5 || nodesDist_[M16][M4]<= 5 || nodesDist_[M16][M5]<= 5 || nodesDist_[M16][M6]<= 5|| nodesDist_[M16][M7]<= 5|| nodesDist_[M16][M8]<= 5|| nodesDist_[M16][M9]<= 5|| nodesDist_[M16][M10]<= 5|| nodesDist_[M16][M11]<= 5|| nodesDist_[M16][M12]<= 5|| nodesDist_[M16][M13]<= 5|| nodesDist_[M16][M14]<= 5|| nodesDist_[M16][M15]<= 5);
	}//end if of k=16
	if (k==17){
	    M1= nodeTT_[vt];
	   do { vt++;if (vt>99){vt=vt-42;}
		M2= nodeTT_[vt];
	    } while (nodesDist_[M1][M2]<= 5);
	    do {vt++;if (vt>99){vt=vt-42;}
		M3= nodeTT_[vt];
	    } while (nodesDist_[M3][M1]<= 5|| nodesDist_[M3][M2]<= 5);
	    do {vt++; if (vt>99){vt=vt-42;}
	       M4 =nodeTT_[vt];
	    } while (nodesDist_[M4][M1]<= 5|| nodesDist_[M4][M2]<= 5|| nodesDist_[M4][M3]<= 5);
	    do {vt++; if (vt>99){vt=vt-42;}
		M5= nodeTT_[vt];
	    } while (nodesDist_[M5][M1]<= 5|| nodesDist_[M5][M2]<= 5 || nodesDist_[M5][M3]<= 5|| nodesDist_[M5][M4]<= 5);
	    do {vt++; if (vt>99){vt=vt-42;}
		M6= nodeTT_[vt];
	    } while (nodesDist_[M6][M1]<= 5|| nodesDist_[M6][M2]<= 5 || nodesDist_[M6][M3]<= 5 || nodesDist_[M6][M4]<= 5 || nodesDist_[M6][M5]<= 5);
	    do {vt++; if (vt>99){vt=vt-42;}
		M7= nodeTT_[vt];
	    } while (nodesDist_[M7][M1]<= 5|| nodesDist_[M7][M2]<= 5 || nodesDist_[M7][M3]<= 5 || nodesDist_[M7][M4]<= 5 || nodesDist_[M7][M5]<= 5|| nodesDist_[M7][M6]<= 5);
	    do {vt++; if (vt>99){vt=vt-42;}
		M8= nodeTT_[vt];
	    } while (nodesDist_[M8][M1]<= 5|| nodesDist_[M8][M2]<= 5 || nodesDist_[M8][M3]<= 5 || nodesDist_[M8][M4]<= 5 || nodesDist_[M8][M5]<= 5 || nodesDist_[M8][M6]<= 5|| nodesDist_[M8][M7]<= 5);
	    do {vt++; if (vt>99){vt=vt-42;}
		M9= nodeTT_[vt];
	    } while (nodesDist_[M9][M1]<= 5|| nodesDist_[M9][M2]<= 5 || nodesDist_[M9][M3]<= 5 || nodesDist_[M9][M4]<= 5 || nodesDist_[M9][M5]<= 5 || nodesDist_[M9][M6]<= 5|| nodesDist_[M9][M7]<= 5|| nodesDist_[M9][M8]<= 5);
	    do {vt++; if (vt>99){vt=vt-42;}
		M10= nodeTT_[vt];
	    } while (nodesDist_[M10][M1]<= 5|| nodesDist_[M10][M2]<= 5 || nodesDist_[M10][M3]<= 5 || nodesDist_[M10][M4]<= 5 || nodesDist_[M10][M5]<= 5 || nodesDist_[M10][M6]<= 5|| nodesDist_[M10][M7]<= 5|| nodesDist_[M10][M8]<= 5|| nodesDist_[M10][M9]<= 5);

	    do {vt++; if (vt>99){vt=vt-42;}
		M11= nodeTT_[vt];
	    } while (nodesDist_[M11][M1]<= 5|| nodesDist_[M11][M2]<= 5 || nodesDist_[M11][M3]<= 5 || nodesDist_[M11][M4]<= 5 || nodesDist_[M11][M5]<= 5 || nodesDist_[M11][M6]<= 5|| nodesDist_[M11][M7]<= 5|| nodesDist_[M11][M8]<= 5|| nodesDist_[M11][M9]<= 5|| nodesDist_[M11][M10]<= 5);
	    do {vt++; if (vt>99){vt=vt-42;}
		M12= nodeTT_[vt];
	    } while (nodesDist_[M12][M1]<= 5|| nodesDist_[M12][M2]<= 5 || nodesDist_[M12][M3]<= 5 || nodesDist_[M12][M4]<= 5 || nodesDist_[M12][M5]<= 5 || nodesDist_[M12][M6]<= 5|| nodesDist_[M12][M7]<= 5|| nodesDist_[M12][M8]<= 5|| nodesDist_[M12][M9]<= 5|| nodesDist_[M12][M10]<= 5|| nodesDist_[M12][M11]<= 5);
	    do {vt++; if (vt>99){vt=vt-42;}
		M13= nodeTT_[vt];
	    } while (nodesDist_[M13][M1]<= 5|| nodesDist_[M13][M2]<= 5 || nodesDist_[M13][M3]<= 5 || nodesDist_[M13][M4]<= 5 || nodesDist_[M13][M5]<= 5 || nodesDist_[M13][M6]<= 5|| nodesDist_[M13][M7]<= 5|| nodesDist_[M13][M8]<= 5|| nodesDist_[M13][M9]<= 5|| nodesDist_[M13][M10]<= 5|| nodesDist_[M13][M11]<= 5|| nodesDist_[M13][M12]<= 5);
	    do {vt++; if (vt>99){vt=vt-42;}
		M14= nodeTT_[vt];
	    } while (nodesDist_[M14][M1]<= 5|| nodesDist_[M14][M2]<= 5 || nodesDist_[M14][M3]<= 5 || nodesDist_[M14][M4]<= 5 || nodesDist_[M14][M5]<= 5 || nodesDist_[M14][M6]<= 5|| nodesDist_[M14][M7]<= 5|| nodesDist_[M14][M8]<= 5|| nodesDist_[M14][M9]<= 5|| nodesDist_[M14][M10]<= 5|| nodesDist_[M14][M11]<= 5|| nodesDist_[M14][M12]<= 5|| nodesDist_[M14][M13]<= 5);
	    do {vt++; if (vt>99){vt=vt-42;}
		M15= nodeTT_[vt];
	    } while (nodesDist_[M15][M1]<= 5|| nodesDist_[M15][M2]<= 5 || nodesDist_[M15][M3]<= 5 || nodesDist_[M15][M4]<= 5 || nodesDist_[M15][M5]<= 5 || nodesDist_[M15][M6]<= 5|| nodesDist_[M15][M7]<= 5|| nodesDist_[M15][M8]<= 5|| nodesDist_[M15][M9]<= 5|| nodesDist_[M15][M10]<= 5|| nodesDist_[M15][M11]<= 5|| nodesDist_[M15][M12]<= 5|| nodesDist_[M15][M13]<= 5|| nodesDist_[M15][M14]<= 5);
	    do {vt++; if (vt>99){vt=vt-42;}
		M16= nodeTT_[vt];
	    } while (nodesDist_[M16][M1]<= 5|| nodesDist_[M16][M2]<= 5 || nodesDist_[M16][M3]<= 5 || nodesDist_[M16][M4]<= 5 || nodesDist_[M16][M5]<= 5 || nodesDist_[M16][M6]<= 5|| nodesDist_[M16][M7]<= 5|| nodesDist_[M16][M8]<= 5|| nodesDist_[M16][M9]<= 5|| nodesDist_[M16][M10]<= 5|| nodesDist_[M16][M11]<= 5|| nodesDist_[M16][M12]<= 5|| nodesDist_[M16][M13]<= 5|| nodesDist_[M16][M14]<= 5|| nodesDist_[M16][M15]<= 5);
	    do {vt++; if (vt>99){vt=vt-42;}
		M17= nodeTT_[vt];
	    } while (nodesDist_[M17][M1]<= 5|| nodesDist_[M17][M2]<= 5 || nodesDist_[M17][M3]<= 5 || nodesDist_[M17][M4]<= 5 || nodesDist_[M17][M5]<= 5 || nodesDist_[M17][M6]<= 5|| nodesDist_[M17][M7]<= 5|| nodesDist_[M17][M8]<= 5|| nodesDist_[M17][M9]<= 5|| nodesDist_[M17][M10]<= 5|| nodesDist_[M17][M11]<= 5|| nodesDist_[M17][M12]<= 5|| nodesDist_[M17][M13]<= 5|| nodesDist_[M17][M14]<= 5|| nodesDist_[M17][M15]<= 5|| nodesDist_[M17][M16]<= 5);
	}//end if of k=17

printf("With k=%d, loop item=%d, the random M=medoids: M1=%d; M2=%d; M3=%d; M4=%d; M5=%d; M6=%d; M7=%d; M8=%d; M9=%d; M10=%d; M11=%d; M12=%d; M13=%d; M14=%d; M15=%d; M16=%d; M17=%d; M18=%d; M19=%d; M20=%d\n", k,aa, M1,M2,M3,M4,M5,M6,M7,M8,M9,M10,M11,M12,M13,M14,M15,M16,M17,M18,M19,M20);
////**Step 2:  Distribute all node into k clusters with minimum distance
for (int i=0; i<nn_; i++) { //if (i != M1 && i != M2 && i != M3 && i != M4 && i != M5 && i != M6 && i != M7 && i != M8 && i != M9 && i != M10 && i != M11 && i != M12 && i != M13 && i != M14 && i != M15 && i != M16 && i != M17 && i != M18 && i != M19 && i != M20){
      	if (M1>=0) {dn[1]=nodesDist_[nodeTT_[i]][M1]; }
	if (M2>=0) {dn[2]=nodesDist_[nodeTT_[i]][M2]; }
	if (M3>=0) {dn[3]=nodesDist_[nodeTT_[i]][M3]; }
	if (M4>=0) {dn[4]=nodesDist_[nodeTT_[i]][M4];  }
	if (M5>=0) {dn[5]=nodesDist_[nodeTT_[i]][M5]; }
	if (M6>=0) {dn[6]=nodesDist_[nodeTT_[i]][M6]; }
	if (M7>=0) {dn[7]=nodesDist_[nodeTT_[i]][M7]; }
	if (M8>=0) {dn[8]=nodesDist_[nodeTT_[i]][M8]; }
	if (M9>=0) {dn[9]=nodesDist_[nodeTT_[i]][M9]; }
	if (M10>=0) {dn[10]=nodesDist_[nodeTT_[i]][M10]; }
	if (M11>=0) {dn[11]=nodesDist_[nodeTT_[i]][M11]; }
	if (M12>=0) {dn[12]=nodesDist_[nodeTT_[i]][M12]; }
	if (M13>=0) {dn[13]=nodesDist_[nodeTT_[i]][M13]; }
	if (M14>=0) {dn[14]=nodesDist_[nodeTT_[i]][M14]; }
	if (M15>=0) {dn[15]=nodesDist_[nodeTT_[i]][M15]; }
	if (M16>=0) {dn[16]=nodesDist_[nodeTT_[i]][M16]; }
	if (M17>=0) {dn[17]=nodesDist_[nodeTT_[i]][M17]; }
	mindn=99999.9; for (int j=1;j<=k;j++){if (dn[j]<mindn){      					//if ((dn[j]<mindn)&&(tk[j]<=nk)){
					mindn=dn[j];Mmin=j; //printf("j=%d, dn[j]=%.2f, ==Mmin= %d---",j,dn[j],Mmin);
				}}  
		clusterID[nodeTT_[i]]=Mmin;      //The current node joins into Cluster Mmin;
//		tk[Mmin]++;
//printf("\n>>>>Xet nut i=%d, gan cum M1=%d, dn=%.2f;M2=%d, dn=%.2f; M3=%d, dn=%.2f; M4=%d, dn=%.2f; M5=%d, dn=%.2f; gia nhap cum=%d ",nodeTT_[i], M1, dn[1], M2, dn[2], M3, dn[3], M4, dn[4], M5, dn[5], Mmin);
} //}

k1=0;k2=0;k3=0;k4=0;k5=0;k6=0;k7=0;k8=0;k9=0;k10=0;k11=0;k12=0;k13=0;k14=0;k15=0;k16=0;k17=0;k18=0;k19=0;k20=0;
  for (int iii=0;iii < nn_;iii++)   {
	 if (currentE_[nodeTT_[iii]]>0){
         	//printf(">>>>>>>>>>>>ClusterID=%d\n",ds.m_points[iii].clusterID);
		if(clusterID[nodeTT_[iii]]==1){clusterNode1_[k1]=nodeTT_[iii]; k1++; }
		if(clusterID[nodeTT_[iii]]==2){clusterNode2_[k2]=nodeTT_[iii];k2++;}	
		if(clusterID[nodeTT_[iii]]==3){clusterNode3_[k3]=nodeTT_[iii];k3++;}
		if(clusterID[nodeTT_[iii]]==4){clusterNode4_[k4]=nodeTT_[iii];k4++;}
		if(clusterID[nodeTT_[iii]]==5){clusterNode5_[k5]=nodeTT_[iii];k5++;}
		if(clusterID[nodeTT_[iii]]==6){clusterNode6_[k6]=nodeTT_[iii];k6++;}
		if(clusterID[nodeTT_[iii]]==7){clusterNode7_[k7]=nodeTT_[iii];k7++;}
		if(clusterID[nodeTT_[iii]]==8){clusterNode8_[k8]=nodeTT_[iii];k8++;}
		if(clusterID[nodeTT_[iii]]==9){clusterNode9_[k9]=nodeTT_[iii];k9++;}
		if(clusterID[nodeTT_[iii]]==10){ clusterNode10_[k10]=nodeTT_[iii];k10++;}
		if(clusterID[nodeTT_[iii]]==11){ clusterNode11_[k11]=nodeTT_[iii];k11++;}
		if(clusterID[nodeTT_[iii]]==12){ clusterNode12_[k12]=nodeTT_[iii];k12++;}
		if(clusterID[nodeTT_[iii]]==13){ clusterNode13_[k13]=nodeTT_[iii];k13++;}
		if(clusterID[nodeTT_[iii]]==14){ clusterNode14_[k14]=nodeTT_[iii];k14++;}
		if(clusterID[nodeTT_[iii]]==15){ clusterNode15_[k15]=nodeTT_[iii];k15++;}
		if(clusterID[nodeTT_[iii]]==16){ clusterNode16_[k16]=nodeTT_[iii];k16++;}
		if(clusterID[nodeTT_[iii]]==17){ clusterNode17_[k17]=nodeTT_[iii];k17++;}
//		if(clusterID[nodeTT_[iii]]==-1){ clusterNodeN_[Mn]=nodeTT_[iii];Mn;}
	}
    }
////**Step 3: Canculate total distance for all clusters
totalDist=0; 
	for (int i=1;i<k1;i++){if (currentE_[clusterNode1_[i]] >0){ totalDist=totalDist+nodesDist_[clusterNode1_[i]][M1];}} 
	for (int i=1;i<k2;i++){if (currentE_[clusterNode2_[i]] >0){ totalDist=totalDist+nodesDist_[clusterNode2_[i]][M2];}}
	for (int i=1;i<k3;i++){if (currentE_[clusterNode3_[i]] >0){ totalDist=totalDist+nodesDist_[clusterNode3_[i]][M3];}}
	for (int i=1;i<k4;i++){if (currentE_[clusterNode4_[i]] >0){ totalDist=totalDist+nodesDist_[clusterNode4_[i]][M4];}}
	for (int i=1;i<k5;i++){if (currentE_[clusterNode5_[i]] >0){ totalDist=totalDist+nodesDist_[clusterNode5_[i]][M5];}}
	for (int i=1;i<k6;i++){if (currentE_[clusterNode6_[i]] >0){ totalDist=totalDist+nodesDist_[clusterNode6_[i]][M6];}}
	for (int i=1;i<k7;i++){if (currentE_[clusterNode7_[i]] >0){ totalDist=totalDist+nodesDist_[clusterNode7_[i]][M7];}}
	for (int i=1;i<k8;i++){if (currentE_[clusterNode8_[i]] >0){ totalDist=totalDist+nodesDist_[clusterNode8_[i]][M8];}}
	for (int i=1;i<k9;i++){if (currentE_[clusterNode9_[i]] >0){ totalDist=totalDist+nodesDist_[clusterNode9_[i]][M9];}}
	for (int i=1;i<k10;i++){if (currentE_[clusterNode10_[i]] >0){ totalDist=totalDist+nodesDist_[clusterNode10_[i]][M10];}}
	for (int i=1;i<k11;i++){if (currentE_[clusterNode11_[i]] >0){ totalDist=totalDist+nodesDist_[clusterNode11_[i]][M11];}}
	for (int i=1;i<k12;i++){if (currentE_[clusterNode12_[i]] >0){ totalDist=totalDist+nodesDist_[clusterNode12_[i]][M12];}}
	for (int i=1;i<k13;i++){if (currentE_[clusterNode13_[i]] >0){ totalDist=totalDist+nodesDist_[clusterNode13_[i]][M13];}}
	for (int i=1;i<k14;i++){if (currentE_[clusterNode14_[i]] >0){ totalDist=totalDist+nodesDist_[clusterNode14_[i]][M14];}}
	for (int i=1;i<k15;i++){if (currentE_[clusterNode15_[i]] >0){ totalDist=totalDist+nodesDist_[clusterNode15_[i]][M15];}}
	for (int i=1;i<k16;i++){if (currentE_[clusterNode16_[i]] >0){ totalDist=totalDist+nodesDist_[clusterNode16_[i]][M16];}}
	for (int i=1;i<k17;i++){if (currentE_[clusterNode17_[i]] >0){ totalDist=totalDist+nodesDist_[clusterNode17_[i]][M17];}}

//Save the current state to find K optimation
if ((totalDist<totalDistmin) ||(getSimilar(k1,k2,k3)>0 && getSimilar(k4,k5,k6)>0 && getSimilar(k7,k8,k9)>0)){
	for (int i=0; i<nn_; i++) {clusterIDOK[i] = clusterID[i];}
	CH1=M1; CH2=M2;CH3=M3;CH4=M4;CH5=M5;CH6=M6;CH7=M7;CH8=M8;CH9=M9;CH10=M10;CH11=M11;CH12=M12;CH13=M13;CH14=M14;CH15=M15;
	CH16=M16;CH17=M17;CH18=M18;CH19=M19;CH20=M20;
	totalDistmin=totalDist; totalDistmink[k]=totalDistmin;  printf("Voi k=%d, aa=%d, >>>>>>>The total distance totalDist=%.2f,  totalDistmin=%.2f\n",k, aa, totalDist, totalDistmin);
}


printf("\n----------------DANH SACH CAC CLUSTERS  round=%d, k1=%d,k2=%d,k3=%d,k4=%d,k5=%d,k6=%d,k7=%d,k8=%d,k9=%d,k10=%d",round,k1,k2,k3,k4,k5,k6,k7,k8,k9,k10);
		printf("\n-clusterNode1 M1=%d  %d (",M1,k1);for (int i = 0; i < k1; i++) {printf("%d  ",clusterNode1_[i]);}
		printf("\n-clusterNode2 M2=%d  %d (",M2,k2);for (int i = 0; i < k2; i++) {printf("%d  ",clusterNode2_[i]);}
		printf("\n-clusterNode3 M3=%d  %d (",M3,k3);for (int i = 0; i < k3; i++) {printf("%d  ",clusterNode3_[i]);}
		printf("\n-clusterNode4 M4=%d  %d (",M4,k4);for (int i = 0; i < k4; i++) { printf("%d  ",clusterNode4_[i]);}
		printf("\n-clusterNode5 M5=%d  %d (",M5,k5);for (int i = 0; i < k5; i++) { printf("%d  ",clusterNode5_[i]);}
		printf("\n-clusterNode6 M6=%d  %d (",M6,k6);for (int i = 0; i < k6; i++) { printf("%d  ",clusterNode6_[i]);}
		printf("\n-clusterNode7 M7=%d  %d (",M7,k7);for (int i = 0; i < k7; i++) { printf("%d  ",clusterNode7_[i]);}
		printf("\n-clusterNode8 M8=%d  %d (",M8,k8);for (int i = 0; i < k8; i++) { printf("%d  ",clusterNode8_[i]);}
		printf("\n-clusterNode9 M9= %d %d (",M9,k9);for (int i = 0; i < k9; i++) { printf("%d  ",clusterNode9_[i]);}
		printf("\n-clusterNode10 M10=%d  %d (",M10,k10);for (int i = 0; i < k10; i++) { printf("%d  ",clusterNode10_[i]);} 
		printf("\n-clusterNode11 M11=%d  %d (",M11,k11);for (int i = 0; i < k11; i++) {  printf("%d  ",clusterNode11_[i]);} 
		printf("\n-clusterNode12 M12=%d  %d (",M12,k12);for (int i = 0; i < k12; i++) { printf("%d  ",clusterNode12_[i]);} 
		printf("\n-clusterNode13 M13=%d  %d (",M13,k13);for (int i = 0; i < k13; i++) { printf("%d  ",clusterNode13_[i]);} 
		printf("\n-clusterNode14 M14=%d  %d (",M14,k14);for (int i = 0; i < k14; i++) { printf("%d  ",clusterNode14_[i]);} 
		printf("\n-clusterNode15 M15=%d  %d (",M15,k15);for (int i = 0; i < k15; i++) { printf("%d  ",clusterNode15_[i]);} 
		printf("\n-clusterNode16 M16=%d  %d (",M16,k16);for (int i = 0; i < k16; i++) { printf("%d  ",clusterNode16_[i]);} 
//		printf("\n-clusterNode17 M17=%d  %d (",M17,k17);for (int i = 0; i < k17; i++) { printf("%d  ",clusterNode17_[i]);} fflush(stdout);	

printf("\nWith k=%d, loop item =%d, M1=%d; M2=%d; M3=%d; M4=%d; M5=%d; M6=%d; M7=%d; M8=%d; M9=%d; M10=%d; M11=%d; M12=%d; M13=%d; M14=%d; M15=%d; M16=%d; M17=%d; M18=%d; M19=%d; M20=%d>>>>>>>>>The total distance totalDist=%.2f,  totalDistmin=%.2f\n",k, aa,M1,M2,M3,M4,M5,M6,M7,M8,M9,M10,M11,M12,M13,M14,M15,M16,M17,M18,M19,M20,totalDist, totalDistmin);


////**Step 4: 
 aa++; if ((aa>=49)||((getSimilar(k1,k2,k3)>0 && getSimilar(k4,k5,k6)>0 && getSimilar(k7,k8,k9)>0))) {break;}  //for 200n
//aa++; if ((aa>=9)||((getSimilar(k1,k2,k3)>0 && getSimilar(k3,k4,k5)>0)>0)) {break;}				//for 100n
}} else {
		if(nn_<111){
			for (int i=0;i<20;i++){clusterIDOK[i]=1;}for (int i=20;i<40;i++){clusterIDOK[i]=2;}for (int i=40;i<60;i++){clusterIDOK[i]=3;}
			for (int i=60;i<80;i++){clusterIDOK[i]=4;}for (int i=80;i<=100;i++){clusterIDOK[i]=5;}
		} else {
			for (int i=0;i<20;i++){clusterIDOK[i]=1;}for (int i=20;i<40;i++){clusterIDOK[i]=2;}for (int i=40;i<60;i++){clusterIDOK[i]=3;}
			for (int i=60;i<80;i++){clusterIDOK[i]=4;}for (int i=80;i<100;i++){clusterIDOK[i]=5;}
			for (int i=100;i<120;i++){clusterIDOK[i]=6;}for (int i=120;i<140;i++){clusterIDOK[i]=7;}for (int i=140;i<160;i++){clusterIDOK[i]=7;}
			for (int i=160;i<180;i++){clusterIDOK[i]=8;}for (int i=180;i<=200;i++){clusterIDOK[i]=9;}
		}

} ///>>>>>>>end if and while ----------------------------End of K-Medoids//////----------------------------------------------------------------------
}//>>>>>>>End of for k--------

//------Get the configuration with the best state
k1=0,k2=0,k3=0,k4=0,k5=0,k6=0,k7=0,k8=0,k9=0,k10=0;k11=0;k12=0;k13=0;k14=0;k15=0;k16=0;k17=0;k18=0;k19=0;k20=0;
	for (int i = 0; i < nn_; i++) {clusterNode1_[i]=-1;clusterNode2_[i]=-1;clusterNode3_[i]=-1;clusterNode4_[i]=-1;clusterNode5_[i]=-1; clusterNode6_[i]=-1;clusterNode7_[i]=-1;clusterNode8_[i]=-1; clusterNode9_[i]=-1;clusterNode10_[i]=-1;clusterNode11_[i]=-1;clusterNode12_[i]=-1;clusterNode13_[i]=-1;clusterNode14_[i]=-1;clusterNode15_[i]=-1;clusterNode16_[i]=-1;clusterNode17_[i]=-1;clusterNode18_[i]=-1;clusterNode19_[i]=-1;clusterNode20_[i]=-1;
	}
printf("\n-----Result of K-Medoids, we have some clusters: M1=%d; M2=%d; M3=%d; M4=%d; M5=%d; M6=%d; M7=%d; M8=%d; M9=%d; M10=%d; M11=%d; M12=%d; M13=%d; M14=%d; M15=%d; M16=%d; M17=%d; M18=%d; M19=%d; M20=%d>>>>>>>>>The total distance totalDist=%.2f,  totalDistmin=%.2f\n", CH1,CH2,CH3,CH4,CH5,CH6,CH7,CH8,CH9,CH10,CH11,CH12,CH13,CH14,CH15,CH16,CH17,CH18,CH19,CH20,totalDist, totalDistmin);

for (int i=0; i<nn_; i++) {printf("i=%d, \t%.8f  \t%.8f  \t%d \t%d \t Eres=%.6f \n",i, nodesX_[nodeTT_[i]],nodesY_[nodeTT_[i]], nodeTT_[i],clusterIDOK[nodeTT_[i]],currentE_[nodeTT_[i]]);}

  for (int iii=0;iii < nn_;iii++)   {
	 if (currentE_[nodeTT_[iii]]>0){
         	//printf(">>>>>>>>>>>>ClusterID=%d\n",ds.m_points[iii].clusterID);
		if(clusterIDOK[nodeTT_[iii]]==1){clusterNode1_[k1]=nodeTT_[iii]; k1++; }
		if(clusterIDOK[nodeTT_[iii]]==2){clusterNode2_[k2]=nodeTT_[iii];k2++;}	
		if(clusterIDOK[nodeTT_[iii]]==3){ clusterNode3_[k3]=nodeTT_[iii];k3++;}
		if(clusterIDOK[nodeTT_[iii]]==4){clusterNode4_[k4]=nodeTT_[iii];k4++;}
		if(clusterIDOK[nodeTT_[iii]]==5){clusterNode5_[k5]=nodeTT_[iii];k5++;}
		if(clusterIDOK[nodeTT_[iii]]==6){clusterNode6_[k6]=nodeTT_[iii];k6++;}
		if(clusterIDOK[nodeTT_[iii]]==7){ clusterNode7_[k7]=nodeTT_[iii];k7++;}
		if(clusterIDOK[nodeTT_[iii]]==8){clusterNode8_[k8]=nodeTT_[iii];k8++;}
		if(clusterIDOK[nodeTT_[iii]]==9){ clusterNode9_[k9]=nodeTT_[iii];k9++;}
		if(clusterIDOK[nodeTT_[iii]]==10){ clusterNode10_[k10]=nodeTT_[iii];k10++;}
		if(clusterIDOK[nodeTT_[iii]]==11){ clusterNode11_[k11]=nodeTT_[iii];k11++;}
		if(clusterIDOK[nodeTT_[iii]]==12){ clusterNode12_[k12]=nodeTT_[iii];k12++;}
		if(clusterIDOK[nodeTT_[iii]]==13){ clusterNode13_[k13]=nodeTT_[iii];k13++;}
		if(clusterIDOK[nodeTT_[iii]]==14){ clusterNode14_[k14]=nodeTT_[iii];k14++;}
		if(clusterIDOK[nodeTT_[iii]]==15){ clusterNode15_[k15]=nodeTT_[iii];k15++;}
		if(clusterIDOK[nodeTT_[iii]]==16){ clusterNode16_[k16]=nodeTT_[iii];k16++;}
		if(clusterIDOK[nodeTT_[iii]]==17){ clusterNode17_[k17]=nodeTT_[iii];k17++;}

  }}
//--------------------------------------------------------------------
		printf("\n-clusterNode1 M1=%d  %d (",CH1,k1);for (int i = 0; i < k1; i++) {printf("%d  ",clusterNode1_[i]);}
		printf("\n-clusterNode2 M2=%d  %d (",CH2,k2);for (int i = 0; i < k2; i++) {printf("%d  ",clusterNode2_[i]);}
		printf("\n-clusterNode3 M3=%d  %d (",CH3,k3);for (int i = 0; i < k3; i++) {printf("%d  ",clusterNode3_[i]);}
		printf("\n-clusterNode4 M4=%d  %d (",CH4,k4);for (int i = 0; i < k4; i++) { printf("%d  ",clusterNode4_[i]);}
		printf("\n-clusterNode5 M5=%d  %d (",CH5,k5);for (int i = 0; i < k5; i++) { printf("%d  ",clusterNode5_[i]);}
		printf("\n-clusterNode6 M6=%d  %d (",CH6,k6);for (int i = 0; i < k6; i++) { printf("%d  ",clusterNode6_[i]);}
		printf("\n-clusterNode7 M7=%d  %d (",CH7,k7);for (int i = 0; i < k7; i++) { printf("%d  ",clusterNode7_[i]);}
		printf("\n-clusterNode8 M8=%d  %d (",CH8,k8);for (int i = 0; i < k8; i++) { printf("%d  ",clusterNode8_[i]);}
		printf("\n-clusterNode9 M9= %d %d (",CH9,k9);for (int i = 0; i < k9; i++) { printf("%d  ",clusterNode9_[i]);}
		printf("\n-clusterNode10 M10=%d  %d (",CH10,k10);for (int i = 0; i < k10; i++) { printf("%d  ",clusterNode10_[i]);} 
		printf("\n-clusterNode11 M11=%d  %d (",CH11,k11);for (int i = 0; i < k11; i++) { printf("%d  ",clusterNode11_[i]);} 
		printf("\n-clusterNode12 M12=%d  %d (",CH12,k12);for (int i = 0; i < k12; i++) { printf("%d  ",clusterNode12_[i]);} 
		printf("\n-clusterNode13 M13=%d  %d (",CH13,k13);for (int i = 0; i < k13; i++) { printf("%d  ",clusterNode13_[i]);} 
		printf("\n-clusterNode14 M14=%d  %d (",CH14,k14);for (int i = 0; i < k14; i++) { printf("%d  ",clusterNode14_[i]);} 
		printf("\n-clusterNode15 M15=%d  %d (",CH15,k15);for (int i = 0; i < k15; i++) { printf("%d  ",clusterNode15_[i]);} 
		printf("\n-clusterNode16 M16=%d  %d (",CH16,k16);for (int i = 0; i < k16; i++) { printf("%d  ",clusterNode16_[i]);} 
		printf("\n-clusterNode17 M17=%d  %d (",CH17,k17);for (int i = 0; i < k17; i++) { printf("%d  ",clusterNode17_[i]);} //fflush(stdout);	
printf("\n++++++++++++End of find the optimal k, k=%d, ",k); for (int i = 1; i <= Mn; i++) {printf("%d:%.2f, ",i,totalDistmink[i]);}


///////---------->>>>>>>Balance the cluster size---------------------------

for (int i = 0; i <= 20; i++) {tk[i]=0; checkCB[i]=9;clusterNodeN_[i]=-1; } 
//for (int kk=1;kk<=k;kk++){

while (true){
tk[1]=k1;tk[2]=k2;tk[3]=k3;tk[4]=k4;tk[5]=k5;tk[6]=k6;tk[7]=k7;tk[8]=k8;tk[9]=k9;tk[10]=k10;tk[11]=k11;
Mn=0; aa=1;
for (int i=0;i<=k;i++){if (Mn<tk[i]){Mn=tk[i]; aa=i;}} printf("\nkk=%d,   k=%d, round=%d++++++Cluster has max number of node =%d, number=%d",kk,k,round,aa,tk[aa]);
//------------Balance the cluster size for ClusterMax

if ((aa==1)&&(checkCB[1]>0)){   while (k1>nk){ mindn=0.0; int aaa=0;   for (int a = 0; a<= 20; a++) {dn[a]=999999.9;}  //Check near Cluster 1
	for (int i=0;i<k1;i++){if (clusterNode1_[i]!=CH1){mindn=nodesDist_[clusterNode1_[i]][CH3]; //printf("\n++---Nut %d, cach CH1=%.2f",clusterNode1_[i],mindn);
			if (dn[3]>mindn){dn[3]=mindn;clusterNodeN_[3]=clusterNode1_[i];}
	}}  // printf("\n+++++++++++Node=%d, trong cum CH3 gan cum CH3 =%d nhat, co dist=%.2f", clusterNodeN_[3],CH1, dn[3]);
	for (int i=0;i<k1;i++){if (clusterNode1_[i]!=CH1){mindn=nodesDist_[clusterNode1_[i]][CH2]; 
			if (dn[2]>mindn){dn[2]=mindn;clusterNodeN_[2]=clusterNode1_[i];}
	}}   
	for (int i=0;i<k1;i++){if (clusterNode1_[i]!=CH1){mindn=nodesDist_[clusterNode1_[i]][CH4]; 
			if (dn[4]>mindn){dn[4]=mindn;clusterNodeN_[4]=clusterNode1_[i];}
	}}   
	for (int i=0;i<k1;i++){if (clusterNode1_[i]!=CH1){mindn=nodesDist_[clusterNode1_[i]][CH5]; 
			if (dn[5]>mindn){dn[5]=mindn;clusterNodeN_[5]=clusterNode1_[i];}
	}}   
	for (int i=0;i<k1;i++){if (clusterNode1_[i]!=CH1){mindn=nodesDist_[clusterNode1_[i]][CH6];
			if (dn[6]>mindn){dn[6]=mindn;clusterNodeN_[6]=clusterNode1_[i];}
	}}  
	for (int i=0;i<k1;i++){if (clusterNode1_[i]!=CH1){mindn=nodesDist_[clusterNode1_[i]][CH7]; 
			if (dn[7]>mindn){dn[7]=mindn;clusterNodeN_[7]=clusterNode1_[i];}
	}}   
	for (int i=0;i<k1;i++){if (clusterNode1_[i]!=CH1){mindn=nodesDist_[clusterNode1_[i]][CH8]; 
			if (dn[8]>mindn){dn[8]=mindn;clusterNodeN_[8]=clusterNode1_[i];}
	}}   
	for (int i=0;i<k1;i++){if (clusterNode1_[i]!=CH1){mindn=nodesDist_[clusterNode1_[i]][CH9]; 
			if (dn[9]>mindn){dn[9]=mindn;clusterNodeN_[9]=clusterNode1_[i];}
	}}   
	for (int i=0;i<k1;i++){if (clusterNode1_[i]!=CH1){mindn=nodesDist_[clusterNode1_[i]][CH10]; 
			if (dn[10]>mindn){dn[10]=mindn;clusterNodeN_[10]=clusterNode1_[i];}
	}}   
	//Choose cluater to join
	mindn=999999.9;int cc=0; Mn=-1; 
	for (int i=2;i<=k;i++){if ((mindn>dn[i])&&(checkCB[i]>0)) {mindn=dn[i];cc=i;Mn=clusterNodeN_[i];}}     //Cluster da xet khong the nhan
	clusterIDOK[Mn]=cc;  
	//printf("\nXet den kk=%d, aa=%d>>>>>> nut Mn= %d se gia nhap cum=%d,  distN=%.4f , clusterIDOK[%d]=%d, checkCB[1]=%d \n",kk,aa,Mn, cc, mindn,Mn,cc,checkCB[1]);
		//if(cc==1 && checkCB[1]>0 ){clusterNode1_[k1]=Mn;k1++; }
		if(cc==2 && checkCB[2]>0 ){clusterNode2_[k2]=Mn;k2++;}	
		if(cc==3 && checkCB[3]>0 ){clusterNode3_[k3]=Mn;k3++;}
		if(cc==4 && checkCB[4]>0){clusterNode4_[k4]=Mn;k4++;}
		if(cc==5 && checkCB[5]>0){clusterNode5_[k5]=Mn;k5++;}
		if(cc==6 && checkCB[6]>0){clusterNode6_[k6]=Mn;k6++;}
		if(cc==7 && checkCB[7]>0){clusterNode7_[k7]=Mn;k7++;}
		if(cc==8 && checkCB[8]>0){clusterNode8_[k8]=Mn;k8++;}
		if(cc==9 && checkCB[9]>0){clusterNode9_[k9]=Mn;k9++;}
		if(cc==10 && checkCB[10]>0){ clusterNode10_[k10]=Mn;k10++;}
	//Delete in old cluster 1
		for(int h=0;h<k1;h++){if (clusterNode1_[h]==Mn){aaa=h;h=k1;}}
			k1=k1-1;  
		 for (int i=aaa;i<k1;i++){clusterNode1_[i]= clusterNode1_[i+1];};
	 if (k1==nk){break;}   // for 100n, 5 clusters
	// if (k1==nk || k1==nk+1 || k1==nk-1){break;}    //for 200n , 9 clusters 
      } //End of while

    checkCB[1]=-9;
//--------------------------------------------------------------------

printf("((((Sau khi can bang cum =1, ta co: checkCB[1]=%d\n",checkCB[1]);
		printf("\n-clusterNode1 CH1=%d  %d (",CH1,k1);for (int i = 0; i < k1; i++) {printf("%d  ",clusterNode1_[i]);}
		printf("\n-clusterNode2 CH2=%d  %d (",CH2,k2);for (int i = 0; i < k2; i++) {printf("%d  ",clusterNode2_[i]);}
		printf("\n-clusterNode3 CH3=%d  %d (",CH3,k3);for (int i = 0; i < k3; i++) {printf("%d  ",clusterNode3_[i]);}
		printf("\n-clusterNode4 CH4=%d  %d (",CH4,k4);for (int i = 0; i < k4; i++) { printf("%d  ",clusterNode4_[i]);}
		printf("\n-clusterNode5 CH5=%d  %d (",CH5,k5);for (int i = 0; i < k5; i++) { printf("%d  ",clusterNode5_[i]);}
		printf("\n-clusterNode6 CH6=%d  %d (",CH6,k6);for (int i = 0; i < k6; i++) { printf("%d  ",clusterNode6_[i]);}
		printf("\n-clusterNode7 CH7=%d  %d (",CH7,k7);for (int i = 0; i < k7; i++) { printf("%d  ",clusterNode7_[i]);}
		printf("\n-clusterNode8 CH8=%d  %d (",CH8,k8);for (int i = 0; i < k8; i++) { printf("%d  ",clusterNode8_[i]);}
		printf("\n-clusterNode9 CH9= %d %d (",CH9,k9);for (int i = 0; i < k9; i++) { printf("%d  ",clusterNode9_[i]);}
		printf("\n-clusterNode10 CH10=%d  %d (",CH10,k10);for (int i = 0; i < k10; i++) { printf("%d  ",clusterNode10_[i]);} 
		printf("\n-clusterNode11 CH11=%d  %d (",CH11,k11);for (int i = 0; i < k11; i++) { printf("%d  ",clusterNode11_[i]);} 
		printf("\n-clusterNode12 CH12=%d  %d (",CH12,k12);for (int i = 0; i < k12; i++) { printf("%d  ",clusterNode12_[i]);} 
		printf("\n-clusterNode13 CH13=%d  %d (",CH13,k13);for (int i = 0; i < k13; i++) { printf("%d  ",clusterNode13_[i]);} 
		printf("\n-clusterNode14 CH14=%d  %d (",CH14,k14);for (int i = 0; i < k14; i++) { printf("%d  ",clusterNode14_[i]);} 
		printf("\n-clusterNode15 CH15=%d  %d (",CH15,k15);for (int i = 0; i < k15; i++) { printf("%d  ",clusterNode15_[i]);} 
		printf("\n-clusterNode16 CH16=%d  %d (",CH16,k16);for (int i = 0; i < k16; i++) { printf("%d  ",clusterNode16_[i]);} 
		printf("\n-clusterNode17 CH17=%d  %d (",CH17,k17);for (int i = 0; i < k17; i++) { printf("%d  ",clusterNode17_[i]);} fflush(stdout);
	
for (int i=0; i<nn_; i++) {printf("i=%d, \t%.8f  \t%.8f  \t%d \t%d \t Eres=%.6f \n",i, nodesX_[nodeTT_[i]],nodesY_[nodeTT_[i]], nodeTT_[i],clusterIDOK[nodeTT_[i]],currentE_[nodeTT_[i]]);}



} //end if aa ==1-----------------------------------------------------------------------------------------

if ((aa==2)&&(checkCB[2]>0)){  while (k2>nk){ mindn=0.0; int aaa=0;   for (int a = 0; a<= 20; a++) {dn[a]=999999.9;}  //Check near Cluster 1
	for (int i=0;i<k2;i++){if (clusterNode2_[i]!=CH2){mindn=nodesDist_[clusterNode2_[i]][CH1]; //printf("\n++---Nut %d, cach CH1=%.2f",clusterNode2_[i],mindn);
			if (dn[1]>mindn){dn[1]=mindn;clusterNodeN_[1]=clusterNode2_[i];}
	}}   //printf("\n+++++++++++Node=%d, trong cum CH2 gan cum CH1 =%d nhat, co dist=%.2f", clusterNodeN_[1],CH1, dn[1]);
	for (int i=0;i<k2;i++){if (clusterNode2_[i]!=CH2){mindn=nodesDist_[clusterNode2_[i]][CH3]; 
			if (dn[3]>mindn){dn[3]=mindn;clusterNodeN_[3]=clusterNode2_[i];}
	}}   
	for (int i=0;i<k2;i++){if (clusterNode2_[i]!=CH2){mindn=nodesDist_[clusterNode2_[i]][CH4]; 
			if (dn[4]>mindn){dn[4]=mindn;clusterNodeN_[4]=clusterNode2_[i];}
	}}   
	for (int i=0;i<k2;i++){if (clusterNode2_[i]!=CH2){mindn=nodesDist_[clusterNode2_[i]][CH5]; 
			if (dn[5]>mindn){dn[5]=mindn;clusterNodeN_[5]=clusterNode2_[i];}
	}}   
	for (int i=0;i<k2;i++){if (clusterNode2_[i]!=CH2){mindn=nodesDist_[clusterNode2_[i]][CH6];
			if (dn[6]>mindn){dn[6]=mindn;clusterNodeN_[6]=clusterNode2_[i];}
	}}  
	for (int i=0;i<k2;i++){if (clusterNode2_[i]!=CH2){mindn=nodesDist_[clusterNode2_[i]][CH7]; 
			if (dn[7]>mindn){dn[7]=mindn;clusterNodeN_[7]=clusterNode2_[i];}
	}}   
	for (int i=0;i<k2;i++){if (clusterNode2_[i]!=CH2){mindn=nodesDist_[clusterNode2_[i]][CH8]; 
			if (dn[8]>mindn){dn[8]=mindn;clusterNodeN_[8]=clusterNode2_[i];}
	}}   
	for (int i=0;i<k2;i++){if (clusterNode2_[i]!=CH2){mindn=nodesDist_[clusterNode2_[i]][CH9]; 
			if (dn[9]>mindn){dn[9]=mindn;clusterNodeN_[9]=clusterNode2_[i];}
	}}   
	for (int i=0;i<k2;i++){if (clusterNode2_[i]!=CH2){mindn=nodesDist_[clusterNode2_[i]][CH10]; 
			if (dn[10]>mindn){dn[10]=mindn;clusterNodeN_[10]=clusterNode2_[i];}
	}}   
	//Choose cluater to join
	mindn=999999.9;int cc=0; Mn=-1; 
	for (int i=1;i<=k;i++){if ((mindn>dn[i])&&(checkCB[i]>0)) {mindn=dn[i];cc=i;Mn=clusterNodeN_[i];}}     //Cluster da xet khong the nhan
	clusterIDOK[Mn]=cc;  
//	printf("\nXet den kk=%d, aa=%d>>>>>> nut Mn= %d se gia nhap cum=%d distN=%.4f , clusterIDOK[%d]=%d, checkCB[2]=%d \n",kk,aa,Mn, cc, mindn,Mn,cc,checkCB[2]);
		if(cc==1 && checkCB[1]>0 ){clusterNode1_[k1]=Mn;k1++; }
		//if(cc==2 && checkCB[2]>0 ){clusterNode2_[k2]=Mn;k2++;}	
		if(cc==3 && checkCB[3]>0 ){clusterNode3_[k3]=Mn;k3++;}
		if(cc==4 && checkCB[4]>0){clusterNode4_[k4]=Mn;k4++;}
		if(cc==5 && checkCB[5]>0){clusterNode5_[k5]=Mn;k5++;}
		if(cc==6 && checkCB[6]>0){clusterNode6_[k6]=Mn;k6++;}
		if(cc==7 && checkCB[7]>0){clusterNode7_[k7]=Mn;k7++;}
		if(cc==8 && checkCB[8]>0){clusterNode8_[k8]=Mn;k8++;}
		if(cc==9 && checkCB[9]>0){clusterNode9_[k9]=Mn;k9++;}
		if(cc==10 && checkCB[10]>0){ clusterNode10_[k10]=Mn;k10++;}
	//Delete in old cluster 3
		for(int h=0;h<k2;h++){if (clusterNode2_[h]==Mn){aaa=h;h=k2;}}
			k2=k2-1;  
		 for (int i=aaa;i<k2;i++){clusterNode2_[i]= clusterNode2_[i+1];};
	 if (k2==nk){break;}   // for 100n, 5 clusters
	// if (k2==nk || k2==nk+1 || k2==nk-1){break;}    //for 200n , 9 clusters 
      } //End of while

    checkCB[2]=-9;
//--------------------------------------------------------------------
printf("((((Sau khi can bang cum =2, ta co: checkCB[2]=%d\n",checkCB[2]);
		printf("\n-clusterNode1 CH1=%d  %d (",CH1,k1);for (int i = 0; i < k1; i++) {printf("%d  ",clusterNode1_[i]);}
		printf("\n-clusterNode2 CH2=%d  %d (",CH2,k2);for (int i = 0; i < k2; i++) {printf("%d  ",clusterNode2_[i]);}
		printf("\n-clusterNode3 CH3=%d  %d (",CH3,k3);for (int i = 0; i < k3; i++) {printf("%d  ",clusterNode3_[i]);}
		printf("\n-clusterNode4 CH4=%d  %d (",CH4,k4);for (int i = 0; i < k4; i++) { printf("%d  ",clusterNode4_[i]);}
		printf("\n-clusterNode5 CH5=%d  %d (",CH5,k5);for (int i = 0; i < k5; i++) { printf("%d  ",clusterNode5_[i]);}
		printf("\n-clusterNode6 CH6=%d  %d (",CH6,k6);for (int i = 0; i < k6; i++) { printf("%d  ",clusterNode6_[i]);}
		printf("\n-clusterNode7 CH7=%d  %d (",CH7,k7);for (int i = 0; i < k7; i++) { printf("%d  ",clusterNode7_[i]);}
		printf("\n-clusterNode8 CH8=%d  %d (",CH8,k8);for (int i = 0; i < k8; i++) { printf("%d  ",clusterNode8_[i]);}
		printf("\n-clusterNode9 CH9= %d %d (",CH9,k9);for (int i = 0; i < k9; i++) { printf("%d  ",clusterNode9_[i]);}
		printf("\n-clusterNode10 CH10=%d  %d (",CH10,k10);for (int i = 0; i < k10; i++) { printf("%d  ",clusterNode10_[i]);} 
		printf("\n-clusterNode11 CH11=%d  %d (",CH11,k11);for (int i = 0; i < k11; i++) { printf("%d  ",clusterNode11_[i]);} 
		printf("\n-clusterNode12 CH12=%d  %d (",CH12,k12);for (int i = 0; i < k12; i++) { printf("%d  ",clusterNode12_[i]);} 
		printf("\n-clusterNode13 CH13=%d  %d (",CH13,k13);for (int i = 0; i < k13; i++) { printf("%d  ",clusterNode13_[i]);} 
		printf("\n-clusterNode14 CH14=%d  %d (",CH14,k14);for (int i = 0; i < k14; i++) { printf("%d  ",clusterNode14_[i]);} 
		printf("\n-clusterNode15 CH15=%d  %d (",CH15,k15);for (int i = 0; i < k15; i++) { printf("%d  ",clusterNode15_[i]);} 
		printf("\n-clusterNode16 CH16=%d  %d (",CH16,k16);for (int i = 0; i < k16; i++) { printf("%d  ",clusterNode16_[i]);} 
		printf("\n-clusterNode17 CH17=%d  %d (",CH17,k17);for (int i = 0; i < k17; i++) { printf("%d  ",clusterNode17_[i]);} fflush(stdout);
	
for (int i=0; i<nn_; i++) {printf("i=%d, \t%.8f  \t%.8f  \t%d \t%d \t Eres=%.6f \n",i, nodesX_[nodeTT_[i]],nodesY_[nodeTT_[i]], nodeTT_[i],clusterIDOK[nodeTT_[i]],currentE_[nodeTT_[i]]);}


} //end if aa ==2-----------------------------------------------------------------------------------------

if ((aa==3)&&(checkCB[3]>0)){   while (k3>nk){ mindn=0.0; int aaa=0;   for (int a = 0; a<= 20; a++) {dn[a]=999999.9;}  //Check near Cluster 1
	for (int i=0;i<k3;i++){if (clusterNode3_[i]!=CH3){mindn=nodesDist_[clusterNode3_[i]][CH1]; //printf("\n++---Nut %d, cach CH1=%.2f",clusterNode3_[i],mindn);
			if (dn[1]>mindn){dn[1]=mindn;clusterNodeN_[1]=clusterNode3_[i];}
	}}//   printf("\n+++++++++++Node=%d, trong cum CH3 gan cum CH1 =%d nhat, co dist=%.2f", clusterNodeN_[1],CH1, dn[1]);
	for (int i=0;i<k3;i++){if (clusterNode3_[i]!=CH3){mindn=nodesDist_[clusterNode3_[i]][CH2]; 
			if (dn[2]>mindn){dn[2]=mindn;clusterNodeN_[2]=clusterNode3_[i];}
	}}   
	for (int i=0;i<k3;i++){if (clusterNode3_[i]!=CH3){mindn=nodesDist_[clusterNode3_[i]][CH4]; 
			if (dn[4]>mindn){dn[4]=mindn;clusterNodeN_[4]=clusterNode3_[i];}
	}}   
	for (int i=0;i<k3;i++){if (clusterNode3_[i]!=CH3){mindn=nodesDist_[clusterNode3_[i]][CH5]; 
			if (dn[5]>mindn){dn[5]=mindn;clusterNodeN_[5]=clusterNode3_[i];}
	}}   
	for (int i=0;i<k3;i++){if (clusterNode3_[i]!=CH3){mindn=nodesDist_[clusterNode3_[i]][CH6];
			if (dn[6]>mindn){dn[6]=mindn;clusterNodeN_[6]=clusterNode3_[i];}
	}}  
	for (int i=0;i<k3;i++){if (clusterNode3_[i]!=CH3){mindn=nodesDist_[clusterNode3_[i]][CH7]; 
			if (dn[7]>mindn){dn[7]=mindn;clusterNodeN_[7]=clusterNode3_[i];}
	}}   
	for (int i=0;i<k3;i++){if (clusterNode3_[i]!=CH3){mindn=nodesDist_[clusterNode3_[i]][CH8]; 
			if (dn[8]>mindn){dn[8]=mindn;clusterNodeN_[8]=clusterNode3_[i];}
	}}   
	for (int i=0;i<k3;i++){if (clusterNode3_[i]!=CH3){mindn=nodesDist_[clusterNode3_[i]][CH9]; 
			if (dn[9]>mindn){dn[9]=mindn;clusterNodeN_[9]=clusterNode3_[i];}
	}}   
	for (int i=0;i<k3;i++){if (clusterNode3_[i]!=CH3){mindn=nodesDist_[clusterNode3_[i]][CH10]; 
			if (dn[10]>mindn){dn[10]=mindn;clusterNodeN_[10]=clusterNode3_[i];}
	}}   
	//Choose cluater to join
	mindn=999999.9;int cc=0; Mn=-1; 
	for (int i=1;i<=k;i++){if ((mindn>dn[i])&&(checkCB[i]>0)) {mindn=dn[i];cc=i;Mn=clusterNodeN_[i];}}     //Cluster da xet khong the nhan
	clusterIDOK[Mn]=cc;  
//	printf("\nXet den kk=%d, aa=%d>>>>>> nut Mn= %d se gia nhap cum=%d distN=%.4f , clusterIDOK[%d]=%d, checkCB[3]=%d \n",kk,aa,Mn, cc, mindn,Mn,cc,checkCB[3]);
		if(cc==1 && checkCB[1]>0 ){clusterNode1_[k1]=Mn;k1++; }
		if(cc==2 && checkCB[2]>0 ){clusterNode2_[k2]=Mn;k2++;}	
		//if(cc==3 && checkCB[3]>0 ){clusterNode3_[k3]=Mn;k3++;}
		if(cc==4 && checkCB[4]>0){clusterNode4_[k4]=Mn;k4++;}
		if(cc==5 && checkCB[5]>0){clusterNode5_[k5]=Mn;k5++;}
		if(cc==6 && checkCB[6]>0){clusterNode6_[k6]=Mn;k6++;}
		if(cc==7 && checkCB[7]>0){clusterNode7_[k7]=Mn;k7++;}
		if(cc==8 && checkCB[8]>0){clusterNode8_[k8]=Mn;k8++;}
		if(cc==9 && checkCB[9]>0){clusterNode9_[k9]=Mn;k9++;}
		if(cc==10 && checkCB[10]>0){ clusterNode10_[k10]=Mn;k10++;}
	//Delete in old cluster 3
		for(int h=0;h<k3;h++){if (clusterNode3_[h]==Mn){aaa=h;h=k3;}}
			k3=k3-1;  
		 for (int i=aaa;i<k3;i++){clusterNode3_[i]= clusterNode3_[i+1];};
	 if (k3==nk){break;}    //for 100n, 5 clusters
//	 if (k3==nk || k3==nk+1 || k3==nk-1){break;}    //for 200n , 9 clusters 
      } //End of while

    checkCB[3]=-9;
//--------------------------------------------------------------------
printf("((((Sau khi can bang cum =3, ta co: checkCB[3]=%d\n",checkCB[3]);
		printf("\n-clusterNode1 CH1=%d  %d (",CH1,k1);for (int i = 0; i < k1; i++) {printf("%d  ",clusterNode1_[i]);}
		printf("\n-clusterNode2 CH2=%d  %d (",CH2,k2);for (int i = 0; i < k2; i++) {printf("%d  ",clusterNode2_[i]);}
		printf("\n-clusterNode3 CH3=%d  %d (",CH3,k3);for (int i = 0; i < k3; i++) {printf("%d  ",clusterNode3_[i]);}
		printf("\n-clusterNode4 CH4=%d  %d (",CH4,k4);for (int i = 0; i < k4; i++) { printf("%d  ",clusterNode4_[i]);}
		printf("\n-clusterNode5 CH5=%d  %d (",CH5,k5);for (int i = 0; i < k5; i++) { printf("%d  ",clusterNode5_[i]);}
		printf("\n-clusterNode6 CH6=%d  %d (",CH6,k6);for (int i = 0; i < k6; i++) { printf("%d  ",clusterNode6_[i]);}
		printf("\n-clusterNode7 CH7=%d  %d (",CH7,k7);for (int i = 0; i < k7; i++) { printf("%d  ",clusterNode7_[i]);}
		printf("\n-clusterNode8 CH8=%d  %d (",CH8,k8);for (int i = 0; i < k8; i++) { printf("%d  ",clusterNode8_[i]);}
		printf("\n-clusterNode9 CH9= %d %d (",CH9,k9);for (int i = 0; i < k9; i++) { printf("%d  ",clusterNode9_[i]);}
		printf("\n-clusterNode10 CH10=%d  %d (",CH10,k10);for (int i = 0; i < k10; i++) { printf("%d  ",clusterNode10_[i]);} 
		printf("\n-clusterNode11 CH11=%d  %d (",CH11,k11);for (int i = 0; i < k11; i++) { printf("%d  ",clusterNode11_[i]);} 
		printf("\n-clusterNode12 CH12=%d  %d (",CH12,k12);for (int i = 0; i < k12; i++) { printf("%d  ",clusterNode12_[i]);} 
		printf("\n-clusterNode13 CH13=%d  %d (",CH13,k13);for (int i = 0; i < k13; i++) { printf("%d  ",clusterNode13_[i]);} 
		printf("\n-clusterNode14 CH14=%d  %d (",CH14,k14);for (int i = 0; i < k14; i++) { printf("%d  ",clusterNode14_[i]);} 
		printf("\n-clusterNode15 CH15=%d  %d (",CH15,k15);for (int i = 0; i < k15; i++) { printf("%d  ",clusterNode15_[i]);} 
		printf("\n-clusterNode16 CH16=%d  %d (",CH16,k16);for (int i = 0; i < k16; i++) { printf("%d  ",clusterNode16_[i]);} 
		printf("\n-clusterNode17 CH17=%d  %d (",CH17,k17);for (int i = 0; i < k17; i++) { printf("%d  ",clusterNode17_[i]);} fflush(stdout);
	
for (int i=0; i<nn_; i++) {printf("i=%d, \t%.8f  \t%.8f  \t%d \t%d \t Eres=%.6f \n",i, nodesX_[nodeTT_[i]],nodesY_[nodeTT_[i]], nodeTT_[i],clusterIDOK[nodeTT_[i]],currentE_[nodeTT_[i]]);}


} //end if aa ==3-----------------------------------------------------------------------------------------


if ((aa==4)&&(checkCB[4]>0)){   while (k4>nk){ mindn=0.0; int aaa=0;   for (int a = 0; a<= 20; a++) {dn[a]=999999.9;}  //Check near Cluster 1
	for (int i=0;i<k4;i++){if (clusterNode4_[i]!=CH4){mindn=nodesDist_[clusterNode4_[i]][CH1]; //printf("\n++---Nut %d, cach CH1=%.4f",clusterNode4_[i],mindn);
			if (dn[1]>mindn){dn[1]=mindn;clusterNodeN_[1]=clusterNode4_[i];}
	}}   //printf("\n+++++++++++Node=%d, trong cum CH4 gan cum CH1 =%d nhat, co dist=%.2f", clusterNodeN_[1],CH1, dn[1]);
	for (int i=0;i<k4;i++){if (clusterNode4_[i]!=CH4){mindn=nodesDist_[clusterNode4_[i]][CH3]; 
			if (dn[3]>mindn){dn[3]=mindn;clusterNodeN_[3]=clusterNode4_[i];}
	}}   
	for (int i=0;i<k4;i++){if (clusterNode4_[i]!=CH4){mindn=nodesDist_[clusterNode4_[i]][CH2]; 
			if (dn[2]>mindn){dn[2]=mindn;clusterNodeN_[2]=clusterNode4_[i];}
	}}   
	for (int i=0;i<k4;i++){if (clusterNode4_[i]!=CH4){mindn=nodesDist_[clusterNode4_[i]][CH5]; 
			if (dn[5]>mindn){dn[5]=mindn;clusterNodeN_[5]=clusterNode4_[i];}
	}}   
	for (int i=0;i<k4;i++){if (clusterNode4_[i]!=CH4){mindn=nodesDist_[clusterNode4_[i]][CH6];
			if (dn[6]>mindn){dn[6]=mindn;clusterNodeN_[6]=clusterNode4_[i];}
	}}  
	for (int i=0;i<k4;i++){if (clusterNode4_[i]!=CH4){mindn=nodesDist_[clusterNode4_[i]][CH7]; 
			if (dn[7]>mindn){dn[7]=mindn;clusterNodeN_[7]=clusterNode4_[i];}
	}}   
	for (int i=0;i<k4;i++){if (clusterNode4_[i]!=CH4){mindn=nodesDist_[clusterNode4_[i]][CH8]; 
			if (dn[8]>mindn){dn[8]=mindn;clusterNodeN_[8]=clusterNode4_[i];}
	}}   
	for (int i=0;i<k4;i++){if (clusterNode4_[i]!=CH4){mindn=nodesDist_[clusterNode4_[i]][CH9]; 
			if (dn[9]>mindn){dn[9]=mindn;clusterNodeN_[9]=clusterNode4_[i];}
	}}   
	for (int i=0;i<k4;i++){if (clusterNode4_[i]!=CH4){mindn=nodesDist_[clusterNode4_[i]][CH10]; 
			if (dn[10]>mindn){dn[10]=mindn;clusterNodeN_[10]=clusterNode4_[i];}
	}}   
	//Choose cluater to join
	mindn=999999.9;int cc=0; Mn=-1; 
	for (int i=1;i<=k;i++){if ((mindn>dn[i])&&(checkCB[i]>0)) {mindn=dn[i];cc=i;Mn=clusterNodeN_[i];}}     //Cluster da xet khong the nhan
	clusterIDOK[Mn]=cc;  
	//printf("\nXet den kk=%d, aa=%d>>>>>> nut Mn= %d se gia nhap cum=%d distN=%.4f , clusterIDOK[%d]=%d, checkCB[4]=%d \n",kk,aa,Mn, cc, mindn,Mn,cc,checkCB[4]);
		if(cc==1 && checkCB[1]>0 ){clusterNode1_[k1]=Mn;k1++; }
		if(cc==2 && checkCB[2]>0 ){clusterNode2_[k2]=Mn;k2++;}	
		if(cc==3 && checkCB[3]>0 ){clusterNode3_[k3]=Mn;k3++;}
		//if(cc==4 && checkCB[4]>0){clusterNode4_[k4]=Mn;k4++;}
		if(cc==5 && checkCB[5]>0){clusterNode5_[k5]=Mn;k5++;}
		if(cc==6 && checkCB[6]>0){clusterNode6_[k6]=Mn;k6++;}
		if(cc==7 && checkCB[7]>0){clusterNode7_[k7]=Mn;k7++;}
		if(cc==8 && checkCB[8]>0){clusterNode8_[k8]=Mn;k8++;}
		if(cc==9 && checkCB[9]>0){clusterNode9_[k9]=Mn;k9++;}
		if(cc==10 && checkCB[10]>0){ clusterNode10_[k10]=Mn;k10++;}
	//Delete in old cluster 4
		for(int h=0;h<k4;h++){if (clusterNode4_[h]==Mn){aaa=h;h=k4;}}
			k4=k4-1;  
		 for (int i=aaa;i<k4;i++){clusterNode4_[i]= clusterNode4_[i+1];};
	 if (k4==nk){break;}   // for 100n, 5 clusters
	// if (k4==nk || k4==nk+1 || k4==nk-1){break;}    //for 200n , 9 clusters 
      } //End of while

    checkCB[4]=-9;
//--------------------------------------------------------------------
printf("((((Sau khi can bang cum =4, ta co: checkCB[4]=%d\n",checkCB[4]);
		printf("\n-clusterNode1 CH1=%d  %d (",CH1,k1);for (int i = 0; i < k1; i++) {printf("%d  ",clusterNode1_[i]);}
		printf("\n-clusterNode2 CH2=%d  %d (",CH2,k2);for (int i = 0; i < k2; i++) {printf("%d  ",clusterNode2_[i]);}
		printf("\n-clusterNode3 CH3=%d  %d (",CH3,k3);for (int i = 0; i < k3; i++) {printf("%d  ",clusterNode3_[i]);}
		printf("\n-clusterNode4 CH4=%d  %d (",CH4,k4);for (int i = 0; i < k4; i++) { printf("%d  ",clusterNode4_[i]);}
		printf("\n-clusterNode5 CH5=%d  %d (",CH5,k5);for (int i = 0; i < k5; i++) { printf("%d  ",clusterNode5_[i]);}
		printf("\n-clusterNode6 CH6=%d  %d (",CH6,k6);for (int i = 0; i < k6; i++) { printf("%d  ",clusterNode6_[i]);}
		printf("\n-clusterNode7 CH7=%d  %d (",CH7,k7);for (int i = 0; i < k7; i++) { printf("%d  ",clusterNode7_[i]);}
		printf("\n-clusterNode8 CH8=%d  %d (",CH8,k8);for (int i = 0; i < k8; i++) { printf("%d  ",clusterNode8_[i]);}
		printf("\n-clusterNode9 CH9= %d %d (",CH9,k9);for (int i = 0; i < k9; i++) { printf("%d  ",clusterNode9_[i]);}
		printf("\n-clusterNode10 CH10=%d  %d (",CH10,k10);for (int i = 0; i < k10; i++) { printf("%d  ",clusterNode10_[i]);} 
		printf("\n-clusterNode11 CH11=%d  %d (",CH11,k11);for (int i = 0; i < k11; i++) { printf("%d  ",clusterNode11_[i]);} 
		printf("\n-clusterNode12 CH12=%d  %d (",CH12,k12);for (int i = 0; i < k12; i++) { printf("%d  ",clusterNode12_[i]);} 
		printf("\n-clusterNode13 CH13=%d  %d (",CH13,k13);for (int i = 0; i < k13; i++) { printf("%d  ",clusterNode13_[i]);} 
		printf("\n-clusterNode14 CH14=%d  %d (",CH14,k14);for (int i = 0; i < k14; i++) { printf("%d  ",clusterNode14_[i]);} 
		printf("\n-clusterNode15 CH15=%d  %d (",CH15,k15);for (int i = 0; i < k15; i++) { printf("%d  ",clusterNode15_[i]);} 
		printf("\n-clusterNode16 CH16=%d  %d (",CH16,k16);for (int i = 0; i < k16; i++) { printf("%d  ",clusterNode16_[i]);} 
		printf("\n-clusterNode17 CH17=%d  %d (",CH17,k17);for (int i = 0; i < k17; i++) { printf("%d  ",clusterNode17_[i]);} fflush(stdout);
	
for (int i=0; i<nn_; i++) {printf("i=%d, \t%.8f  \t%.8f  \t%d \t%d \t Eres=%.6f \n",i, nodesX_[nodeTT_[i]],nodesY_[nodeTT_[i]], nodeTT_[i],clusterIDOK[nodeTT_[i]],currentE_[nodeTT_[i]]);}

} //end if aa ==4-----------------------------------------------------------------------------------------

if ((aa==5)&&(checkCB[5]>0)){   while (k5>nk){ mindn=0.0; int aaa=0;   for (int a = 0; a<= 20; a++) {dn[a]=999999.9;}  //Check near Cluster 1
	for (int i=0;i<k5;i++){if (clusterNode5_[i]!=CH5){mindn=nodesDist_[clusterNode5_[i]][CH1]; //printf("\n++---Nut %d, cach CH1=%.2f",clusterNode5_[i],mindn);
			if (dn[1]>mindn){dn[1]=mindn;clusterNodeN_[1]=clusterNode5_[i];}
	}}   //printf("\n+++++++++++Node=%d, trong cum CH5 gan cum CH1 =%d nhat, co dist=%.2f", clusterNodeN_[1],CH1, dn[1]);
	for (int i=0;i<k5;i++){if (clusterNode5_[i]!=CH5){mindn=nodesDist_[clusterNode5_[i]][CH2]; 
			if (dn[2]>mindn){dn[2]=mindn;clusterNodeN_[2]=clusterNode5_[i];}
	}}   //printf("\n+++++++++++Node=%d, trong cum CH5 gan cum CH2 =%d nhat, co dist=%.2f", clusterNodeN_[2],CH2, dn[2]);
	for (int i=0;i<k5;i++){if (clusterNode5_[i]!=CH5){mindn=nodesDist_[clusterNode5_[i]][CH4]; 
			if (dn[4]>mindn){dn[4]=mindn;clusterNodeN_[4]=clusterNode5_[i];}
	}}   //printf("\n+++++++++++Node=%d, trong cum CH5 gan cum CH3 =%d nhat, co dist=%.2f", clusterNodeN_[4],CH3, dn[4]);
	for (int i=0;i<k5;i++){if (clusterNode5_[i]!=CH5){mindn=nodesDist_[clusterNode5_[i]][CH3]; 
			if (dn[3]>mindn){dn[3]=mindn;clusterNodeN_[3]=clusterNode5_[i];}
	}}  // printf("\n+++++++++++Node=%d, trong cum CH5 gan cum CH4 =%d nhat, co dist=%.2f", clusterNodeN_[3],CH4, dn[3]);
	for (int i=0;i<k5;i++){if (clusterNode5_[i]!=CH5){mindn=nodesDist_[clusterNode5_[i]][CH6];
			if (dn[6]>mindn){dn[6]=mindn;clusterNodeN_[6]=clusterNode5_[i];}
	}} // printf("\n+++++++++++Node=%d, trong cum CH5 gan cum CH6 =%d nhat, co dist=%.2f", clusterNodeN_[6],CH6, dn[6]);
	for (int i=0;i<k5;i++){if (clusterNode5_[i]!=CH5){mindn=nodesDist_[clusterNode5_[i]][CH7]; 
			if (dn[7]>mindn){dn[7]=mindn;clusterNodeN_[7]=clusterNode5_[i];}
	}}   //printf("\n+++++++++++Node=%d, trong cum CH5 gan cum CH7 =%d nhat, co dist=%.2f", clusterNodeN_[7],CH7, dn[7]);
	for (int i=0;i<k5;i++){if (clusterNode5_[i]!=CH5){mindn=nodesDist_[clusterNode5_[i]][CH8]; 
			if (dn[8]>mindn){dn[8]=mindn;clusterNodeN_[8]=clusterNode5_[i];}
	}}   //printf("\n+++++++++++Node=%d, trong cum CH5 gan cum CH8 =%d nhat, co dist=%.2f", clusterNodeN_[8],CH8, dn[8]);
	for (int i=0;i<k5;i++){if (clusterNode5_[i]!=CH5){mindn=nodesDist_[clusterNode5_[i]][CH9]; 
			if (dn[9]>mindn){dn[9]=mindn;clusterNodeN_[9]=clusterNode5_[i];}
	}}   //printf("\n+++++++++++Node=%d, trong cum CH5 gan cum CH9 =%d nhat, co dist=%.2f", clusterNodeN_[9],CH9, dn[9]);
	for (int i=0;i<k5;i++){if (clusterNode5_[i]!=CH5){mindn=nodesDist_[clusterNode5_[i]][CH10]; 
			if (dn[10]>mindn){dn[10]=mindn;clusterNodeN_[10]=clusterNode5_[i];}
	}}   

	//for (int i=1;i<=k;i++){printf("\n---------dn[%d]=%.2f, node=%d",i,dn[i],clusterNodeN_[i]);}     //Cluster da xet khong the nhan

	//Choose cluater to join
	mindn=999999.9;int cc=0; Mn=-1; 
	for (int i=1;i<=k;i++){if ((mindn>dn[i])&&(checkCB[i]>0)) {mindn=dn[i];cc=i;Mn=clusterNodeN_[i];}}     //Cluster da xet khong the nhan
	clusterIDOK[Mn]=cc;  
//	printf("\nXet den kk=%d, aa=%d>>>>>> nut Mn= %d se gia nhap cum=%d distN=%.4f , clusterIDOK[%d]=%d, checkCB[5]=%d \n",kk,aa,Mn, cc, mindn,Mn,cc,checkCB[5]);
		if(cc==1 && checkCB[1]>0 ){clusterNode1_[k1]=Mn;k1++; }
		if(cc==2 && checkCB[2]>0 ){clusterNode2_[k2]=Mn;k2++;}	
		if(cc==3 && checkCB[3]>0 ){clusterNode3_[k3]=Mn;k3++;}
		if(cc==4 && checkCB[4]>0){clusterNode4_[k4]=Mn;k4++;}
		//if(cc==5 && checkCB[5]>0){clusterNode5_[k5]=Mn;k5++;}
		if(cc==6 && checkCB[6]>0){clusterNode6_[k6]=Mn;k6++;}
		if(cc==7 && checkCB[7]>0){clusterNode7_[k7]=Mn;k7++;}
		if(cc==8 && checkCB[8]>0){clusterNode8_[k8]=Mn;k8++;}
		if(cc==9 && checkCB[9]>0){clusterNode9_[k9]=Mn;k9++;}
		if(cc==10 && checkCB[10]>0){ clusterNode10_[k10]=Mn;k10++;}
	//Delete in old cluster 5
		for(int h=0;h<k5;h++){if (clusterNode5_[h]==Mn){aaa=h;h=k5;}}
			k5=k5-1;  
		 for (int i=aaa;i<k5;i++){clusterNode5_[i]= clusterNode5_[i+1];};
//printf("-----------Cum 5 sau khi xoa nut: %d=",Mn);
//printf("\n-clusterNode5 CH5=%d  %d (",CH5,k5);for (int i = 0; i < k5; i++) { printf("%d  ",clusterNode5_[i]);}

	 if (k5==nk){break;}   // for 100n, 5 clusters
	// if (k5==nk || k5==nk+1 || k5==nk-1){break;}    //for 200n , 9 clusters 
      } //End of while
    checkCB[5]=-9;
//--------------------------------------------------------------------
printf("((((Sau khi can bang cum =5, ta co: checkCB[5]=%d\n",checkCB[5]);
		printf("\n-clusterNode1 CH1=%d  %d (",CH1,k1);for (int i = 0; i < k1; i++) {printf("%d  ",clusterNode1_[i]);}
		printf("\n-clusterNode2 CH2=%d  %d (",CH2,k2);for (int i = 0; i < k2; i++) {printf("%d  ",clusterNode2_[i]);}
		printf("\n-clusterNode3 CH3=%d  %d (",CH3,k3);for (int i = 0; i < k3; i++) {printf("%d  ",clusterNode3_[i]);}
		printf("\n-clusterNode4 CH4=%d  %d (",CH4,k4);for (int i = 0; i < k4; i++) { printf("%d  ",clusterNode4_[i]);}
		printf("\n-clusterNode5 CH5=%d  %d (",CH5,k5);for (int i = 0; i < k5; i++) { printf("%d  ",clusterNode5_[i]);}
		printf("\n-clusterNode6 CH6=%d  %d (",CH6,k6);for (int i = 0; i < k6; i++) { printf("%d  ",clusterNode6_[i]);}
		printf("\n-clusterNode7 CH7=%d  %d (",CH7,k7);for (int i = 0; i < k7; i++) { printf("%d  ",clusterNode7_[i]);}
		printf("\n-clusterNode8 CH8=%d  %d (",CH8,k8);for (int i = 0; i < k8; i++) { printf("%d  ",clusterNode8_[i]);}
		printf("\n-clusterNode9 CH9= %d %d (",CH9,k9);for (int i = 0; i < k9; i++) { printf("%d  ",clusterNode9_[i]);}
		printf("\n-clusterNode10 CH10=%d  %d (",CH10,k10);for (int i = 0; i < k10; i++) { printf("%d  ",clusterNode10_[i]);} 
		printf("\n-clusterNode11 CH11=%d  %d (",CH11,k11);for (int i = 0; i < k11; i++) { printf("%d  ",clusterNode11_[i]);} 
		printf("\n-clusterNode12 CH12=%d  %d (",CH12,k12);for (int i = 0; i < k12; i++) { printf("%d  ",clusterNode12_[i]);} 
		printf("\n-clusterNode13 CH13=%d  %d (",CH13,k13);for (int i = 0; i < k13; i++) { printf("%d  ",clusterNode13_[i]);} 
		printf("\n-clusterNode14 CH14=%d  %d (",CH14,k14);for (int i = 0; i < k14; i++) { printf("%d  ",clusterNode14_[i]);} 
		printf("\n-clusterNode15 CH15=%d  %d (",CH15,k15);for (int i = 0; i < k15; i++) { printf("%d  ",clusterNode15_[i]);} 
		printf("\n-clusterNode16 CH16=%d  %d (",CH16,k16);for (int i = 0; i < k16; i++) { printf("%d  ",clusterNode16_[i]);} 
		printf("\n-clusterNode17 CH17=%d  %d (",CH17,k17);for (int i = 0; i < k17; i++) { printf("%d  ",clusterNode17_[i]);} fflush(stdout);	
for (int i=0; i<nn_; i++) {printf("i=%d, \t%.8f  \t%.8f  \t%d \t%d \t Eres=%.6f \n",i, nodesX_[nodeTT_[i]],nodesY_[nodeTT_[i]], nodeTT_[i],clusterIDOK[nodeTT_[i]],currentE_[nodeTT_[i]]);}
} //end if aa ==5-----------------------------------------------------------------------------------------

if ((aa==6)&&(checkCB[6]>0)){   while (k6>nk){ mindn=0.0; int aaa=0;   for (int a = 0; a<= 20; a++) {dn[a]=999999.9;}  //Check near Cluster 1
	for (int i=0;i<k6;i++){if (clusterNode6_[i]!=CH6){mindn=nodesDist_[clusterNode6_[i]][CH1]; //printf("\n++---Nut %d, cach CH1=%.2f",clusterNode6_[i],mindn);
			if (dn[1]>mindn){dn[1]=mindn;clusterNodeN_[1]=clusterNode6_[i];}
	}}  // printf("\n+++++++++++Node=%d, trong cum CH6 gan cum CH1 =%d nhat, co dist=%.2f", clusterNodeN_[1],CH1, dn[1]);
	for (int i=0;i<k6;i++){if (clusterNode6_[i]!=CH6){mindn=nodesDist_[clusterNode6_[i]][CH2]; 
			if (dn[2]>mindn){dn[2]=mindn;clusterNodeN_[2]=clusterNode6_[i];}
	}}   
	for (int i=0;i<k6;i++){if (clusterNode6_[i]!=CH6){mindn=nodesDist_[clusterNode6_[i]][CH4]; 
			if (dn[4]>mindn){dn[4]=mindn;clusterNodeN_[4]=clusterNode6_[i];}
	}}   
	for (int i=0;i<k6;i++){if (clusterNode6_[i]!=CH6){mindn=nodesDist_[clusterNode6_[i]][CH5]; 
			if (dn[5]>mindn){dn[5]=mindn;clusterNodeN_[5]=clusterNode6_[i];}
	}}   
	for (int i=0;i<k6;i++){if (clusterNode6_[i]!=CH6){mindn=nodesDist_[clusterNode6_[i]][CH3];
			if (dn[3]>mindn){dn[3]=mindn;clusterNodeN_[3]=clusterNode6_[i];}
	}}  
	for (int i=0;i<k6;i++){if (clusterNode6_[i]!=CH6){mindn=nodesDist_[clusterNode6_[i]][CH7]; 
			if (dn[7]>mindn){dn[7]=mindn;clusterNodeN_[7]=clusterNode6_[i];}
	}}   
	for (int i=0;i<k6;i++){if (clusterNode6_[i]!=CH6){mindn=nodesDist_[clusterNode6_[i]][CH8]; 
			if (dn[8]>mindn){dn[8]=mindn;clusterNodeN_[8]=clusterNode6_[i];}
	}}   
	for (int i=0;i<k6;i++){if (clusterNode6_[i]!=CH6){mindn=nodesDist_[clusterNode6_[i]][CH9]; 
			if (dn[9]>mindn){dn[9]=mindn;clusterNodeN_[9]=clusterNode6_[i];}
	}}   
	for (int i=0;i<k6;i++){if (clusterNode6_[i]!=CH6){mindn=nodesDist_[clusterNode6_[i]][CH10]; 
			if (dn[10]>mindn){dn[10]=mindn;clusterNodeN_[10]=clusterNode6_[i];}
	}}   
	//Choose cluater to join
	
	mindn=999999.9;int cc=0; Mn=-1; 
	for (int i=1;i<=k;i++){if ((mindn>dn[i])&&(checkCB[i]>0)) {mindn=dn[i];cc=i;Mn=clusterNodeN_[i];}}     //Cluster da xet khong the nhan
	clusterIDOK[Mn]=cc;  
//	printf("\nXet den kk=%d, aa=%d>>>>>> nut Mn= %d se gia nhap cum=%d distN=%.4f , clusterIDOK[%d]=%d, checkCB[6]=%d \n",kk,aa,Mn, cc, mindn,Mn,cc,checkCB[6]);
		if(cc==1 && checkCB[1]>0 ){clusterNode1_[k1]=Mn;k1++; }
		if(cc==2 && checkCB[2]>0 ){clusterNode2_[k2]=Mn;k2++;}	
		if(cc==3 && checkCB[3]>0 ){clusterNode3_[k3]=Mn;k3++;}
		if(cc==4 && checkCB[4]>0){clusterNode4_[k4]=Mn;k4++;}
		if(cc==5 && checkCB[5]>0){clusterNode5_[k5]=Mn;k5++;}
		//if(cc==6 && checkCB[6]>0){clusterNode6_[k6]=Mn;k6++;}
		if(cc==7 && checkCB[7]>0){clusterNode7_[k7]=Mn;k7++;}
		if(cc==8 && checkCB[8]>0){clusterNode8_[k8]=Mn;k8++;}
		if(cc==9 && checkCB[9]>0){clusterNode9_[k9]=Mn;k9++;}
		if(cc==10 && checkCB[10]>0){ clusterNode10_[k10]=Mn;k10++;}
	//Delete in old cluster 6
		for(int h=0;h<k6;h++){if (clusterNode6_[h]==Mn){aaa=h;h=k6;}}
			k6=k6-1;  
		 for (int i=aaa;i<k6;i++){clusterNode6_[i]= clusterNode6_[i+1];};
	 if (k6==nk){break;}    //for 100n, 5 clusters
	// if (k6==nk || k6==nk+1 || k6==nk-1){break;}    //for 200n , 9 clusters 
      } //End of while

    checkCB[6]=-9;
//--------------------------------------------------------------------
printf("((((Sau khi can bang cum =6, ta co: checkCB[6]=%d\n",checkCB[6]);
		printf("\n-clusterNode1 CH1=%d  %d (",CH1,k1);for (int i = 0; i < k1; i++) {printf("%d  ",clusterNode1_[i]);}
		printf("\n-clusterNode2 CH2=%d  %d (",CH2,k2);for (int i = 0; i < k2; i++) {printf("%d  ",clusterNode2_[i]);}
		printf("\n-clusterNode3 CH3=%d  %d (",CH3,k3);for (int i = 0; i < k3; i++) {printf("%d  ",clusterNode3_[i]);}
		printf("\n-clusterNode4 CH4=%d  %d (",CH4,k4);for (int i = 0; i < k4; i++) { printf("%d  ",clusterNode4_[i]);}
		printf("\n-clusterNode5 CH5=%d  %d (",CH5,k5);for (int i = 0; i < k5; i++) { printf("%d  ",clusterNode5_[i]);}
		printf("\n-clusterNode6 CH6=%d  %d (",CH6,k6);for (int i = 0; i < k6; i++) { printf("%d  ",clusterNode6_[i]);}
		printf("\n-clusterNode7 CH7=%d  %d (",CH7,k7);for (int i = 0; i < k7; i++) { printf("%d  ",clusterNode7_[i]);}
		printf("\n-clusterNode8 CH8=%d  %d (",CH8,k8);for (int i = 0; i < k8; i++) { printf("%d  ",clusterNode8_[i]);}
		printf("\n-clusterNode9 CH9= %d %d (",CH9,k9);for (int i = 0; i < k9; i++) { printf("%d  ",clusterNode9_[i]);}
		printf("\n-clusterNode10 CH10=%d  %d (",CH10,k10);for (int i = 0; i < k10; i++) { printf("%d  ",clusterNode10_[i]);} 
		printf("\n-clusterNode11 CH11=%d  %d (",CH11,k11);for (int i = 0; i < k11; i++) { printf("%d  ",clusterNode11_[i]);} 
		printf("\n-clusterNode12 CH12=%d  %d (",CH12,k12);for (int i = 0; i < k12; i++) { printf("%d  ",clusterNode12_[i]);} 
		printf("\n-clusterNode13 CH13=%d  %d (",CH13,k13);for (int i = 0; i < k13; i++) { printf("%d  ",clusterNode13_[i]);} 
		printf("\n-clusterNode14 CH14=%d  %d (",CH14,k14);for (int i = 0; i < k14; i++) { printf("%d  ",clusterNode14_[i]);} 
		printf("\n-clusterNode15 CH15=%d  %d (",CH15,k15);for (int i = 0; i < k15; i++) { printf("%d  ",clusterNode15_[i]);} 
		printf("\n-clusterNode16 CH16=%d  %d (",CH16,k16);for (int i = 0; i < k16; i++) { printf("%d  ",clusterNode16_[i]);} 
		printf("\n-clusterNode17 CH17=%d  %d (",CH17,k17);for (int i = 0; i < k17; i++) { printf("%d  ",clusterNode17_[i]);} fflush(stdout);
	
for (int i=0; i<nn_; i++) {printf("i=%d, \t%.8f  \t%.8f  \t%d \t%d \t Eres=%.6f \n",i, nodesX_[nodeTT_[i]],nodesY_[nodeTT_[i]], nodeTT_[i],clusterIDOK[nodeTT_[i]],currentE_[nodeTT_[i]]);}


} //end if aa ==6-----------------------------------------------------------------------------------------


if ((aa==7)&&(checkCB[7]>0)){   while (k7>nk){ mindn=0.0; int aaa=0;   for (int a = 0; a<= 20; a++) {dn[a]=999999.9;}  //Check near Cluster 1
	for (int i=0;i<k7;i++){if (clusterNode7_[i]!=CH7){mindn=nodesDist_[clusterNode7_[i]][CH1]; //printf("\n++---Nut %d, cach CH1=%.2f",clusterNode7_[i],mindn);
			if (dn[1]>mindn){dn[1]=mindn;clusterNodeN_[1]=clusterNode7_[i];}
	}}   printf("\n+++++++++++Node=%d, trong cum CH7 gan cum CH1 =%d nhat, co dist=%.2f", clusterNodeN_[1],CH1, dn[1]);
	for (int i=0;i<k7;i++){if (clusterNode7_[i]!=CH7){mindn=nodesDist_[clusterNode7_[i]][CH2]; 
			if (dn[2]>mindn){dn[2]=mindn;clusterNodeN_[2]=clusterNode7_[i];}
	}}   
	for (int i=0;i<k7;i++){if (clusterNode7_[i]!=CH7){mindn=nodesDist_[clusterNode7_[i]][CH4]; 
			if (dn[4]>mindn){dn[4]=mindn;clusterNodeN_[4]=clusterNode7_[i];}
	}}   
	for (int i=0;i<k7;i++){if (clusterNode7_[i]!=CH7){mindn=nodesDist_[clusterNode7_[i]][CH5]; 
			if (dn[5]>mindn){dn[5]=mindn;clusterNodeN_[5]=clusterNode7_[i];}
	}}   
	for (int i=0;i<k7;i++){if (clusterNode7_[i]!=CH7){mindn=nodesDist_[clusterNode7_[i]][CH6];
			if (dn[6]>mindn){dn[6]=mindn;clusterNodeN_[6]=clusterNode7_[i];}
	}}  
	for (int i=0;i<k7;i++){if (clusterNode7_[i]!=CH7){mindn=nodesDist_[clusterNode7_[i]][CH3]; 
			if (dn[3]>mindn){dn[3]=mindn;clusterNodeN_[3]=clusterNode7_[i];}
	}}   
	for (int i=0;i<k7;i++){if (clusterNode7_[i]!=CH7){mindn=nodesDist_[clusterNode7_[i]][CH8]; 
			if (dn[8]>mindn){dn[8]=mindn;clusterNodeN_[8]=clusterNode7_[i];}
	}}   
	for (int i=0;i<k7;i++){if (clusterNode7_[i]!=CH7){mindn=nodesDist_[clusterNode7_[i]][CH9]; 
			if (dn[9]>mindn){dn[9]=mindn;clusterNodeN_[9]=clusterNode7_[i];}
	}}   
	for (int i=0;i<k7;i++){if (clusterNode7_[i]!=CH7){mindn=nodesDist_[clusterNode7_[i]][CH10]; 
			if (dn[10]>mindn){dn[10]=mindn;clusterNodeN_[10]=clusterNode7_[i];}
	}}   
	//Choose cluater to join
	mindn=999999.9;int cc=0; Mn=-1; 
	for (int i=1;i<=k;i++){if ((mindn>dn[i])&&(checkCB[i]>0)) {mindn=dn[i];cc=i;Mn=clusterNodeN_[i];}}     //Cluster da xet khong the nhan
	clusterIDOK[Mn]=cc;  
	printf("\nXet den kk=%d, aa=%d>>>>>> nut Mn= %d se gia nhap cum=%d distN=%.4f , clusterIDOK[%d]=%d, checkCB[7]=%d \n",kk,aa,Mn, cc, mindn,Mn,cc,checkCB[7]);
		if(cc==1 && checkCB[1]>0 ){clusterNode1_[k1]=Mn;k1++; }
		if(cc==2 && checkCB[2]>0 ){clusterNode2_[k2]=Mn;k2++;}	
		if(cc==3 && checkCB[3]>0 ){clusterNode3_[k3]=Mn;k3++;}
		if(cc==4 && checkCB[4]>0){clusterNode4_[k4]=Mn;k4++;}
		if(cc==5 && checkCB[5]>0){clusterNode5_[k5]=Mn;k5++;}
		if(cc==6 && checkCB[6]>0){clusterNode6_[k6]=Mn;k6++;}
		//if(cc==7 && checkCB[7]>0){clusterNode7_[k7]=Mn;k7++;}
		if(cc==8 && checkCB[8]>0){clusterNode8_[k8]=Mn;k8++;}
		if(cc==9 && checkCB[9]>0){clusterNode9_[k9]=Mn;k9++;}
		if(cc==10 && checkCB[10]>0){ clusterNode10_[k10]=Mn;k10++;}
	//Delete in old cluster 7
		for(int h=0;h<k7;h++){if (clusterNode7_[h]==Mn){aaa=h;h=k7;}}
			k7=k7-1;  
		 for (int i=aaa;i<k7;i++){clusterNode7_[i]= clusterNode7_[i+1];};
	 if (k7==nk){break;}   // for 100n, 5 clusters
//	 if (k7==nk || k7==nk+1 || k7==nk-1){break;}    //for 200n , 9 clusters 
      } //End of while

    checkCB[7]=-9;
//--------------------------------------------------------------------
printf("((((Sau khi can bang cum =7, ta co: checkCB[7]=%d\n",checkCB[7]);
		printf("\n-clusterNode1 CH1=%d  %d (",CH1,k1);for (int i = 0; i < k1; i++) {printf("%d  ",clusterNode1_[i]);}
		printf("\n-clusterNode2 CH2=%d  %d (",CH2,k2);for (int i = 0; i < k2; i++) {printf("%d  ",clusterNode2_[i]);}
		printf("\n-clusterNode3 CH3=%d  %d (",CH3,k3);for (int i = 0; i < k3; i++) {printf("%d  ",clusterNode3_[i]);}
		printf("\n-clusterNode4 CH4=%d  %d (",CH4,k4);for (int i = 0; i < k4; i++) { printf("%d  ",clusterNode4_[i]);}
		printf("\n-clusterNode5 CH5=%d  %d (",CH5,k5);for (int i = 0; i < k5; i++) { printf("%d  ",clusterNode5_[i]);}
		printf("\n-clusterNode6 CH6=%d  %d (",CH6,k6);for (int i = 0; i < k6; i++) { printf("%d  ",clusterNode6_[i]);}
		printf("\n-clusterNode7 CH7=%d  %d (",CH7,k7);for (int i = 0; i < k7; i++) { printf("%d  ",clusterNode7_[i]);}
		printf("\n-clusterNode8 CH8=%d  %d (",CH8,k8);for (int i = 0; i < k8; i++) { printf("%d  ",clusterNode8_[i]);}
		printf("\n-clusterNode9 CH9= %d %d (",CH9,k9);for (int i = 0; i < k9; i++) { printf("%d  ",clusterNode9_[i]);}
		printf("\n-clusterNode10 CH10=%d  %d (",CH10,k10);for (int i = 0; i < k10; i++) { printf("%d  ",clusterNode10_[i]);} 
		printf("\n-clusterNode11 CH11=%d  %d (",CH11,k11);for (int i = 0; i < k11; i++) { printf("%d  ",clusterNode11_[i]);} 
		printf("\n-clusterNode12 CH12=%d  %d (",CH12,k12);for (int i = 0; i < k12; i++) { printf("%d  ",clusterNode12_[i]);} 
		printf("\n-clusterNode13 CH13=%d  %d (",CH13,k13);for (int i = 0; i < k13; i++) { printf("%d  ",clusterNode13_[i]);} 
		printf("\n-clusterNode14 CH14=%d  %d (",CH14,k14);for (int i = 0; i < k14; i++) { printf("%d  ",clusterNode14_[i]);} 
		printf("\n-clusterNode15 CH15=%d  %d (",CH15,k15);for (int i = 0; i < k15; i++) { printf("%d  ",clusterNode15_[i]);} 
		printf("\n-clusterNode16 CH16=%d  %d (",CH16,k16);for (int i = 0; i < k16; i++) { printf("%d  ",clusterNode16_[i]);} 
		printf("\n-clusterNode17 CH17=%d  %d (",CH17,k17);for (int i = 0; i < k17; i++) { printf("%d  ",clusterNode17_[i]);} fflush(stdout);
	
for (int i=0; i<nn_; i++) {printf("i=%d, \t%.8f  \t%.8f  \t%d \t%d \t Eres=%.6f \n",i, nodesX_[nodeTT_[i]],nodesY_[nodeTT_[i]], nodeTT_[i],clusterIDOK[nodeTT_[i]],currentE_[nodeTT_[i]]);}


} //end if aa ==7-----------------------------------------------------------------------------------------

if ((aa==8)&&(checkCB[8]>0)){   while (k8>nk){ mindn=0.0; int aaa=0;   for (int a = 0; a<= 20; a++) {dn[a]=999999.9;}  //Check near Cluster 1
	for (int i=0;i<k8;i++){if (clusterNode8_[i]!=CH8){mindn=nodesDist_[clusterNode8_[i]][CH1]; //printf("\n++---Nut %d, cach CH1=%.2f",clusterNode8_[i],mindn);
			if (dn[1]>mindn){dn[1]=mindn;clusterNodeN_[1]=clusterNode8_[i];}
	}}  // printf("\n+++++++++++Node=%d, trong cum CH8 gan cum CH1 =%d nhat, co dist=%.2f", clusterNodeN_[1],CH1, dn[1]);
	for (int i=0;i<k8;i++){if (clusterNode8_[i]!=CH8){mindn=nodesDist_[clusterNode8_[i]][CH2]; 
			if (dn[2]>mindn){dn[2]=mindn;clusterNodeN_[2]=clusterNode8_[i];}
	}}   
	for (int i=0;i<k8;i++){if (clusterNode8_[i]!=CH8){mindn=nodesDist_[clusterNode8_[i]][CH4]; 
			if (dn[4]>mindn){dn[4]=mindn;clusterNodeN_[4]=clusterNode8_[i];}
	}}   
	for (int i=0;i<k8;i++){if (clusterNode8_[i]!=CH8){mindn=nodesDist_[clusterNode8_[i]][CH5]; 
			if (dn[5]>mindn){dn[5]=mindn;clusterNodeN_[5]=clusterNode8_[i];}
	}}   
	for (int i=0;i<k8;i++){if (clusterNode8_[i]!=CH8){mindn=nodesDist_[clusterNode8_[i]][CH6];
			if (dn[6]>mindn){dn[6]=mindn;clusterNodeN_[6]=clusterNode8_[i];}
	}}  
	for (int i=0;i<k8;i++){if (clusterNode8_[i]!=CH8){mindn=nodesDist_[clusterNode8_[i]][CH7]; 
			if (dn[7]>mindn){dn[7]=mindn;clusterNodeN_[7]=clusterNode8_[i];}
	}}   
	for (int i=0;i<k8;i++){if (clusterNode8_[i]!=CH8){mindn=nodesDist_[clusterNode8_[i]][CH3]; 
			if (dn[3]>mindn){dn[3]=mindn;clusterNodeN_[3]=clusterNode8_[i];}
	}}   
	for (int i=0;i<k8;i++){if (clusterNode8_[i]!=CH8){mindn=nodesDist_[clusterNode8_[i]][CH9]; 
			if (dn[9]>mindn){dn[9]=mindn;clusterNodeN_[9]=clusterNode8_[i];}
	}}   
	for (int i=0;i<k8;i++){if (clusterNode8_[i]!=CH8){mindn=nodesDist_[clusterNode8_[i]][CH10]; 
			if (dn[10]>mindn){dn[10]=mindn;clusterNodeN_[10]=clusterNode8_[i];}
	}}   
	//Choose cluater to join
	mindn=999999.9;int cc=0; Mn=-1; 
	for (int i=1;i<=k;i++){if ((mindn>dn[i])&&(checkCB[i]>0)) {mindn=dn[i];cc=i;Mn=clusterNodeN_[i];}}     //Cluster da xet khong the nhan
	clusterIDOK[Mn]=cc;  
	//printf("\nXet den kk=%d, aa=%d>>>>>> nut Mn= %d se gia nhap cum=%d distN=%.4f , clusterIDOK[%d]=%d, checkCB[8]=%d \n",kk,aa,Mn, cc, mindn,Mn,cc,checkCB[8]);
		if(cc==1 && checkCB[1]>0 ){clusterNode1_[k1]=Mn;k1++; }
		if(cc==2 && checkCB[2]>0 ){clusterNode2_[k2]=Mn;k2++;}	
		if(cc==3 && checkCB[3]>0 ){clusterNode3_[k3]=Mn;k3++;}
		if(cc==4 && checkCB[4]>0){clusterNode4_[k4]=Mn;k4++;}
		if(cc==5 && checkCB[5]>0){clusterNode5_[k5]=Mn;k5++;}
		if(cc==6 && checkCB[6]>0){clusterNode6_[k6]=Mn;k6++;}
		if(cc==7 && checkCB[7]>0){clusterNode7_[k7]=Mn;k7++;}
		//if(cc==8 && checkCB[8]>0){clusterNode8_[k8]=Mn;k8++;}
		if(cc==9 && checkCB[9]>0){clusterNode9_[k9]=Mn;k9++;}
		if(cc==10 && checkCB[10]>0){ clusterNode10_[k10]=Mn;k10++;}
	//Delete in old cluster 8
		for(int h=0;h<k8;h++){if (clusterNode8_[h]==Mn){aaa=h;h=k8;}}
			k8=k8-1;  
		 for (int i=aaa;i<k8;i++){clusterNode8_[i]= clusterNode8_[i+1];};
	 if (k8==nk){break;}   // for 100n, 5 clusters
	// if (k8==nk || k8==nk+1 || k8==nk-1){break;}    //for 200n , 9 clusters 
      } //End of while

    checkCB[8]=-9;
//--------------------------------------------------------------------
printf("((((Sau khi can bang cum =8, ta co: checkCB[8]=%d\n",checkCB[8]);
		printf("\n-clusterNode1 CH1=%d  %d (",CH1,k1);for (int i = 0; i < k1; i++) {printf("%d  ",clusterNode1_[i]);}
		printf("\n-clusterNode2 CH2=%d  %d (",CH2,k2);for (int i = 0; i < k2; i++) {printf("%d  ",clusterNode2_[i]);}
		printf("\n-clusterNode3 CH3=%d  %d (",CH3,k3);for (int i = 0; i < k3; i++) {printf("%d  ",clusterNode3_[i]);}
		printf("\n-clusterNode4 CH4=%d  %d (",CH4,k4);for (int i = 0; i < k4; i++) { printf("%d  ",clusterNode4_[i]);}
		printf("\n-clusterNode5 CH5=%d  %d (",CH5,k5);for (int i = 0; i < k5; i++) { printf("%d  ",clusterNode5_[i]);}
		printf("\n-clusterNode6 CH6=%d  %d (",CH6,k6);for (int i = 0; i < k6; i++) { printf("%d  ",clusterNode6_[i]);}
		printf("\n-clusterNode7 CH7=%d  %d (",CH7,k7);for (int i = 0; i < k7; i++) { printf("%d  ",clusterNode7_[i]);}
		printf("\n-clusterNode8 CH8=%d  %d (",CH8,k8);for (int i = 0; i < k8; i++) { printf("%d  ",clusterNode8_[i]);}
		printf("\n-clusterNode9 CH9= %d %d (",CH9,k9);for (int i = 0; i < k9; i++) { printf("%d  ",clusterNode9_[i]);}
		printf("\n-clusterNode10 CH10=%d  %d (",CH10,k10);for (int i = 0; i < k10; i++) { printf("%d  ",clusterNode10_[i]);} 
		printf("\n-clusterNode11 CH11=%d  %d (",CH11,k11);for (int i = 0; i < k11; i++) { printf("%d  ",clusterNode11_[i]);} 
		printf("\n-clusterNode12 CH12=%d  %d (",CH12,k12);for (int i = 0; i < k12; i++) { printf("%d  ",clusterNode12_[i]);} 
		printf("\n-clusterNode13 CH13=%d  %d (",CH13,k13);for (int i = 0; i < k13; i++) { printf("%d  ",clusterNode13_[i]);} 
		printf("\n-clusterNode14 CH14=%d  %d (",CH14,k14);for (int i = 0; i < k14; i++) { printf("%d  ",clusterNode14_[i]);} 
		printf("\n-clusterNode15 CH15=%d  %d (",CH15,k15);for (int i = 0; i < k15; i++) { printf("%d  ",clusterNode15_[i]);} 
		printf("\n-clusterNode16 CH16=%d  %d (",CH16,k16);for (int i = 0; i < k16; i++) { printf("%d  ",clusterNode16_[i]);} 
		printf("\n-clusterNode17 CH17=%d  %d (",CH17,k17);for (int i = 0; i < k17; i++) { printf("%d  ",clusterNode17_[i]);} fflush(stdout);
	
for (int i=0; i<nn_; i++) {printf("i=%d, \t%.8f  \t%.8f  \t%d \t%d \t Eres=%.6f \n",i, nodesX_[nodeTT_[i]],nodesY_[nodeTT_[i]], nodeTT_[i],clusterIDOK[nodeTT_[i]],currentE_[nodeTT_[i]]);}


} //end if aa ==8-----------------------------------------------------------------------------------------

if ((aa==9)&&(checkCB[9]>0)){   while (k9>nk){ mindn=0.0; int aaa=0;   for (int a = 0; a<= 20; a++) {dn[a]=999999.9;}  //Check near Cluster 1
	for (int i=0;i<k9;i++){if (clusterNode9_[i]!=CH9){mindn=nodesDist_[clusterNode9_[i]][CH1]; //printf("\n++---Nut %d, cach CH1=%.2f",clusterNode9_[i],mindn);
			if (dn[1]>mindn){dn[1]=mindn;clusterNodeN_[1]=clusterNode9_[i];}
	}}  // printf("\n+++++++++++Node=%d, trong cum CH9 gan cum CH1 =%d nhat, co dist=%.2f", clusterNodeN_[1],CH1, dn[1]);
	for (int i=0;i<k9;i++){if (clusterNode9_[i]!=CH9){mindn=nodesDist_[clusterNode9_[i]][CH2]; 
			if (dn[2]>mindn){dn[2]=mindn;clusterNodeN_[2]=clusterNode9_[i];}
	}}   
	for (int i=0;i<k9;i++){if (clusterNode9_[i]!=CH9){mindn=nodesDist_[clusterNode9_[i]][CH4]; 
			if (dn[4]>mindn){dn[4]=mindn;clusterNodeN_[4]=clusterNode9_[i];}
	}}   
	for (int i=0;i<k9;i++){if (clusterNode9_[i]!=CH9){mindn=nodesDist_[clusterNode9_[i]][CH5]; 
			if (dn[5]>mindn){dn[5]=mindn;clusterNodeN_[5]=clusterNode9_[i];}
	}}   
	for (int i=0;i<k9;i++){if (clusterNode9_[i]!=CH9){mindn=nodesDist_[clusterNode9_[i]][CH6];
			if (dn[6]>mindn){dn[6]=mindn;clusterNodeN_[6]=clusterNode9_[i];}
	}}  
	for (int i=0;i<k9;i++){if (clusterNode9_[i]!=CH9){mindn=nodesDist_[clusterNode9_[i]][CH7]; 
			if (dn[7]>mindn){dn[7]=mindn;clusterNodeN_[7]=clusterNode9_[i];}
	}}   
	for (int i=0;i<k9;i++){if (clusterNode9_[i]!=CH9){mindn=nodesDist_[clusterNode9_[i]][CH8]; 
			if (dn[8]>mindn){dn[8]=mindn;clusterNodeN_[8]=clusterNode9_[i];}
	}}   
	for (int i=0;i<k9;i++){if (clusterNode9_[i]!=CH9){mindn=nodesDist_[clusterNode9_[i]][CH3]; 
			if (dn[3]>mindn){dn[3]=mindn;clusterNodeN_[3]=clusterNode9_[i];}
	}}   
	for (int i=0;i<k9;i++){if (clusterNode9_[i]!=CH9){mindn=nodesDist_[clusterNode9_[i]][CH10]; 
			if (dn[10]>mindn){dn[10]=mindn;clusterNodeN_[10]=clusterNode9_[i];}
	}}   
	//Choose cluater to join
	mindn=999999.9;int cc=0; Mn=-1; 
	for (int i=1;i<=k;i++){if ((mindn>dn[i])&&(checkCB[i]>0)) {mindn=dn[i];cc=i;Mn=clusterNodeN_[i];}}     //Cluster da xet khong the nhan
	clusterIDOK[Mn]=cc;  
	printf("\nXet den kk=%d, aa=%d>>>>>> nut Mn= %d se gia nhap cum=%d distN=%.4f , clusterIDOK[%d]=%d, checkCB[9]=%d \n",kk,aa,Mn, cc, mindn,Mn,cc,checkCB[9]);
		if(cc==1 && checkCB[1]>0 ){clusterNode1_[k1]=Mn;k1++; }
		if(cc==2 && checkCB[2]>0 ){clusterNode2_[k2]=Mn;k2++;}	
		if(cc==3 && checkCB[3]>0 ){clusterNode3_[k3]=Mn;k3++;}
		if(cc==4 && checkCB[4]>0){clusterNode4_[k4]=Mn;k4++;}
		if(cc==5 && checkCB[5]>0){clusterNode5_[k5]=Mn;k5++;}
		if(cc==6 && checkCB[6]>0){clusterNode6_[k6]=Mn;k6++;}
		if(cc==7 && checkCB[7]>0){clusterNode7_[k7]=Mn;k7++;}
		if(cc==8 && checkCB[8]>0){clusterNode8_[k8]=Mn;k8++;}
		//if(cc==9 && checkCB[9]>0){clusterNode9_[k9]=Mn;k9++;}
		if(cc==10 && checkCB[10]>0){ clusterNode10_[k10]=Mn;k10++;}
	//Delete in old cluster 9
		for(int h=0;h<k9;h++){if (clusterNode9_[h]==Mn){aaa=h;h=k9;}}
			k9=k9-1;  
		 for (int i=aaa;i<k9;i++){clusterNode9_[i]= clusterNode9_[i+1];};
	 if (k9==nk){break;}   // for 100n, 5 clusters
	// if (k9==nk || k9==nk+1 || k9==nk-1){break;}    //for 200n , 9 clusters 
      } //End of while

    checkCB[9]=-9;
//--------------------------------------------------------------------
printf("((((Sau khi can bang cum =9, ta co: checkCB[9]=%d\n",checkCB[9]);
		printf("\n-clusterNode1 CH1=%d  %d (",CH1,k1);for (int i = 0; i < k1; i++) {printf("%d  ",clusterNode1_[i]);}
		printf("\n-clusterNode2 CH2=%d  %d (",CH2,k2);for (int i = 0; i < k2; i++) {printf("%d  ",clusterNode2_[i]);}
		printf("\n-clusterNode3 CH3=%d  %d (",CH3,k3);for (int i = 0; i < k3; i++) {printf("%d  ",clusterNode3_[i]);}
		printf("\n-clusterNode4 CH4=%d  %d (",CH4,k4);for (int i = 0; i < k4; i++) { printf("%d  ",clusterNode4_[i]);}
		printf("\n-clusterNode5 CH5=%d  %d (",CH5,k5);for (int i = 0; i < k5; i++) { printf("%d  ",clusterNode5_[i]);}
		printf("\n-clusterNode6 CH6=%d  %d (",CH6,k6);for (int i = 0; i < k6; i++) { printf("%d  ",clusterNode6_[i]);}
		printf("\n-clusterNode7 CH7=%d  %d (",CH7,k7);for (int i = 0; i < k7; i++) { printf("%d  ",clusterNode7_[i]);}
		printf("\n-clusterNode8 CH8=%d  %d (",CH8,k8);for (int i = 0; i < k8; i++) { printf("%d  ",clusterNode8_[i]);}
		printf("\n-clusterNode9 CH9= %d %d (",CH9,k9);for (int i = 0; i < k9; i++) { printf("%d  ",clusterNode9_[i]);}
		printf("\n-clusterNode10 CH10=%d  %d (",CH10,k10);for (int i = 0; i < k10; i++) { printf("%d  ",clusterNode10_[i]);} 
		printf("\n-clusterNode11 CH11=%d  %d (",CH11,k11);for (int i = 0; i < k11; i++) { printf("%d  ",clusterNode11_[i]);} 
		printf("\n-clusterNode12 CH12=%d  %d (",CH12,k12);for (int i = 0; i < k12; i++) { printf("%d  ",clusterNode12_[i]);} 
		printf("\n-clusterNode13 CH13=%d  %d (",CH13,k13);for (int i = 0; i < k13; i++) { printf("%d  ",clusterNode13_[i]);} 
		printf("\n-clusterNode14 CH14=%d  %d (",CH14,k14);for (int i = 0; i < k14; i++) { printf("%d  ",clusterNode14_[i]);} 
		printf("\n-clusterNode15 CH15=%d  %d (",CH15,k15);for (int i = 0; i < k15; i++) { printf("%d  ",clusterNode15_[i]);} 
		printf("\n-clusterNode16 CH16=%d  %d (",CH16,k16);for (int i = 0; i < k16; i++) { printf("%d  ",clusterNode16_[i]);} 
		printf("\n-clusterNode17 CH17=%d  %d (",CH17,k17);for (int i = 0; i < k17; i++) { printf("%d  ",clusterNode17_[i]);} fflush(stdout);
	
for (int i=0; i<nn_; i++) {printf("i=%d, \t%.8f  \t%.8f  \t%d \t%d \t Eres=%.6f \n",i, nodesX_[nodeTT_[i]],nodesY_[nodeTT_[i]], nodeTT_[i],clusterIDOK[nodeTT_[i]],currentE_[nodeTT_[i]]);}


} //end if aa ==9-----------------------------------------------------------------------------------------

if ((aa==10)&&(checkCB[10]>0)){   while (k10>nk){ mindn=0.0; int aaa=0;   for (int a = 0; a<= 20; a++) {dn[a]=999999.9;}  //Check near Cluster 1
	for (int i=0;i<k10;i++){if (clusterNode10_[i]!=CH10){mindn=nodesDist_[clusterNode10_[i]][CH1]; //printf("\n++---Nut %d, cach CH1=%.2f",clusterNode10_[i],mindn);
			if (dn[1]>mindn){dn[1]=mindn;clusterNodeN_[1]=clusterNode10_[i];}
	}} //  printf("\n+++++++++++Node=%d, trong cum CH10 gan cum CH1 =%d nhat, co dist=%.2f", clusterNodeN_[1],CH1, dn[1]);
	for (int i=0;i<k10;i++){if (clusterNode10_[i]!=CH10){mindn=nodesDist_[clusterNode10_[i]][CH2]; 
			if (dn[2]>mindn){dn[2]=mindn;clusterNodeN_[2]=clusterNode10_[i];}
	}}   
	for (int i=0;i<k10;i++){if (clusterNode10_[i]!=CH10){mindn=nodesDist_[clusterNode10_[i]][CH4]; 
			if (dn[4]>mindn){dn[4]=mindn;clusterNodeN_[4]=clusterNode10_[i];}
	}}   
	for (int i=0;i<k10;i++){if (clusterNode10_[i]!=CH10){mindn=nodesDist_[clusterNode10_[i]][CH5]; 
			if (dn[5]>mindn){dn[5]=mindn;clusterNodeN_[5]=clusterNode10_[i];}
	}}   
	for (int i=0;i<k10;i++){if (clusterNode10_[i]!=CH10){mindn=nodesDist_[clusterNode10_[i]][CH6];
			if (dn[6]>mindn){dn[6]=mindn;clusterNodeN_[6]=clusterNode10_[i];}
	}}  
	for (int i=0;i<k10;i++){if (clusterNode10_[i]!=CH10){mindn=nodesDist_[clusterNode10_[i]][CH7]; 
			if (dn[7]>mindn){dn[7]=mindn;clusterNodeN_[7]=clusterNode10_[i];}
	}}   
	for (int i=0;i<k10;i++){if (clusterNode10_[i]!=CH10){mindn=nodesDist_[clusterNode10_[i]][CH8]; 
			if (dn[8]>mindn){dn[8]=mindn;clusterNodeN_[8]=clusterNode10_[i];}
	}}   
	for (int i=0;i<k10;i++){if (clusterNode10_[i]!=CH10){mindn=nodesDist_[clusterNode10_[i]][CH9]; 
			if (dn[9]>mindn){dn[9]=mindn;clusterNodeN_[9]=clusterNode10_[i];}
	}}   
	for (int i=0;i<k10;i++){if (clusterNode10_[i]!=CH10){mindn=nodesDist_[clusterNode10_[i]][CH3]; 
			if (dn[3]>mindn){dn[3]=mindn;clusterNodeN_[3]=clusterNode10_[i];}
	}}   
	//Choose cluater to join
	mindn=999999.9;int cc=0; Mn=-1; 
	for (int i=1;i<=k;i++){if ((mindn>dn[i])&&(checkCB[i]>0)) {mindn=dn[i];cc=i;Mn=clusterNodeN_[i];}}     //Cluster da xet khong the nhan
	clusterIDOK[Mn]=cc;  
	printf("\nXet den kk=%d, aa=%d>>>>>> nut Mn= %d se gia nhap cum=%d distN=%.4f , clusterIDOK[%d]=%d, checkCB[10]=%d \n",kk,aa,Mn, cc, mindn,Mn,cc,checkCB[10]);
		if(cc==1 && checkCB[1]>0 ){clusterNode1_[k1]=Mn;k1++; }
		if(cc==2 && checkCB[2]>0 ){clusterNode2_[k2]=Mn;k2++;}	
		if(cc==3 && checkCB[3]>0 ){clusterNode3_[k3]=Mn;k3++;}
		if(cc==4 && checkCB[4]>0){clusterNode4_[k4]=Mn;k4++;}
		if(cc==5 && checkCB[5]>0){clusterNode5_[k5]=Mn;k5++;}
		if(cc==6 && checkCB[6]>0){clusterNode6_[k6]=Mn;k6++;}
		if(cc==7 && checkCB[7]>0){clusterNode7_[k7]=Mn;k7++;}
		if(cc==8 && checkCB[8]>0){clusterNode8_[k8]=Mn;k8++;}
		if(cc==9 && checkCB[9]>0){clusterNode9_[k9]=Mn;k9++;}
		//if(cc==10 && checkCB[10]>0){ clusterNode10_[k10]=Mn;k10++;}
	//Delete in old cluster 10
		for(int h=0;h<k10;h++){if (clusterNode10_[h]==Mn){aaa=h;h=k10;}}
			k10=k10-1;  
		 for (int i=aaa;i<k10;i++){clusterNode10_[i]= clusterNode10_[i+1];};
	 if (k10==nk){break;}    //for 100n, 5 clusters
	// if (k10==nk || k10==nk+1 || k10==nk-1){break;}    //for 200n , 9 clusters 
      } //End of while

    checkCB[10]=-9;
//--------------------------------------------------------------------
printf("((((Sau khi can bang cum =10, ta co: checkCB[10]=%d\n",checkCB[10]);
		printf("\n-clusterNode1 CH1=%d  %d (",CH1,k1);for (int i = 0; i < k1; i++) {printf("%d  ",clusterNode1_[i]);}
		printf("\n-clusterNode2 CH2=%d  %d (",CH2,k2);for (int i = 0; i < k2; i++) {printf("%d  ",clusterNode2_[i]);}
		printf("\n-clusterNode3 CH3=%d  %d (",CH3,k3);for (int i = 0; i < k3; i++) {printf("%d  ",clusterNode3_[i]);}
		printf("\n-clusterNode4 CH4=%d  %d (",CH4,k4);for (int i = 0; i < k4; i++) { printf("%d  ",clusterNode4_[i]);}
		printf("\n-clusterNode5 CH5=%d  %d (",CH5,k5);for (int i = 0; i < k5; i++) { printf("%d  ",clusterNode5_[i]);}
		printf("\n-clusterNode6 CH6=%d  %d (",CH6,k6);for (int i = 0; i < k6; i++) { printf("%d  ",clusterNode6_[i]);}
		printf("\n-clusterNode7 CH7=%d  %d (",CH7,k7);for (int i = 0; i < k7; i++) { printf("%d  ",clusterNode7_[i]);}
		printf("\n-clusterNode8 CH8=%d  %d (",CH8,k8);for (int i = 0; i < k8; i++) { printf("%d  ",clusterNode8_[i]);}
		printf("\n-clusterNode9 CH9= %d %d (",CH9,k9);for (int i = 0; i < k9; i++) { printf("%d  ",clusterNode9_[i]);}
		printf("\n-clusterNode10 CH10=%d  %d (",CH10,k10);for (int i = 0; i < k10; i++) { printf("%d  ",clusterNode10_[i]);} 
		printf("\n-clusterNode11 CH11=%d  %d (",CH11,k11);for (int i = 0; i < k11; i++) { printf("%d  ",clusterNode11_[i]);} 
		printf("\n-clusterNode12 CH12=%d  %d (",CH12,k12);for (int i = 0; i < k12; i++) { printf("%d  ",clusterNode12_[i]);} 
		printf("\n-clusterNode13 CH13=%d  %d (",CH13,k13);for (int i = 0; i < k13; i++) { printf("%d  ",clusterNode13_[i]);} 
		printf("\n-clusterNode14 CH14=%d  %d (",CH14,k14);for (int i = 0; i < k14; i++) { printf("%d  ",clusterNode14_[i]);} 
		printf("\n-clusterNode15 CH15=%d  %d (",CH15,k15);for (int i = 0; i < k15; i++) { printf("%d  ",clusterNode15_[i]);} 
		printf("\n-clusterNode16 CH16=%d  %d (",CH16,k16);for (int i = 0; i < k16; i++) { printf("%d  ",clusterNode16_[i]);} 
		printf("\n-clusterNode17 CH17=%d  %d (",CH17,k17);for (int i = 0; i < k17; i++) { printf("%d  ",clusterNode17_[i]);} fflush(stdout);
	
for (int i=0; i<nn_; i++) {printf("i=%d, \t%.8f  \t%.8f  \t%d \t%d \t Eres=%.6f \n",i, nodesX_[nodeTT_[i]],nodesY_[nodeTT_[i]], nodeTT_[i],clusterIDOK[nodeTT_[i]],currentE_[nodeTT_[i]]);}
} //end if aa ==10-----------------------------------------------------------------------------------------

kk++;

if(nn_<111){if ((kk==k)||(getSimilar(k1,k2,k3)>0 && getSimilar(k3,k4,k5)>0)) {break;}}	//for 100n
else {if ((kk==k)||(getSimilar(k1,k2,k3)>0 && getSimilar(k4,k5,k6)>0 && getSimilar(k7,k8,k9)>0)) {break;}} // //for 200n
}/////------>>>>>>>End of Balanced clusters size-----------------------



/////------>>>>>>>Calculater Entropy for CH selection----------------------

printf("\n----------------DANH SACH CAC CLUSTERS round=%d,N=%d--------k1=%d,k2=%d,k3=%d,k4=%d,k5=%d,k6=%d,k7=%d,k8=%d,k9=%d,k10=%d",round,N,k1,k2,k3,k4,k5,k6,k7,k8,k9,k10);
		//CH1=find_CH1(1);CH2=find_CH1(2);CH3=find_CH1(3);CH4=find_CH1(4);CH5=find_CH1(5);
//----Find CH for 5 cluster
				double max_cost=0.0,c1=0.0,c2=0.0,c3=1.0,cc1[201],cc2[201],cc3[201],SP[201],w1=0.0,w2=0.0,w3=0.0;
				double Hi[4],pij[201][4]; 	int my_CH=nn_;
				double avg_Er1=getAvgEnergy(1);
				double avg_Er2=getAvgEnergy(2);
				double avg_Er3=getAvgEnergy(3);
				double avg_Er4=getAvgEnergy(4);
				double avg_Er5=getAvgEnergy(5);
				double avg_Er6=getAvgEnergy(6);
				double avg_Er7=getAvgEnergy(7);
				double avg_Er8=getAvgEnergy(8);
				double avg_Er9=getAvgEnergy(9);
				double avg_Er10=getAvgEnergy(10);

printf("\n////////////////The average of clusters 1=%.4f, 2=%.4f, 3=%.4f, 4=%.4f, 5=%.4f, 6=%.4f, 7=%.4f, 8=%.4f, 9=%.4f, 10=%.4f",avg_Er1,avg_Er2,avg_Er3,avg_Er4,avg_Er5,avg_Er6,avg_Er7,avg_Er8,avg_Er9,avg_Er10);
//-----------------Select CH1 for Cluster1-------------------
CH1=clusterNode1_[0];
if(k1>1){
for(int i=0;i<nn_;i++){cc1[i]=0.0;cc2[i]=0.0;cc3[i]=0.0;SP[i]=0.0; anfa_[i]=currentE_[nodeTT_[i]]/2;  pij[i][1]=0.0; pij[i][2]=0.0; pij[i][3]=0.0;}  //Init values

for (int i=0;i<k1;i++){if (currentE_[clusterNode1_[i]] > avg_Er1){cc1[i]=10*anfa_[clusterNode1_[i]]/avg_Er1;
	totalDist=0.1;for(int j=0;j<k1;j++){if (j!=i){totalDist=totalDist+nodesDist_[clusterNode1_[j]][nn_];}}
	cc2[i]= 1-10*nodesDist_[clusterNode1_[i]][nn_]/totalDist;
	totalDist=0.1;for(int j=0;j<k1;j++){if (j!=i){totalDist=totalDist+nodesDist_[clusterNode1_[i]][clusterNode1_[j]];}}
	cc3[i]=100*density[clusterNode1_[i]]/totalDist;
	if((cc1[i]+cc2[i]+cc3[i])!=0){pij[i][1]=cc1[i]/(cc1[i]+cc2[i]+cc3[i]);
							pij[i][2]=cc2[i]/(cc1[i]+cc2[i]+cc3[i]);
							pij[i][3]=cc3[i]/(cc1[i]+cc2[i]+cc3[i]);
	}
}}
//printf("\n/////cc1[i]=");for (int i=0;i<k1;i++){printf("%.3f, ",cc1[i]);}printf("\n/////cc2[i]=");for (int i=0;i<k1;i++){printf("%.3f, ",cc2[i]);}
//printf("\n/////cc3[i]=");for (int i=0;i<k1;i++){printf("%.3f, ",cc3[i]);}printf("\n/////pij[i][1]=");for (int i=0;i<k1;i++){printf("%.3f, ",pij[i][1]);}
//printf("\n/////pij[i][2]=");for (int i=0;i<k1;i++){printf("%.3f, ",pij[i][2]);}printf("\n/////pij[i][3]=");for (int i=0;i<k1;i++){printf("%.3f, ",pij[i][3]);}

for (int i=0;i<k1;i++){if(pij[i][1]>0){Hi[1]=Hi[1]+pij[i][1]*log(pij[i][1])/log(2);}
				if(pij[i][2]>0){Hi[2]=Hi[2]+pij[i][2]*log(pij[i][2])/log(2);}
				if(pij[i][3]>0){Hi[3]=Hi[3]+pij[i][3]*log(pij[i][3])/log(2);} //printf("\n-----------------------------Hi[1]=%.8f, Hi[2]=%.8f, Hi[3]=%.8f",Hi[1],Hi[2],Hi[3]);
}

Hi[1]= - (log(2)/log(k1))*Hi[1];
Hi[2]= - (log(2)/log(k1))*Hi[2];
Hi[3]= - (log(2)/log(k1))*Hi[3];

if((Hi[1]+Hi[2]+Hi[3])!=0){w1=Hi[1]/(Hi[1]+Hi[2]+Hi[3]);}
if((Hi[1]+Hi[2]+Hi[3])!=0){w2=Hi[2]/(Hi[1]+Hi[2]+Hi[3]);}
if((Hi[1]+Hi[2]+Hi[3])!=0){w3=Hi[3]/(Hi[1]+Hi[2]+Hi[3]);}
//printf("\n-----------------------------Hi[1]=%.8f, Hi[2]=%.8f, Hi[3]=%.8f, w1=%.8f, w2=%.8f, w3=%.8f\n",Hi[1],Hi[2],Hi[3],w1,w2,w3);
for (int i=0;i<k1;i++){ //printf("\n-----------------------------cc1[1]=%.8f, cc2[2]=%.8f, cc3[3]=%.8f, w1=%.8f, w2=%.8f, w3=%.8f, SP[i] =%.4f",cc1[1],cc2[2],cc3[3],w1,w2,w3,SP[i] );
	//SP[i] = pow(cc1[i],w1)+ pow(cc2[i],w2)+pow(cc3[i],w3); 
	SP[i] = cc1[i]*w1+ cc2[i]*w2+cc3[i]*w3; 
	printf("   SP[i] =%.4f",SP[i] );
}

for (int i=0;i<k1;i++){printf("Node=%d, SP:%.4f, ",clusterNode1_[i], SP[i]);}
max_cost=0.0;for (int i=0;i<k1;i++){if(max_cost<SP[i]){max_cost=SP[i]; CH1=clusterNode1_[i];
		printf("\n>>>>>>Xet cluster1>>>>>>>Node=%d, co max_cost=%.4f, duoc chon lam CH1=%d",clusterNode1_[i], max_cost,CH1);
				}}

}//if k1>1
//-----------------The end of select CH1 for Cluster1-------------------
//-----------------Select CH2 for Cluster2-------------------
CH2=clusterNode2_[0];
if(k2>1){
for(int i=0;i<nn_;i++){cc1[i]=0.0;cc2[i]=0.0;cc3[i]=0.0;SP[i]=0.0; anfa_[i]=currentE_[nodeTT_[i]]/2;  pij[i][1]=0.0; pij[i][2]=0.0; pij[i][3]=0.0;}  //Init values

for (int i=0;i<k2;i++){if (currentE_[clusterNode2_[i]] > avg_Er2){cc1[i]=10*anfa_[clusterNode2_[i]]/avg_Er2;
	totalDist=0.1;for(int j=0;j<k2;j++){if (j!=i){totalDist=totalDist+nodesDist_[clusterNode2_[j]][nn_];}}
	cc2[i]= 1-10*nodesDist_[clusterNode2_[i]][nn_]/totalDist;
	totalDist=0.1;for(int j=0;j<k2;j++){if (j!=i){totalDist=totalDist+nodesDist_[clusterNode2_[i]][clusterNode2_[j]];}}
	cc3[i]=100*density[clusterNode2_[i]]/totalDist;
	if((cc1[i]+cc2[i]+cc3[i])!=0){pij[i][1]=cc1[i]/(cc1[i]+cc2[i]+cc3[i]);
							pij[i][2]=cc2[i]/(cc1[i]+cc2[i]+cc3[i]);
							pij[i][3]=cc3[i]/(cc1[i]+cc2[i]+cc3[i]);
	}
}}
//printf("\n/////cc1[i]=");for (int i=0;i<k2;i++){printf("%.3f, ",cc1[i]);}printf("\n/////cc2[i]=");for (int i=0;i<k2;i++){printf("%.3f, ",cc2[i]);}
//printf("\n/////cc3[i]=");for (int i=0;i<k2;i++){printf("%.3f, ",cc3[i]);}printf("\n/////pij[i][1]=");for (int i=0;i<k2;i++){printf("%.3f, ",pij[i][1]);}
//printf("\n/////pij[i][2]=");for (int i=0;i<k2;i++){printf("%.3f, ",pij[i][2]);}printf("\n/////pij[i][3]=");for (int i=0;i<k2;i++){printf("%.3f, ",pij[i][3]);}

for (int i=0;i<k2;i++){if(pij[i][1]>0){Hi[1]=Hi[1]+pij[i][1]*log(pij[i][1])/log(2);}
				if(pij[i][2]>0){Hi[2]=Hi[2]+pij[i][2]*log(pij[i][2])/log(2);}
				if(pij[i][3]>0){Hi[3]=Hi[3]+pij[i][3]*log(pij[i][3])/log(2);} //printf("\n-----------------------------Hi[1]=%.8f, Hi[2]=%.8f, Hi[3]=%.8f",Hi[1],Hi[2],Hi[3]);
}

Hi[1]= - (log(2)/log(k2))*Hi[1];
Hi[2]= - (log(2)/log(k2))*Hi[2];
Hi[3]= - (log(2)/log(k2))*Hi[3];

if((Hi[1]+Hi[2]+Hi[3])!=0){w1=Hi[1]/(Hi[1]+Hi[2]+Hi[3]);}
if((Hi[1]+Hi[2]+Hi[3])!=0){w2=Hi[2]/(Hi[1]+Hi[2]+Hi[3]);}
if((Hi[1]+Hi[2]+Hi[3])!=0){w3=Hi[3]/(Hi[1]+Hi[2]+Hi[3]);}
//printf("\n-----------------------------Hi[1]=%.8f, Hi[2]=%.8f, Hi[3]=%.8f, w1=%.8f, w2=%.8f, w3=%.8f\n",Hi[1],Hi[2],Hi[3],w1,w2,w3);
for (int i=0;i<k2;i++){ //printf("\n-----------------------------cc1[1]=%.8f, cc2[2]=%.8f, cc3[3]=%.8f, w1=%.8f, w2=%.8f, w3=%.8f, SP[i] =%.4f",cc1[1],cc2[2],cc3[3],w1,w2,w3,SP[i] );
	//SP[i] = pow(cc1[i],w1)+ pow(cc2[i],w2)+pow(cc3[i],w3); 
	SP[i] = cc1[i]*w1+ cc2[i]*w2+cc3[i]*w3; 
	printf("   SP[i] =%.4f",SP[i] );
}

for (int i=0;i<k2;i++){printf("Node=%d, SP:%.4f, ",clusterNode2_[i], SP[i]);}
max_cost=0.0;for (int i=0;i<k2;i++){if(max_cost<SP[i]){max_cost=SP[i]; CH2=clusterNode2_[i];
		printf("\n>>>>>>Xet cluster2>>>>>>>Node=%d, co max_cost=%.4f, duoc chon lam CH2=%d",clusterNode2_[i], max_cost,CH2);
				}}

}//if k2>1
//-----------------The end of select CH2 for Cluster2-------------------
//-----------------Select CH3 for Cluster3-------------------
CH3=clusterNode3_[0];
if(k3>1){
for(int i=0;i<nn_;i++){cc1[i]=0.0;cc2[i]=0.0;cc3[i]=0.0;SP[i]=0.0; anfa_[i]=currentE_[nodeTT_[i]]/2;  pij[i][1]=0.0; pij[i][2]=0.0; pij[i][3]=0.0;}  //Init values

for (int i=0;i<k3;i++){if (currentE_[clusterNode3_[i]] > avg_Er3){cc1[i]=10*anfa_[clusterNode3_[i]]/avg_Er3;
	totalDist=0.1;for(int j=0;j<k3;j++){if (j!=i){totalDist=totalDist+nodesDist_[clusterNode3_[j]][nn_];}}
	cc2[i]= 1-10*nodesDist_[clusterNode3_[i]][nn_]/totalDist;
	totalDist=0.1;for(int j=0;j<k3;j++){if (j!=i){totalDist=totalDist+nodesDist_[clusterNode3_[i]][clusterNode3_[j]];}}
	cc3[i]=100*density[clusterNode3_[i]]/totalDist;
	if((cc1[i]+cc2[i]+cc3[i])!=0){pij[i][1]=cc1[i]/(cc1[i]+cc2[i]+cc3[i]);
							pij[i][2]=cc2[i]/(cc1[i]+cc2[i]+cc3[i]);
							pij[i][3]=cc3[i]/(cc1[i]+cc2[i]+cc3[i]);
	}
}}
//printf("\n/////cc1[i]=");for (int i=0;i<k3;i++){printf("%.3f, ",cc1[i]);}printf("\n/////cc2[i]=");for (int i=0;i<k3;i++){printf("%.3f, ",cc2[i]);}
//printf("\n/////cc3[i]=");for (int i=0;i<k3;i++){printf("%.3f, ",cc3[i]);}printf("\n/////pij[i][1]=");for (int i=0;i<k3;i++){printf("%.3f, ",pij[i][1]);}
//printf("\n/////pij[i][2]=");for (int i=0;i<k3;i++){printf("%.3f, ",pij[i][2]);}printf("\n/////pij[i][3]=");for (int i=0;i<k3;i++){printf("%.3f, ",pij[i][3]);}

for (int i=0;i<k3;i++){if(pij[i][1]>0){Hi[1]=Hi[1]+pij[i][1]*log(pij[i][1])/log(2);}
				if(pij[i][2]>0){Hi[2]=Hi[2]+pij[i][2]*log(pij[i][2])/log(2);}
				if(pij[i][3]>0){Hi[3]=Hi[3]+pij[i][3]*log(pij[i][3])/log(2);} //printf("\n-----------------------------Hi[1]=%.8f, Hi[2]=%.8f, Hi[3]=%.8f",Hi[1],Hi[2],Hi[3]);
}

Hi[1]= - (log(2)/log(k3))*Hi[1];
Hi[2]= - (log(2)/log(k3))*Hi[2];
Hi[3]= - (log(2)/log(k3))*Hi[3];

if((Hi[1]+Hi[2]+Hi[3])!=0){w1=Hi[1]/(Hi[1]+Hi[2]+Hi[3]);}
if((Hi[1]+Hi[2]+Hi[3])!=0){w2=Hi[2]/(Hi[1]+Hi[2]+Hi[3]);}
if((Hi[1]+Hi[2]+Hi[3])!=0){w3=Hi[3]/(Hi[1]+Hi[2]+Hi[3]);}
//printf("\n-----------------------------Hi[1]=%.8f, Hi[2]=%.8f, Hi[3]=%.8f, w1=%.8f, w2=%.8f, w3=%.8f\n",Hi[1],Hi[2],Hi[3],w1,w2,w3);
for (int i=0;i<k3;i++){ //printf("\n-----------------------------cc1[1]=%.8f, cc2[2]=%.8f, cc3[3]=%.8f, w1=%.8f, w2=%.8f, w3=%.8f, SP[i] =%.4f",cc1[1],cc2[2],cc3[3],w1,w2,w3,SP[i] );
	//SP[i] = pow(cc1[i],w1)+ pow(cc2[i],w2)+pow(cc3[i],w3); 
	SP[i] = cc1[i]*w1+ cc2[i]*w2+cc3[i]*w3; 
	printf("   SP[i] =%.4f",SP[i] );
}

for (int i=0;i<k3;i++){printf("Node=%d, SP:%.4f, ",clusterNode3_[i], SP[i]);}
max_cost=0.0;for (int i=0;i<k3;i++){if(max_cost<SP[i]){max_cost=SP[i]; CH3=clusterNode3_[i];
		printf("\n>>>>>>Xet cluster3>>>>>>>Node=%d, co max_cost=%.4f, duoc chon lam CH3=%d",clusterNode3_[i], max_cost,CH3);
				}}

}//if k3>1
//-----------------The end of select CH3 for Cluster3-------------------
//-----------------Select CH4 for Cluster4-------------------
CH4=clusterNode4_[0];
if(k4>1){
for(int i=0;i<nn_;i++){cc1[i]=0.0;cc2[i]=0.0;cc3[i]=0.0;SP[i]=0.0; anfa_[i]=currentE_[nodeTT_[i]]/2;  pij[i][1]=0.0; pij[i][2]=0.0; pij[i][3]=0.0;}  //Init values

for (int i=0;i<k4;i++){if (currentE_[clusterNode4_[i]] > avg_Er4){cc1[i]=10*anfa_[clusterNode4_[i]]/avg_Er4;
	totalDist=0.1;for(int j=0;j<k4;j++){if (j!=i){totalDist=totalDist+nodesDist_[clusterNode4_[j]][nn_];}}
	cc2[i]= 1-10*nodesDist_[clusterNode4_[i]][nn_]/totalDist;
	totalDist=0.1;for(int j=0;j<k4;j++){if (j!=i){totalDist=totalDist+nodesDist_[clusterNode4_[i]][clusterNode4_[j]];}}
	cc3[i]=100*density[clusterNode4_[i]]/totalDist;
	if((cc1[i]+cc2[i]+cc3[i])!=0){pij[i][1]=cc1[i]/(cc1[i]+cc2[i]+cc3[i]);
							pij[i][2]=cc2[i]/(cc1[i]+cc2[i]+cc3[i]);
							pij[i][3]=cc3[i]/(cc1[i]+cc2[i]+cc3[i]);
	}
}}
//printf("\n/////cc1[i]=");for (int i=0;i<k4;i++){printf("%.3f, ",cc1[i]);}printf("\n/////cc2[i]=");for (int i=0;i<k4;i++){printf("%.3f, ",cc2[i]);}
//printf("\n/////cc3[i]=");for (int i=0;i<k4;i++){printf("%.3f, ",cc3[i]);}printf("\n/////pij[i][1]=");for (int i=0;i<k4;i++){printf("%.3f, ",pij[i][1]);}
//printf("\n/////pij[i][2]=");for (int i=0;i<k4;i++){printf("%.3f, ",pij[i][2]);}printf("\n/////pij[i][3]=");for (int i=0;i<k4;i++){printf("%.3f, ",pij[i][3]);}

for (int i=0;i<k4;i++){if(pij[i][1]>0){Hi[1]=Hi[1]+pij[i][1]*log(pij[i][1])/log(2);}
				if(pij[i][2]>0){Hi[2]=Hi[2]+pij[i][2]*log(pij[i][2])/log(2);}
				if(pij[i][3]>0){Hi[3]=Hi[3]+pij[i][3]*log(pij[i][3])/log(2);} //printf("\n-----------------------------Hi[1]=%.8f, Hi[2]=%.8f, Hi[3]=%.8f",Hi[1],Hi[2],Hi[3]);
}

Hi[1]= - (log(2)/log(k4))*Hi[1];
Hi[2]= - (log(2)/log(k4))*Hi[2];
Hi[3]= - (log(2)/log(k4))*Hi[3];

if((Hi[1]+Hi[2]+Hi[3])!=0){w1=Hi[1]/(Hi[1]+Hi[2]+Hi[3]);}
if((Hi[1]+Hi[2]+Hi[3])!=0){w2=Hi[2]/(Hi[1]+Hi[2]+Hi[3]);}
if((Hi[1]+Hi[2]+Hi[3])!=0){w3=Hi[3]/(Hi[1]+Hi[2]+Hi[3]);}
//printf("\n-----------------------------Hi[1]=%.8f, Hi[2]=%.8f, Hi[3]=%.8f, w1=%.8f, w2=%.8f, w3=%.8f\n",Hi[1],Hi[2],Hi[3],w1,w2,w3);
for (int i=0;i<k4;i++){ //printf("\n-----------------------------cc1[1]=%.8f, cc2[2]=%.8f, cc3[3]=%.8f, w1=%.8f, w2=%.8f, w3=%.8f, SP[i] =%.4f",cc1[1],cc2[2],cc3[3],w1,w2,w3,SP[i] );
	//SP[i] = pow(cc1[i],w1)+ pow(cc2[i],w2)+pow(cc3[i],w3); 
	SP[i] = cc1[i]*w1+ cc2[i]*w2+cc3[i]*w3; 
	printf("   SP[i] =%.4f",SP[i] );
}

for (int i=0;i<k4;i++){printf("Node=%d, SP:%.4f, ",clusterNode4_[i], SP[i]);}
max_cost=0.0;for (int i=0;i<k4;i++){if(max_cost<SP[i]){max_cost=SP[i]; CH4=clusterNode4_[i];
		printf("\n>>>>>>Xet cluster4>>>>>>>Node=%d, co max_cost=%.4f, duoc chon lam CH4=%d",clusterNode4_[i], max_cost,CH4);
				}}

}//if k4>1
//-----------------The end of select CH4 for Cluster4-------------------

//-----------------Select CH5 for Cluster5-------------------
CH5=clusterNode5_[0];
if(k5>1){
for(int i=0;i<nn_;i++){cc1[i]=0.0;cc2[i]=0.0;cc3[i]=0.0;SP[i]=0.0; anfa_[i]=currentE_[nodeTT_[i]]/2;  pij[i][1]=0.0; pij[i][2]=0.0; pij[i][3]=0.0;}  //Init values

for (int i=0;i<k5;i++){if (currentE_[clusterNode5_[i]] > avg_Er5){cc1[i]=10*anfa_[clusterNode5_[i]]/avg_Er5;
	totalDist=0.1;for(int j=0;j<k5;j++){if (j!=i){totalDist=totalDist+nodesDist_[clusterNode5_[j]][nn_];}}
	cc2[i]= 1-10*nodesDist_[clusterNode5_[i]][nn_]/totalDist;
	totalDist=0.1;for(int j=0;j<k5;j++){if (j!=i){totalDist=totalDist+nodesDist_[clusterNode5_[i]][clusterNode5_[j]];}}
	cc3[i]=100*density[clusterNode5_[i]]/totalDist;
	if((cc1[i]+cc2[i]+cc3[i])!=0){pij[i][1]=cc1[i]/(cc1[i]+cc2[i]+cc3[i]);
							pij[i][2]=cc2[i]/(cc1[i]+cc2[i]+cc3[i]);
							pij[i][3]=cc3[i]/(cc1[i]+cc2[i]+cc3[i]);
	}
}}
//printf("\n/////cc1[i]=");for (int i=0;i<k5;i++){printf("%.3f, ",cc1[i]);}printf("\n/////cc2[i]=");for (int i=0;i<k5;i++){printf("%.3f, ",cc2[i]);}
//printf("\n/////cc3[i]=");for (int i=0;i<k5;i++){printf("%.3f, ",cc3[i]);}printf("\n/////pij[i][1]=");for (int i=0;i<k5;i++){printf("%.3f, ",pij[i][1]);}
//printf("\n/////pij[i][2]=");for (int i=0;i<k5;i++){printf("%.3f, ",pij[i][2]);}printf("\n/////pij[i][3]=");for (int i=0;i<k5;i++){printf("%.3f, ",pij[i][3]);}

for (int i=0;i<k5;i++){if(pij[i][1]>0){Hi[1]=Hi[1]+pij[i][1]*log(pij[i][1])/log(2);}
				if(pij[i][2]>0){Hi[2]=Hi[2]+pij[i][2]*log(pij[i][2])/log(2);}
				if(pij[i][3]>0){Hi[3]=Hi[3]+pij[i][3]*log(pij[i][3])/log(2);} //printf("\n-----------------------------Hi[1]=%.8f, Hi[2]=%.8f, Hi[3]=%.8f",Hi[1],Hi[2],Hi[3]);
}

Hi[1]= - (log(2)/log(k5))*Hi[1];
Hi[2]= - (log(2)/log(k5))*Hi[2];
Hi[3]= - (log(2)/log(k5))*Hi[3];

if((Hi[1]+Hi[2]+Hi[3])!=0){w1=Hi[1]/(Hi[1]+Hi[2]+Hi[3]);}
if((Hi[1]+Hi[2]+Hi[3])!=0){w2=Hi[2]/(Hi[1]+Hi[2]+Hi[3]);}
if((Hi[1]+Hi[2]+Hi[3])!=0){w3=Hi[3]/(Hi[1]+Hi[2]+Hi[3]);}
//printf("\n-----------------------------Hi[1]=%.8f, Hi[2]=%.8f, Hi[3]=%.8f, w1=%.8f, w2=%.8f, w3=%.8f\n",Hi[1],Hi[2],Hi[3],w1,w2,w3);
for (int i=0;i<k5;i++){ //printf("\n-----------------------------cc1[1]=%.8f, cc2[2]=%.8f, cc3[3]=%.8f, w1=%.8f, w2=%.8f, w3=%.8f, SP[i] =%.4f",cc1[1],cc2[2],cc3[3],w1,w2,w3,SP[i] );
	//SP[i] = pow(cc1[i],w1)+ pow(cc2[i],w2)+pow(cc3[i],w3); 
	SP[i] = cc1[i]*w1+ cc2[i]*w2+cc3[i]*w3; 
	printf("   SP[i] =%.4f",SP[i] );
}

for (int i=0;i<k5;i++){printf("Node=%d, SP:%.4f, ",clusterNode5_[i], SP[i]);}
max_cost=0.0;for (int i=0;i<k5;i++){if(max_cost<SP[i]){max_cost=SP[i]; CH5=clusterNode5_[i];
		printf("\n>>>>>>Xet cluster5>>>>>>>Node=%d, co max_cost=%.4f, duoc chon lam CH5=%d",clusterNode5_[i], max_cost,CH5);
				}}

}//if k5>1
//-----------------The end of select CH5 for Cluster5-------------------


//-----------------Select CH6 for Cluster6-------------------
CH6=clusterNode6_[0];
if(k6>1){
for(int i=0;i<nn_;i++){cc1[i]=0.0;cc2[i]=0.0;cc3[i]=0.0;SP[i]=0.0; anfa_[i]=currentE_[nodeTT_[i]]/2;  pij[i][1]=0.0; pij[i][2]=0.0; pij[i][3]=0.0;}  //Init values

for (int i=0;i<k6;i++){if (currentE_[clusterNode6_[i]] > avg_Er6){cc1[i]=10*anfa_[clusterNode6_[i]]/avg_Er6;
	totalDist=0.1;for(int j=0;j<k6;j++){if (j!=i){totalDist=totalDist+nodesDist_[clusterNode6_[j]][nn_];}}
	cc2[i]= 1-10*nodesDist_[clusterNode6_[i]][nn_]/totalDist;
	totalDist=0.1;for(int j=0;j<k6;j++){if (j!=i){totalDist=totalDist+nodesDist_[clusterNode6_[i]][clusterNode6_[j]];}}
	cc3[i]=100*density[clusterNode6_[i]]/totalDist;
	if((cc1[i]+cc2[i]+cc3[i])!=0){pij[i][1]=cc1[i]/(cc1[i]+cc2[i]+cc3[i]);
							pij[i][2]=cc2[i]/(cc1[i]+cc2[i]+cc3[i]);
							pij[i][3]=cc3[i]/(cc1[i]+cc2[i]+cc3[i]);
	}
}}
//printf("\n/////cc1[i]=");for (int i=0;i<k6;i++){printf("%.3f, ",cc1[i]);}printf("\n/////cc2[i]=");for (int i=0;i<k6;i++){printf("%.3f, ",cc2[i]);}
//printf("\n/////cc3[i]=");for (int i=0;i<k6;i++){printf("%.3f, ",cc3[i]);}printf("\n/////pij[i][1]=");for (int i=0;i<k6;i++){printf("%.3f, ",pij[i][1]);}
//printf("\n/////pij[i][2]=");for (int i=0;i<k6;i++){printf("%.3f, ",pij[i][2]);}printf("\n/////pij[i][3]=");for (int i=0;i<k6;i++){printf("%.3f, ",pij[i][3]);}

for (int i=0;i<k6;i++){if(pij[i][1]>0){Hi[1]=Hi[1]+pij[i][1]*log(pij[i][1])/log(2);}
				if(pij[i][2]>0){Hi[2]=Hi[2]+pij[i][2]*log(pij[i][2])/log(2);}
				if(pij[i][3]>0){Hi[3]=Hi[3]+pij[i][3]*log(pij[i][3])/log(2);} //printf("\n-----------------------------Hi[1]=%.8f, Hi[2]=%.8f, Hi[3]=%.8f",Hi[1],Hi[2],Hi[3]);
}

Hi[1]= - (log(2)/log(k6))*Hi[1];
Hi[2]= - (log(2)/log(k6))*Hi[2];
Hi[3]= - (log(2)/log(k6))*Hi[3];

if((Hi[1]+Hi[2]+Hi[3])!=0){w1=Hi[1]/(Hi[1]+Hi[2]+Hi[3]);}
if((Hi[1]+Hi[2]+Hi[3])!=0){w2=Hi[2]/(Hi[1]+Hi[2]+Hi[3]);}
if((Hi[1]+Hi[2]+Hi[3])!=0){w3=Hi[3]/(Hi[1]+Hi[2]+Hi[3]);}
//printf("\n-----------------------------Hi[1]=%.8f, Hi[2]=%.8f, Hi[3]=%.8f, w1=%.8f, w2=%.8f, w3=%.8f\n",Hi[1],Hi[2],Hi[3],w1,w2,w3);
for (int i=0;i<k6;i++){ //printf("\n-----------------------------cc1[1]=%.8f, cc2[2]=%.8f, cc3[3]=%.8f, w1=%.8f, w2=%.8f, w3=%.8f, SP[i] =%.4f",cc1[1],cc2[2],cc3[3],w1,w2,w3,SP[i] );
	//SP[i] = pow(cc1[i],w1)+ pow(cc2[i],w2)+pow(cc3[i],w3); 
	SP[i] = cc1[i]*w1+ cc2[i]*w2+cc3[i]*w3; 
	printf("   SP[i] =%.4f",SP[i] );
}

for (int i=0;i<k6;i++){printf("Node=%d, SP:%.4f, ",clusterNode6_[i], SP[i]);}
max_cost=0.0;for (int i=0;i<k6;i++){if(max_cost<SP[i]){max_cost=SP[i]; CH6=clusterNode6_[i];
		printf("\n>>>>>>Xet cluster6>>>>>>>Node=%d, co max_cost=%.4f, duoc chon lam CH6=%d",clusterNode6_[i], max_cost,CH6);
				}}

}//if k6>1
//-----------------The end of select CH6 for Cluster6-------------------
//-----------------Select CH7 for Cluster7-------------------
CH7=clusterNode7_[0];
if(k7>1){
for(int i=0;i<nn_;i++){cc1[i]=0.0;cc2[i]=0.0;cc3[i]=0.0;SP[i]=0.0; anfa_[i]=currentE_[nodeTT_[i]]/2;  pij[i][1]=0.0; pij[i][2]=0.0; pij[i][3]=0.0;}  //Init values

for (int i=0;i<k7;i++){if (currentE_[clusterNode7_[i]] > avg_Er7){cc1[i]=10*anfa_[clusterNode7_[i]]/avg_Er7;
	totalDist=0.1;for(int j=0;j<k7;j++){if (j!=i){totalDist=totalDist+nodesDist_[clusterNode7_[j]][nn_];}}
	cc2[i]= 1-10*nodesDist_[clusterNode7_[i]][nn_]/totalDist;
	totalDist=0.1;for(int j=0;j<k7;j++){if (j!=i){totalDist=totalDist+nodesDist_[clusterNode7_[i]][clusterNode7_[j]];}}
	cc3[i]=100*density[clusterNode7_[i]]/totalDist;
	if((cc1[i]+cc2[i]+cc3[i])!=0){pij[i][1]=cc1[i]/(cc1[i]+cc2[i]+cc3[i]);
							pij[i][2]=cc2[i]/(cc1[i]+cc2[i]+cc3[i]);
							pij[i][3]=cc3[i]/(cc1[i]+cc2[i]+cc3[i]);
	}
}}
//printf("\n/////cc1[i]=");for (int i=0;i<k7;i++){printf("%.3f, ",cc1[i]);}printf("\n/////cc2[i]=");for (int i=0;i<k7;i++){printf("%.3f, ",cc2[i]);}
//printf("\n/////cc3[i]=");for (int i=0;i<k7;i++){printf("%.3f, ",cc3[i]);}printf("\n/////pij[i][1]=");for (int i=0;i<k7;i++){printf("%.3f, ",pij[i][1]);}
//printf("\n/////pij[i][2]=");for (int i=0;i<k7;i++){printf("%.3f, ",pij[i][2]);}printf("\n/////pij[i][3]=");for (int i=0;i<k7;i++){printf("%.3f, ",pij[i][3]);}

for (int i=0;i<k7;i++){if(pij[i][1]>0){Hi[1]=Hi[1]+pij[i][1]*log(pij[i][1])/log(2);}
				if(pij[i][2]>0){Hi[2]=Hi[2]+pij[i][2]*log(pij[i][2])/log(2);}
				if(pij[i][3]>0){Hi[3]=Hi[3]+pij[i][3]*log(pij[i][3])/log(2);} //printf("\n-----------------------------Hi[1]=%.8f, Hi[2]=%.8f, Hi[3]=%.8f",Hi[1],Hi[2],Hi[3]);
}

Hi[1]= - (log(2)/log(k7))*Hi[1];
Hi[2]= - (log(2)/log(k7))*Hi[2];
Hi[3]= - (log(2)/log(k7))*Hi[3];

if((Hi[1]+Hi[2]+Hi[3])!=0){w1=Hi[1]/(Hi[1]+Hi[2]+Hi[3]);}
if((Hi[1]+Hi[2]+Hi[3])!=0){w2=Hi[2]/(Hi[1]+Hi[2]+Hi[3]);}
if((Hi[1]+Hi[2]+Hi[3])!=0){w3=Hi[3]/(Hi[1]+Hi[2]+Hi[3]);}
//printf("\n-----------------------------Hi[1]=%.8f, Hi[2]=%.8f, Hi[3]=%.8f, w1=%.8f, w2=%.8f, w3=%.8f\n",Hi[1],Hi[2],Hi[3],w1,w2,w3);
for (int i=0;i<k7;i++){ //printf("\n-----------------------------cc1[1]=%.8f, cc2[2]=%.8f, cc3[3]=%.8f, w1=%.8f, w2=%.8f, w3=%.8f, SP[i] =%.4f",cc1[1],cc2[2],cc3[3],w1,w2,w3,SP[i] );
	//SP[i] = pow(cc1[i],w1)+ pow(cc2[i],w2)+pow(cc3[i],w3); 
	SP[i] = cc1[i]*w1+ cc2[i]*w2+cc3[i]*w3; 
	printf("   SP[i] =%.4f",SP[i] );
}

//for (int i=0;i<k7;i++){printf("Node=%d, SP:%.4f, ",clusterNode7_[i], SP[i]);}
max_cost=0.0;for (int i=0;i<k7;i++){if(max_cost<SP[i]){max_cost=SP[i]; CH7=clusterNode7_[i];
		printf("\n>>>>>>Xet cluster7>>>>>>>Node=%d, co max_cost=%.4f, duoc chon lam CH7=%d",clusterNode7_[i], max_cost,CH7);
				}}

}//if k7>1
//-----------------The end of select CH7 for Cluster7-------------------
//-----------------Select CH8 for Cluster8-------------------
CH8=clusterNode8_[0];
if(k8>1){
for(int i=0;i<nn_;i++){cc1[i]=0.0;cc2[i]=0.0;cc3[i]=0.0;SP[i]=0.0; anfa_[i]=currentE_[nodeTT_[i]]/2;  pij[i][1]=0.0; pij[i][2]=0.0; pij[i][3]=0.0;}  //Init values

for (int i=0;i<k8;i++){if (currentE_[clusterNode8_[i]] > avg_Er8){cc1[i]=10*anfa_[clusterNode8_[i]]/avg_Er8;
	totalDist=0.1;for(int j=0;j<k8;j++){if (j!=i){totalDist=totalDist+nodesDist_[clusterNode8_[j]][nn_];}}
	cc2[i]= 1-10*nodesDist_[clusterNode8_[i]][nn_]/totalDist;
	totalDist=0.1;for(int j=0;j<k8;j++){if (j!=i){totalDist=totalDist+nodesDist_[clusterNode8_[i]][clusterNode8_[j]];}}
	cc3[i]=100*density[clusterNode8_[i]]/totalDist;
	if((cc1[i]+cc2[i]+cc3[i])!=0){pij[i][1]=cc1[i]/(cc1[i]+cc2[i]+cc3[i]);
							pij[i][2]=cc2[i]/(cc1[i]+cc2[i]+cc3[i]);
							pij[i][3]=cc3[i]/(cc1[i]+cc2[i]+cc3[i]);
	}
}}
//printf("\n/////cc1[i]=");for (int i=0;i<k8;i++){printf("%.3f, ",cc1[i]);}printf("\n/////cc2[i]=");for (int i=0;i<k8;i++){printf("%.3f, ",cc2[i]);}
//printf("\n/////cc3[i]=");for (int i=0;i<k8;i++){printf("%.3f, ",cc3[i]);}printf("\n/////pij[i][1]=");for (int i=0;i<k8;i++){printf("%.3f, ",pij[i][1]);}
//printf("\n/////pij[i][2]=");for (int i=0;i<k8;i++){printf("%.3f, ",pij[i][2]);}printf("\n/////pij[i][3]=");for (int i=0;i<k8;i++){printf("%.3f, ",pij[i][3]);}

for (int i=0;i<k8;i++){if(pij[i][1]>0){Hi[1]=Hi[1]+pij[i][1]*log(pij[i][1])/log(2);}
				if(pij[i][2]>0){Hi[2]=Hi[2]+pij[i][2]*log(pij[i][2])/log(2);}
				if(pij[i][3]>0){Hi[3]=Hi[3]+pij[i][3]*log(pij[i][3])/log(2);} //printf("\n-----------------------------Hi[1]=%.8f, Hi[2]=%.8f, Hi[3]=%.8f",Hi[1],Hi[2],Hi[3]);
}

Hi[1]= - (log(2)/log(k8))*Hi[1];
Hi[2]= - (log(2)/log(k8))*Hi[2];
Hi[3]= - (log(2)/log(k8))*Hi[3];

if((Hi[1]+Hi[2]+Hi[3])!=0){w1=Hi[1]/(Hi[1]+Hi[2]+Hi[3]);}
if((Hi[1]+Hi[2]+Hi[3])!=0){w2=Hi[2]/(Hi[1]+Hi[2]+Hi[3]);}
if((Hi[1]+Hi[2]+Hi[3])!=0){w3=Hi[3]/(Hi[1]+Hi[2]+Hi[3]);}
//printf("\n-----------------------------Hi[1]=%.8f, Hi[2]=%.8f, Hi[3]=%.8f, w1=%.8f, w2=%.8f, w3=%.8f\n",Hi[1],Hi[2],Hi[3],w1,w2,w3);
for (int i=0;i<k8;i++){ //printf("\n-----------------------------cc1[1]=%.8f, cc2[2]=%.8f, cc3[3]=%.8f, w1=%.8f, w2=%.8f, w3=%.8f, SP[i] =%.4f",cc1[1],cc2[2],cc3[3],w1,w2,w3,SP[i] );
	//SP[i] = pow(cc1[i],w1)+ pow(cc2[i],w2)+pow(cc3[i],w3); 
	SP[i] = cc1[i]*w1+ cc2[i]*w2+cc3[i]*w3; 
	printf("   SP[i] =%.4f",SP[i] );
}

//for (int i=0;i<k8;i++){printf("Node=%d, SP:%.4f, ",clusterNode8_[i], SP[i]);}
max_cost=0.0;for (int i=0;i<k8;i++){if(max_cost<SP[i]){max_cost=SP[i]; CH8=clusterNode8_[i];
		printf("\n>>>>>>Xet cluster8>>>>>>>Node=%d, co max_cost=%.4f, duoc chon lam CH8=%d",clusterNode8_[i], max_cost,CH8);
				}}

}//if k8>1
//-----------------The end of select CH8 for Cluster8-------------------
//-----------------Select CH9 for Cluster9-------------------
CH9=clusterNode9_[0];
if(k9>1){
for(int i=0;i<nn_;i++){cc1[i]=0.0;cc2[i]=0.0;cc3[i]=0.0;SP[i]=0.0; anfa_[i]=currentE_[nodeTT_[i]]/2;  pij[i][1]=0.0; pij[i][2]=0.0; pij[i][3]=0.0;}  //Init values

for (int i=0;i<k9;i++){if (currentE_[clusterNode9_[i]] > avg_Er9){cc1[i]=10*anfa_[clusterNode9_[i]]/avg_Er9;
	totalDist=0.1;for(int j=0;j<k9;j++){if (j!=i){totalDist=totalDist+nodesDist_[clusterNode9_[j]][nn_];}}
	cc2[i]= 1-10*nodesDist_[clusterNode9_[i]][nn_]/totalDist;
	totalDist=0.1;for(int j=0;j<k9;j++){if (j!=i){totalDist=totalDist+nodesDist_[clusterNode9_[i]][clusterNode9_[j]];}}
	cc3[i]=100*density[clusterNode9_[i]]/totalDist;
	if((cc1[i]+cc2[i]+cc3[i])!=0){pij[i][1]=cc1[i]/(cc1[i]+cc2[i]+cc3[i]);
							pij[i][2]=cc2[i]/(cc1[i]+cc2[i]+cc3[i]);
							pij[i][3]=cc3[i]/(cc1[i]+cc2[i]+cc3[i]);
	}
}}
//printf("\n/////cc1[i]=");for (int i=0;i<k9;i++){printf("%.3f, ",cc1[i]);}printf("\n/////cc2[i]=");for (int i=0;i<k9;i++){printf("%.3f, ",cc2[i]);}
//printf("\n/////cc3[i]=");for (int i=0;i<k9;i++){printf("%.3f, ",cc3[i]);}printf("\n/////pij[i][1]=");for (int i=0;i<k9;i++){printf("%.3f, ",pij[i][1]);}
//printf("\n/////pij[i][2]=");for (int i=0;i<k9;i++){printf("%.3f, ",pij[i][2]);}printf("\n/////pij[i][3]=");for (int i=0;i<k9;i++){printf("%.3f, ",pij[i][3]);}

for (int i=0;i<k9;i++){if(pij[i][1]>0){Hi[1]=Hi[1]+pij[i][1]*log(pij[i][1])/log(2);}
				if(pij[i][2]>0){Hi[2]=Hi[2]+pij[i][2]*log(pij[i][2])/log(2);}
				if(pij[i][3]>0){Hi[3]=Hi[3]+pij[i][3]*log(pij[i][3])/log(2);} //printf("\n-----------------------------Hi[1]=%.8f, Hi[2]=%.8f, Hi[3]=%.8f",Hi[1],Hi[2],Hi[3]);
}

Hi[1]= - (log(2)/log(k9))*Hi[1];
Hi[2]= - (log(2)/log(k9))*Hi[2];
Hi[3]= - (log(2)/log(k9))*Hi[3];

if((Hi[1]+Hi[2]+Hi[3])!=0){w1=Hi[1]/(Hi[1]+Hi[2]+Hi[3]);}
if((Hi[1]+Hi[2]+Hi[3])!=0){w2=Hi[2]/(Hi[1]+Hi[2]+Hi[3]);}
if((Hi[1]+Hi[2]+Hi[3])!=0){w3=Hi[3]/(Hi[1]+Hi[2]+Hi[3]);}
//printf("\n-----------------------------Hi[1]=%.8f, Hi[2]=%.8f, Hi[3]=%.8f, w1=%.8f, w2=%.8f, w3=%.8f\n",Hi[1],Hi[2],Hi[3],w1,w2,w3);
for (int i=0;i<k9;i++){ //printf("\n-----------------------------cc1[1]=%.8f, cc2[2]=%.8f, cc3[3]=%.8f, w1=%.8f, w2=%.8f, w3=%.8f, SP[i] =%.4f",cc1[1],cc2[2],cc3[3],w1,w2,w3,SP[i] );
	//SP[i] = pow(cc1[i],w1)+ pow(cc2[i],w2)+pow(cc3[i],w3); 
	SP[i] = cc1[i]*w1+ cc2[i]*w2+cc3[i]*w3; 
	printf("   SP[i] =%.4f",SP[i] );
}

//for (int i=0;i<k9;i++){printf("Node=%d, SP:%.4f, ",clusterNode9_[i], SP[i]);}
max_cost=0.0;for (int i=0;i<k9;i++){if(max_cost<SP[i]){max_cost=SP[i]; CH9=clusterNode9_[i];
		printf("\n>>>>>>Xet cluster9>>>>>>>Node=%d, co max_cost=%.4f, duoc chon lam CH9=%d",clusterNode9_[i], max_cost,CH9);
				}}

}//if k9>1
//-----------------The end of select CH9 for Cluster9-------------------


//--------------------------------------------------------------------
		printf("\n-clusterNode1: CH:%d (",CH1);for (int i = 0; i < k1; i++) {printf("%d  ",clusterNode1_[i]);}
		printf("\n-clusterNode2: CH:%d (",CH2);for (int i = 0; i < k2; i++) {printf("%d  ",clusterNode2_[i]);}
		printf("\n-clusterNode3: CH:%d (",CH3);for (int i = 0; i < k3; i++) {printf("%d  ",clusterNode3_[i]);}
		printf("\n-clusterNode4: CH:%d (",CH4);for (int i = 0; i < k4; i++) { printf("%d  ",clusterNode4_[i]);}
		printf("\n-clusterNode5: CH:%d (",CH5);for (int i = 0; i < k5; i++) { printf("%d  ",clusterNode5_[i]);}
		printf("\n-clusterNode6: CH:%d (",CH6);for (int i = 0; i < k6; i++) { printf("%d  ",clusterNode6_[i]);}
		printf("\n-clusterNode7: CH:%d (",CH7);for (int i = 0; i < k7; i++) { printf("%d  ",clusterNode7_[i]);}
		printf("\n-clusterNode8: CH:%d (",CH8);for (int i = 0; i < k8; i++) { printf("%d  ",clusterNode8_[i]);}
		printf("\n-clusterNode9: CH:%d (",CH9);for (int i = 0; i < k9; i++) { printf("%d  ",clusterNode9_[i]);}
		printf("\n-clusterNode10: CH:%d (",CH10);for (int i = 0; i < k10; i++) { printf("%d  ",clusterNode10_[i]);}

//------------------------------------end of DuyTan------------------------------
  /*
   * Find an initial set C of p_ nodes for the simulated annealing 
   * algoirthm. 
   */
//Select random p_ node to become Cluster Head
  int i = 0;
  int is_ok = 1;   // check to make sure all p_ nodes are distinct
  while (i < p_) {
    randnode = Random::integer(nn_); 
//Check the energy residual of node is greater than average energy of ll node
    if (eligible[randnode]) {
      is_ok = 1;
      for (int j=0; j<i; j++) 
        if (randnode == ch_index[j]) is_ok = 0;
      if (is_ok) {
        ch_index[i] = randnode;
        ch_X[i] = nodesX_[randnode];
        ch_Y[i] = nodesY_[randnode];
        i++;
      }
    } 
  }

  /* 
   * Find the cost of set C, the initial list of CH nodes and the
   *  assignment of nodes to clusters.
   */
  min_cost = find_min_dist(nodesX_, nodesY_, nn_,ch_X, ch_Y, p_, cluster_index, all_nodes);
  for (int i = 0; i < nn_; i++) {
    clusters[i] = ch_index[cluster_index[i]];
  }

  /* 
   * Iterate iters_ number of times to find the optimum set of cluster-head
   * nodes using simulated annealing.
   */
  for (int k = 0; k < iters_; k++) {
    /* 
     * Find a new set C' that is a set of nodes that are random 
     * perturbations of the (X,Y) coordinates of the nodes in C. 
     */
    for (int i = 0; i < p_; i++) {
      new_X[i] = ch_X[i] + Random::uniform(-max_epsilon_, max_epsilon_); 
      new_Y[i] = ch_Y[i] + Random::uniform(-max_epsilon_, max_epsilon_); 
    }
    /* 
     * Since the cluster-head nodes must exist, the new set must map to 
     * the nodes with the closest (X,Y)-corrdiates to create C'. 
     */ 
    find_min_dist(new_X, new_Y,p_, nodesX_, nodesY_, nn_, new_ch_index, eligible);
    for (int i = 0; i < p_; i++) {
      new_ch_X[i] = nodesX_[new_ch_index[i]];
      new_ch_Y[i] = nodesY_[new_ch_index[i]];
    }

    /* 
     * Find the cost of set C'.
     */
    cost = find_min_dist(nodesX_,nodesY_,nn_,new_ch_X,new_ch_Y,p_,cluster_index, all_nodes);
    /* 
     * If cost(C') < cost(C), C' becomes new optimum.  Otherwise, C' may
     * still become new optimum with a non-zero probability set below. 
     */
    ck = 1000 * exp(-k / 20);
    prob[k] = (cost < min_cost ? 1 : cost == min_cost ? 0 :
                                     exp(-(cost - min_cost) / ck));
    if (Random::uniform(0.0,1.0) <= prob[k]) {
      for (int i = 0; i < p_; i++) {
        ch_X[i] = new_ch_X[i];
        ch_Y[i] = new_ch_Y[i];
        ch_index[i] = new_ch_index[i];
      }
      min_cost = cost;
      last_iter = k;
      for (int i = 0; i < nn_; i++) {
        clusters[i] = new_ch_index[cluster_index[i]];
      }
    }
  }
  printf("\nMin_cost = %f\tlast_iter = %d\tCH:\n", min_cost, last_iter);
	double dd=0.0,Et=0.0;int nt=0;
  for (int i=0; i<p_; i++) {dd=nodeDist(ch_index[i], 100);Et=pktEnergy(3032, dd);
		if (Et>0) {nt=(int) currentE_[ch_index[i]] /Et/2;} else {nt=0;}
    printf("\n CH: %d (%f,%f), dist_=%.4f, Et(P,dd)=%.8f, nt=%d",  ch_index[i], ch_X[i], ch_Y[i],dd,Et,nt);
}
printf("\n--------------------------------------------***-------------------------------------------------");
//printf("\nTieu thu nang luong de truyen 01 goi tin size=3032 (byte) voi khoang cach d=");
  fflush(stdout);
//----------Added by DuyTan run devide 5 area---------------------------------------------
		

	for (int i = 0; i < nn_; i++) {clusters1[i]=-1;}
	for (int i = 0; i < k1; i++) {if ((currentE_[clusterNode1_[i]]>0)){clusters1[clusterNode1_[i]]=CH1;}}
	for (int i = 0; i < k2; i++) {if ((currentE_[clusterNode2_[i]]>0)){clusters1[clusterNode2_[i]]=CH2;}}
	for (int i = 0; i < k3; i++) {if ((currentE_[clusterNode3_[i]]>0)){clusters1[clusterNode3_[i]]=CH3;}}
	for (int i = 0; i < k4; i++) {if ((currentE_[clusterNode4_[i]]>0)){clusters1[clusterNode4_[i]]=CH4;}}
	for (int i = 0; i < k5; i++) {if ((currentE_[clusterNode5_[i]]>0)){clusters1[clusterNode5_[i]]=CH5;}}
	for (int i = 0; i < k6; i++) {if ((currentE_[clusterNode6_[i]]>0)){clusters1[clusterNode6_[i]]=CH6;}}
	for (int i = 0; i < k7; i++) {if ((currentE_[clusterNode7_[i]]>0)){clusters1[clusterNode7_[i]]=CH7;}}
	for (int i = 0; i < k8; i++) {if ((currentE_[clusterNode8_[i]]>0)){clusters1[clusterNode8_[i]]=CH8;}}
	for (int i = 0; i < k9; i++) {if ((currentE_[clusterNode9_[i]]>0)){clusters1[clusterNode9_[i]]=CH9;}}
	for (int i = 0; i < k10; i++) {if ((currentE_[clusterNode10_[i]]>0)){clusters1[clusterNode10_[i]]=CH10;}}
	//ch_index[0]=CH1;
	//ch_index[1]=CH2;
	//ch_index[2]=CH3;
	//ch_index[3]=CH4;
	//ch_index[4]=CH5;


//---------------------------------------------------
printf("\n---------------1-- clusters1[i] =");  for (int i = 0; i < nn_; i++) {printf("%d ",clusters1[i]);      } printf("-----\n");fflush(stdout);


int t1=0,t2=0,t3=0,t4=0,t5=0, t6=0,  t7=0,  t8=0,  t9=0,  t10=0,                 l1=0,l2=0;
//int k1=0,k2=0,k3=0,k4=0,k5=0;int tg=-1;
//int tree1_[101],tree2_[101],tree3_[101],tree4_[101],tree5_[101],d[101],Free[101],traceNode[101],next_node[101], hh[101];
//int allNode_[110];
for (int i=0; i<nn_; i++) {clusterTDMA_[i]=-1;next_node[i]=nn_; tree1_[i]=-1;tree2_[i]=-1;tree3_[i]=-1;tree4_[i]=-1;tree5_[i]=-1;tree6_[i]=-1;   tree7_[i]=-1; tree8_[i]=-1; tree9_[i]=-1; tree10_[i]=-1;          hh[i]=-1;allNode_[i]=-1; 
//for (int j=0; j<nn_; j++) nodesDist_[i][j]=0.0;
}

	for (int i=0; i<nn_; i++) { if (currentE_[i] > 0) {
		if ((i!=CH1)&&(clusters1[i]==CH1)){tree1_[t1+1]=i; clusterNode1_[t1]=i;t1++;}
		if ((i!=CH2)&&(clusters1[i]==CH2)){tree2_[t2+1]=i; clusterNode2_[t2]=i;t2++;}
		if ((i!=CH3)&&(clusters1[i]==CH3)){tree3_[t3+1]=i; clusterNode3_[t3]=i;t3++;}
		if ((i!=CH4)&&(clusters1[i]==CH4)){tree4_[t4+1]=i; clusterNode4_[t4]=i;t4++;}
		if ((i!=CH5)&&(clusters1[i]==CH5)){tree5_[t5+1]=i; clusterNode5_[t5]=i;t5++;}
		if ((i!=CH6)&&(clusters1[i]==CH6)){tree6_[t6+1]=i; clusterNode6_[t6]=i;t6++;}
		if ((i!=CH7)&&(clusters1[i]==CH7)){tree7_[t7+1]=i; clusterNode7_[t7]=i;t7++;}
		if ((i!=CH8)&&(clusters1[i]==CH8)){tree8_[t8+1]=i; clusterNode8_[t8]=i;t8++;}
		if ((i!=CH9)&&(clusters1[i]==CH9)){tree9_[t9+1]=i; clusterNode9_[t9]=i;t9++;}
		if ((i!=CH10)&&(clusters1[i]==CH10)){tree10_[t10+1]=i; clusterNode10_[t10]=i;t10++;}


	}}


//---------------------------------FORMATION MIN TREE PRIM ALGORITHM----------------------
	//---------------------------------FORMATION MIN TREE PRIM ALGORITHM----------------------
	int nt1=t1+1,nt2=t2+1,nt3=t3+1,nt4=t4+1,nt5=t5+1,nt6=t6+1, nt7=t7+1,nt8=t8+1,nt9=t9+1,nt10=t10+1;
//	int nt1=k1,nt2=k2,nt3=k3,nt4=k4,nt5=k5,nt6=k6,nt7=k7,nt8=k8,nt9=k9,nt10=k10;
	int u,v,min;

//------------------------------------------------------------------------------------------------
if ((CH1>=0)&&(CH1<nn_)){tree1_[0]=CH1;}
if ((CH2>=0)&&(CH2<nn_)){tree2_[0]=CH2;}
if ((CH3>=0)&&(CH3<nn_)){tree3_[0]=CH3;}
if ((CH4>=0)&&(CH4<nn_)){tree4_[0]=CH4;}
if ((CH5>=0)&&(CH5<nn_)){tree5_[0]=CH5;}
if ((CH6>=0)&&(CH6<nn_)){tree6_[0]=CH6;}
if ((CH7>=0)&&(CH7<nn_)){tree7_[0]=CH7;}
if ((CH8>=0)&&(CH8<nn_)){tree8_[0]=CH8;}
if ((CH9>=0)&&(CH9<nn_)){tree9_[0]=CH9;}
if ((CH10>=0)&&(CH10<nn_)){tree10_[0]=CH10;}


if (tree1_[0]<nn_){next_node[tree1_[0]]=nn_;}
if (tree2_[0]<nn_){next_node[tree2_[0]]=nn_;}
if (tree3_[0]<nn_){next_node[tree3_[0]]=nn_;}
if (tree4_[0]<nn_){next_node[tree4_[0]]=nn_;}
if (tree5_[0]<nn_){next_node[tree5_[0]]=nn_;}
if (tree6_[0]<nn_){next_node[tree6_[0]]=nn_;}
if (tree7_[0]<nn_){next_node[tree7_[0]]=nn_;}
if (tree8_[0]<nn_){next_node[tree8_[0]]=nn_;}
if (tree9_[0]<nn_){next_node[tree9_[0]]=nn_;}
if (tree10_[0]<nn_){next_node[tree10_[0]]=nn_;}



printf("\n----------------DANH SACH CAC NODES IN TREES nt1=%d, nt2=%d, nt3=%d, nt4=%d, nt5=%d, nt6=%d, nt7=%d, nt8=%d, nt9=%d, nt10=%d -----\n", nt1,nt2,nt3,nt4,nt5,nt6,nt7,nt8,nt9,nt10);fflush(stdout);
		printf("\n-tree1:%d CH:%d (",nt1,CH1);for (int i = 0; i < nt1; i++) {printf("%d ",tree1_[i]);}
		printf("\n-tree2:%d CH:%d (",nt2,CH2);for (int i = 0; i < nt2; i++) {printf("%d ",tree2_[i]);}
		printf("\n-tree3:%d CH:%d (",nt3,CH3);for (int i = 0; i < nt3; i++) {printf("%d ",tree3_[i]);}
		printf("\n-tree4:%d CH:%d (",nt4,CH4);for (int i = 0; i < nt4; i++) {printf("%d ",tree4_[i]);}
		printf("\n-tree5:%d CH:%d (",nt5,CH5);for (int i = 0; i < nt5; i++) {printf("%d ",tree5_[i]);}
		printf("\n-tree6:%d CH:%d (",nt6,CH6);for (int i = 0; i < nt6; i++) {printf("%d ",tree6_[i]);} 
		printf("\n-tree7:%d CH:%d (",nt7,CH7);for (int i = 0; i < nt7; i++) {printf("%d ",tree7_[i]);}
		printf("\n-tree8:%d CH:%d (",nt8,CH8);for (int i = 0; i < nt8; i++) {printf("%d ",tree8_[i]);}
		printf("\n-tree9:%d CH:%d (",nt9,CH9);for (int i = 0; i < nt9; i++) {printf("%d ",tree9_[i]);}
		printf("\n-tree10:%d CH:%d (",nt10,CH10);for (int i = 0; i < nt10; i++) {printf("%d ",tree10_[i]);} 
printf("\n");fflush(stdout);
//	printf("\ntree1_=");fflush(stdout);


//---------------------tree1---------------------------------------------------------------------------
if (nt1>1){
//	printf("\ntree1_=");fflush(stdout);
	for (int i=0; i<nn_; i++) { d[i]=9999;Free[i]=0;traceNode[i]=-1;}d[tree1_[0]]=0;
	//printf("\nd=");for (int i = 0; i < nn_; i++) {printf("%d ",d[i]);}
	//printf("\nFree=");for (int i = 0; i < nn_; i++) {printf("%d ",Free[i]);}printf("\n");fflush(stdout);
	
		for (int k=0; k<nt1; k++) {
			u=9999;min=9999;
			for (int i=0; i<nt1; i++) {
				if ((Free[tree1_[i]]==0)&&(d[tree1_[i]]<min)){
					min=d[tree1_[i]];
					u=tree1_[i];
				}
			}
				if (u==9999){break;}
				Free[u]=9;
				//printf("u=%d<--",u);fflush(stdout);
				
			for(int v=0;v<nt1;v++){ 
				//printf("Xet den nut: d(%d,%d)= %.4f \n", tree1_[v],u,nodeDist(tree1_[v], u));fflush(stdout);
				if ((Free[tree1_[v]]==0)&&(d[tree1_[v]]>nodeDist(tree1_[v], u))){
					d[tree1_[v]]=nodeDist(tree1_[v], u);
					traceNode[tree1_[v]]=u; //printf("\n");for (int ii = 0; ii < nn_; ii++) {printf("%d ",traceNode[ii]);}
				}
			}
		}
//Truy vet tree1
//	printf("\n------------------The minning tree1_:-----------\n");for (int i = 0; i < nt1; i++) {printf("%d ",tree1_[i]);}

printf("\nTrace After tree1_=");	for (int i = 0; i < nn_; i++) {
							if (traceNode[i]>=0){ printf("%d(%d) ",i,traceNode[i]);
								next_node[i]=traceNode[i];
							}}	printf("\n");fflush(stdout);

//	for(int v=1;v<nt1;v++){if (traceNode[tree3_[v]]>0) next_node[tree1_[v]]=traceNode[tree1_[v]];
//		printf("(%d---->%d),%.5f\n",tree1_[v],traceNode[tree1_[v]],nodeDist(tree1_[v],traceNode[tree1_[v]]));
//	}fflush(stdout);
//printf("\nAfter tree1_next_node=");for(int v=0;v<nn_;v++){if (next_node[v]>0)printf("%d(%d) ",v,next_node[v]);}
}
//---------------------tree2---------------------------------------------------------------------------
if (nt2>1){
//	printf("\ntree2_=");fflush(stdout);
	for (int i=0; i<nn_; i++) { d[i]=9999;Free[i]=0;traceNode[i]=-1;}d[tree2_[0]]=0;
	//printf("\nd=");for (int i = 0; i < nn_; i++) {printf("%d ",d[i]);}
	//printf("\nFree=");for (int i = 0; i < nn_; i++) {printf("%d ",Free[i]);}printf("\n");fflush(stdout);
	
		for (int k=0; k<nt2; k++) {
			u=9999;min=9999;
			for (int i=0; i<nt2; i++) {
				if ((Free[tree2_[i]]==0)&&(d[tree2_[i]]<min)){
					min=d[tree2_[i]];
					u=tree2_[i];
				}
			}
				if (u==9999){break;}
				Free[u]=9;
				//printf("\nDa chon duoc u=%d<--",u);fflush(stdout);
				//printf("u=%d<--",u);fflush(stdout);
			for(int v=0;v<nt2;v++){ 
				//printf("Xet den nut: d(%d,%d)= %.4f \n", tree2_[v],u,nodeDist(tree2_[v], u));fflush(stdout);
				if ((Free[tree2_[v]]==0)&&(d[tree2_[v]]>nodeDist(tree2_[v], u))){
					d[tree2_[v]]=nodeDist(tree2_[v], u);
					traceNode[tree2_[v]]=u; //printf("\n");for (int ii = 0; ii < nn_; ii++) {printf("%d ",traceNode[ii]);}
				}
			}
		}
//Truy vet tree2
	//printf("\n------------------The minning tree2_:-----------\n");for (int i = 0; i < nt2; i++) {printf("%d ",tree2_[i]);}
printf("\nTrace After tree2_=");	for (int i = 0; i < nn_; i++) {
							if (traceNode[i]>=0){ printf("%d(%d) ",i,traceNode[i]);
								next_node[i]=traceNode[i];
							}}	printf("\n");fflush(stdout);


//printf("\nAfter tree2_next_node=");for(int v=0;v<nn_;v++){if (next_node[v]>0)printf("%d(%d) ",v,next_node[v]);}
}
//---------------------tree3---------------------------------------------------------------------------
if (nt3>1){
//	printf("\ntree3_=");fflush(stdout);
	for (int i=0; i<nn_; i++) { d[i]=9999;Free[i]=0;traceNode[i]=-1;}d[tree3_[0]]=0;
	//printf("\nd=");for (int i = 0; i < nn_; i++) {printf("%d ",d[i]);}
	//printf("\nFree=");for (int i = 0; i < nn_; i++) {printf("%d ",Free[i]);}printf("\n");fflush(stdout);
	
		for (int k=0; k<nt3; k++) {
			u=9999;min=9999;
			for (int i=0; i<nt3; i++) {
				if ((Free[tree3_[i]]==0)&&(d[tree3_[i]]<min)){
					min=d[tree3_[i]];
					u=tree3_[i];
				}
			}
				if (u==9999){break;}
				Free[u]=9;
				//printf("\nDa chon duoc u=%d<--",u);fflush(stdout);
				//printf("u=%d<--",u);fflush(stdout);
			for(int v=0;v<nt3;v++){ 
				//printf("Xet den nut: d(%d,%d)= %.4f \n", tree3_[v],u,nodeDist(tree3_[v], u));fflush(stdout);
				if ((Free[tree3_[v]]==0)&&(d[tree3_[v]]>nodeDist(tree3_[v], u))){
					d[tree3_[v]]=nodeDist(tree3_[v], u);
					traceNode[tree3_[v]]=u; //printf("\n");for (int ii = 0; ii < nn_; ii++) {printf("%d ",traceNode[ii]);}
				}
			}
		}
//Truy vet tree3
	//printf("\n------------------The minning tree3_:-----------\n");for (int i = 0; i < nt3; i++) {printf("%d ",tree3_[i]);}
printf("\nTrace After tree3_=");	for (int i = 0; i < nn_; i++) {
							if (traceNode[i]>=0){printf("%d(%d) ",i,traceNode[i]);
								next_node[i]=traceNode[i];
							}}	printf("\n");fflush(stdout);

//printf("\nAfter tree3_next_node=");for(int v=0;v<nn_;v++){if (next_node[v]>0)printf("%d(%d) ",v,next_node[v]);}
}

//---------------------tree4---------------------------------------------------------------------------
if (nt4>1){
//	printf("\ntree4_=");fflush(stdout);
	for (int i=0; i<nn_; i++) { d[i]=9999;Free[i]=0;traceNode[i]=-1;}d[tree4_[0]]=0;
	//printf("\nd=");for (int i = 0; i < nn_; i++) {printf("%d ",d[i]);}
	//printf("\nFree=");for (int i = 0; i < nn_; i++) {printf("%d ",Free[i]);}printf("\n");fflush(stdout);
	
		for (int k=0; k<nt4; k++) {
			u=9999;min=9999;
			for (int i=0; i<nt4; i++) {
				if ((Free[tree4_[i]]==0)&&(d[tree4_[i]]<min)){
					min=d[tree4_[i]];
					u=tree4_[i];
				}
			}
				if (u==9999){break;}
				Free[u]=9;
				//printf("\nDa chon duoc u=%d<--",u);fflush(stdout);
				//printf("u=%d<--",u);fflush(stdout);
			for(int v=0;v<nt4;v++){ 
				//printf("Xet den nut: d(%d,%d)= %.4f \n", tree4_[v],u,nodeDist(tree4_[v], u));fflush(stdout);
				if ((Free[tree4_[v]]==0)&&(d[tree4_[v]]>nodeDist(tree4_[v], u))){
					d[tree4_[v]]=nodeDist(tree4_[v], u);
					traceNode[tree4_[v]]=u; //printf("\n");for (int ii = 0; ii < nn_; ii++) {printf("%d ",traceNode[ii]);}
				}
			}
		}
//Truy vet tree4
	//printf("\n------------------The minning tree4_:-----------\n");for (int i = 0; i < nt4; i++) {printf("%d ",tree4_[i]);}
printf("\nTrace After tree4_=");	for (int i = 0; i < nn_; i++) {
							if (traceNode[i]>=0){ printf("%d(%d) ",i,traceNode[i]);
								next_node[i]=traceNode[i];
							}}	printf("\n");fflush(stdout);

//printf("\nAfter tree4_next_node=");for(int v=0;v<nn_;v++){if (next_node[v]>0)printf("%d(%d) ",v,next_node[v]);}
}

//---------------------tree5---------------------------------------------------------------------------
if (nt5>1){
//	printf("\ntree5_=");fflush(stdout);
	for (int i=0; i<nn_; i++) { d[i]=9999;Free[i]=0;traceNode[i]=-1;}d[tree5_[0]]=0;
	//printf("\nd=");for (int i = 0; i < nn_; i++) {printf("%d ",d[i]);}
	//printf("\nFree=");for (int i = 0; i < nn_; i++) {printf("%d ",Free[i]);}printf("\n");fflush(stdout);
	
		for (int k=0; k<nt5; k++) {
			u=9999;min=9999;
			for (int i=0; i<nt5; i++) {
				if ((Free[tree5_[i]]==0)&&(d[tree5_[i]]<min)){
					min=d[tree5_[i]];
					u=tree5_[i];
				}
			}
				if (u==9999){break;}
				Free[u]=9;
				//printf("\nDa chon duoc u=%d<--",u);fflush(stdout);
				//printf("u=%d<--",u);fflush(stdout);
			for(int v=0;v<nt5;v++){ 
				//printf("Xet den nut: d(%d,%d)= %.4f \n", tree5_[v],u,nodeDist(tree5_[v], u));fflush(stdout);
				if ((Free[tree5_[v]]==0)&&(d[tree5_[v]]>nodeDist(tree5_[v], u))){
					d[tree5_[v]]=nodeDist(tree5_[v], u);
					traceNode[tree5_[v]]=u; //printf("\n");for (int ii = 0; ii < nn_; ii++) {printf("%d ",traceNode[ii]);}
				}
			}
		}

//Truy vet tree5

	//printf("\n------------------The minning tree5_:-----------\n");for (int i = 0; i < nt5; i++) {printf("%d ",tree5_[i]);}
printf("\nTrace After tree5_=");	for (int i = 0; i < nn_; i++) {
							if (traceNode[i]>=0){ printf("%d(%d) ",i,traceNode[i]);
								next_node[i]=traceNode[i];
							}}	printf("\n");fflush(stdout);
//printf("\nAfter tree5_next_node=");for(int v=0;v<nn_;v++){if (next_node[v]>0)printf("%d(%d) ",v,next_node[v]);}
//printf("\nAll tree next_node=");for(int v=0;v<nn_;v++){printf("%d(%d) ",v,next_node[v]);}fflush(stdout);
}

//---------------------tree6---------------------------------------------------------------------------
if (nt6>1){
//	printf("\ntree6_=");fflush(stdout);
	for (int i=0; i<nn_; i++) { d[i]=9999;Free[i]=0;traceNode[i]=-1;}d[tree6_[0]]=0;
	//printf("\nd=");for (int i = 0; i < nn_; i++) {printf("%d ",d[i]);}
	//printf("\nFree=");for (int i = 0; i < nn_; i++) {printf("%d ",Free[i]);}printf("\n");fflush(stdout);
	
		for (int k=0; k<nt6; k++) {
			u=9999;min=9999;
			for (int i=0; i<nt6; i++) {
				if ((Free[tree6_[i]]==0)&&(d[tree6_[i]]<min)){
					min=d[tree6_[i]];
					u=tree6_[i];
				}
			}
				if (u==9999){break;}
				Free[u]=9;
				//printf("\nDa chon duoc u=%d<--",u);fflush(stdout);
				//printf("u=%d<--",u);fflush(stdout);
			for(int v=0;v<nt6;v++){ 
				//printf("Xet den nut: d(%d,%d)= %.4f \n", tree6_[v],u,nodeDist(tree6_[v], u));fflush(stdout);
				if ((Free[tree6_[v]]==0)&&(d[tree6_[v]]>nodeDist(tree6_[v], u))){
					d[tree6_[v]]=nodeDist(tree6_[v], u);
					traceNode[tree6_[v]]=u; //printf("\n");for (int ii = 0; ii < nn_; ii++) {printf("%d ",traceNode[ii]);}
				}
			}
		}

//Truy vet tree6

	//printf("\n------------------The minning tree6_:-----------\n");for (int i = 0; i < nt6; i++) {printf("%d ",tree6_[i]);}
printf("\nTrace After tree6_=");	for (int i = 0; i < nn_; i++) {
							if (traceNode[i]>=0){ printf("%d(%d) ",i,traceNode[i]);
								next_node[i]=traceNode[i];
							}}	printf("\n");fflush(stdout);
//printf("\nAfter tree6_next_node=");for(int v=0;v<nn_;v++){if (next_node[v]>0)printf("%d(%d) ",v,next_node[v]);}
//printf("\nAll tree next_node=");for(int v=0;v<nn_;v++){printf("%d(%d) ",v,next_node[v]);}fflush(stdout);
}
//---------------------tree7---------------------------------------------------------------------------
if (nt7>1){
//	printf("\ntree7_=");fflush(stdout);
	for (int i=0; i<nn_; i++) { d[i]=9999;Free[i]=0;traceNode[i]=-1;}d[tree7_[0]]=0;
	//printf("\nd=");for (int i = 0; i < nn_; i++) {printf("%d ",d[i]);}
	//printf("\nFree=");for (int i = 0; i < nn_; i++) {printf("%d ",Free[i]);}printf("\n");fflush(stdout);
	
		for (int k=0; k<nt7; k++) {
			u=9999;min=9999;
			for (int i=0; i<nt7; i++) {
				if ((Free[tree7_[i]]==0)&&(d[tree7_[i]]<min)){
					min=d[tree7_[i]];
					u=tree7_[i];
				}
			}
				if (u==9999){break;}
				Free[u]=9;
				//printf("\nDa chon duoc u=%d<--",u);fflush(stdout);
				//printf("u=%d<--",u);fflush(stdout);
			for(int v=0;v<nt7;v++){ 
				//printf("Xet den nut: d(%d,%d)= %.4f \n", tree7_[v],u,nodeDist(tree7_[v], u));fflush(stdout);
				if ((Free[tree7_[v]]==0)&&(d[tree7_[v]]>nodeDist(tree7_[v], u))){
					d[tree7_[v]]=nodeDist(tree7_[v], u);
					traceNode[tree7_[v]]=u; //printf("\n");for (int ii = 0; ii < nn_; ii++) {printf("%d ",traceNode[ii]);}
				}
			}
		}

//Truy vet tree7

	//printf("\n------------------The minning tree7_:-----------\n");for (int i = 0; i < nt7; i++) {printf("%d ",tree7_[i]);}
printf("\nTrace After tree7_=");	for (int i = 0; i < nn_; i++) {
							if (traceNode[i]>=0){ printf("%d(%d) ",i,traceNode[i]);
								next_node[i]=traceNode[i];
							}}	printf("\n");fflush(stdout);
//printf("\nAfter tree7_next_node=");for(int v=0;v<nn_;v++){if (next_node[v]>0)printf("%d(%d) ",v,next_node[v]);}
//printf("\nAll tree next_node=");for(int v=0;v<nn_;v++){printf("%d(%d) ",v,next_node[v]);}fflush(stdout);
}

//---------------------tree8---------------------------------------------------------------------------
if (nt8>1){
//	printf("\ntree8_=");fflush(stdout);
	for (int i=0; i<nn_; i++) { d[i]=9999;Free[i]=0;traceNode[i]=-1;}d[tree8_[0]]=0;
	//printf("\nd=");for (int i = 0; i < nn_; i++) {printf("%d ",d[i]);}
	//printf("\nFree=");for (int i = 0; i < nn_; i++) {printf("%d ",Free[i]);}printf("\n");fflush(stdout);
	
		for (int k=0; k<nt8; k++) {
			u=9999;min=9999;
			for (int i=0; i<nt8; i++) {
				if ((Free[tree8_[i]]==0)&&(d[tree8_[i]]<min)){
					min=d[tree8_[i]];
					u=tree8_[i];
				}
			}
				if (u==9999){break;}
				Free[u]=9;
				//printf("\nDa chon duoc u=%d<--",u);fflush(stdout);
				//printf("u=%d<--",u);fflush(stdout);
			for(int v=0;v<nt8;v++){ 
				//printf("Xet den nut: d(%d,%d)= %.4f \n", tree8_[v],u,nodeDist(tree8_[v], u));fflush(stdout);
				if ((Free[tree8_[v]]==0)&&(d[tree8_[v]]>nodeDist(tree8_[v], u))){
					d[tree8_[v]]=nodeDist(tree8_[v], u);
					traceNode[tree8_[v]]=u; //printf("\n");for (int ii = 0; ii < nn_; ii++) {printf("%d ",traceNode[ii]);}
				}
			}
		}

//Truy vet tree8

	//printf("\n------------------The minning tree8_:-----------\n");for (int i = 0; i < nt8; i++) {printf("%d ",tree8_[i]);}
printf("\nTrace After tree8_=");	for (int i = 0; i < nn_; i++) {
							if (traceNode[i]>=0){ printf("%d(%d) ",i,traceNode[i]);
								next_node[i]=traceNode[i];
							}}	printf("\n");fflush(stdout);
//printf("\nAfter tree8_next_node=");for(int v=0;v<nn_;v++){if (next_node[v]>0)printf("%d(%d) ",v,next_node[v]);}
//printf("\nAll tree next_node=");for(int v=0;v<nn_;v++){printf("%d(%d) ",v,next_node[v]);}fflush(stdout);
}

//---------------------tree9---------------------------------------------------------------------------
if (nt9>1){
//	printf("\ntree9_=");fflush(stdout);
	for (int i=0; i<nn_; i++) { d[i]=9999;Free[i]=0;traceNode[i]=-1;}d[tree9_[0]]=0;
	//printf("\nd=");for (int i = 0; i < nn_; i++) {printf("%d ",d[i]);}
	//printf("\nFree=");for (int i = 0; i < nn_; i++) {printf("%d ",Free[i]);}printf("\n");fflush(stdout);
	
		for (int k=0; k<nt9; k++) {
			u=9999;min=9999;
			for (int i=0; i<nt9; i++) {
				if ((Free[tree9_[i]]==0)&&(d[tree9_[i]]<min)){
					min=d[tree9_[i]];
					u=tree9_[i];
				}
			}
				if (u==9999){break;}
				Free[u]=9;
				//printf("\nDa chon duoc u=%d<--",u);fflush(stdout);
				//printf("u=%d<--",u);fflush(stdout);
			for(int v=0;v<nt9;v++){ 
				//printf("Xet den nut: d(%d,%d)= %.4f \n", tree9_[v],u,nodeDist(tree9_[v], u));fflush(stdout);
				if ((Free[tree9_[v]]==0)&&(d[tree9_[v]]>nodeDist(tree9_[v], u))){
					d[tree9_[v]]=nodeDist(tree9_[v], u);
					traceNode[tree9_[v]]=u; //printf("\n");for (int ii = 0; ii < nn_; ii++) {printf("%d ",traceNode[ii]);}
				}
			}
		}

//Truy vet tree9

	//printf("\n------------------The minning tree9_:-----------\n");for (int i = 0; i < nt9; i++) {printf("%d ",tree9_[i]);}
printf("\nTrace After tree9_=");	for (int i = 0; i < nn_; i++) {
							if (traceNode[i]>=0){ printf("%d(%d) ",i,traceNode[i]);
								next_node[i]=traceNode[i];
							}}	printf("\n");fflush(stdout);
//printf("\nAfter tree9_next_node=");for(int v=0;v<nn_;v++){if (next_node[v]>0)printf("%d(%d) ",v,next_node[v]);}
printf("\nAll tree next_node=");for(int v=0;v<nn_;v++){printf("%d(%d) ",v,next_node[v]);}fflush(stdout);
}
//----------------------------------------------------end of formation tree---------------------------------------------------------------------------------------


//----------------------------------------------------end of formation tree---------------------------------------------------------------------------------------
		printf("\n------DANH SACH CAC NODES END TREE k1=%d, k2=%d, k3=%d,k4=%d,k5=%d,k6=%d,k7=%d,k8=%d,k9=%d,k10=%d",k1,k2,k3,k4,k5,k6,k7,k8,k9,k10);
		printf("\n-clusterNode1: CH:%d (",CH1);for (int i = 0; i < t1; i++) {if (clusterNode1_[i]>=0) printf("%d ",clusterNode1_[i]);}
		printf("\n-clusterNode2: CH:%d (",CH2);for (int i = 0; i < t2; i++) {if (clusterNode2_[i]>=0) printf("%d ",clusterNode2_[i]);}
		printf("\n-clusterNode3: CH:%d (",CH3);for (int i = 0; i < t3; i++) {if (clusterNode3_[i]>=0) printf("%d ",clusterNode3_[i]);}
		printf("\n-clusterNode4: CH:%d (",CH4);for (int i = 0; i < t4; i++) {if (clusterNode4_[i]>=0) printf("%d ",clusterNode4_[i]);}
		printf("\n-clusterNode5: CH:%d (",CH5);for (int i = 0; i < t5; i++) {if (clusterNode5_[i]>=0) printf("%d ",clusterNode5_[i]);}
		printf("\n-clusterNode6: CH:%d (",CH6);for (int i = 0; i < t6; i++) {if (clusterNode6_[i]>=0) printf("%d ",clusterNode6_[i]);}
		printf("\n-clusterNode7: CH:%d (",CH7);for (int i = 0; i < t7; i++) {if (clusterNode7_[i]>=0) printf("%d ",clusterNode7_[i]);}
		printf("\n-clusterNode8: CH:%d (",CH8);for (int i = 0; i < t8; i++) {if (clusterNode8_[i]>=0) printf("%d ",clusterNode8_[i]);}
		printf("\n-clusterNode9: CH:%d (",CH9);for (int i = 0; i < t9; i++) {if (clusterNode9_[i]>=0) printf("%d ",clusterNode9_[i]);}
		printf("\n-clusterNode10: CH:%d (",CH10);for (int i = 0; i < t10; i++) {if (clusterNode10_[i]>=0) printf("%d ",clusterNode10_[i]);}


printf("\n------DANH SACH CAC NODES IN CLUSTERS SORTED t1=%d, t2=%d, t3=%d,t4=%d,t5=%d,t6=%d  ,t7=%d,t8=%d,t9=%d, t10=%d      \n",t1,t2,t3,t4,t5,t6,t7,t8,t9,t10);
 fflush(stdout);

//Sort all clusters to TDMA schedule

if ((CH1>=0)&&(CH1<nn_)) {clusterNode1_[t1]=CH1;t1++;}
if ((CH2>=0)&&(CH2<nn_)) {clusterNode2_[t2]=CH2;t2++;}
if ((CH3>=0)&&(CH3<nn_)) {clusterNode3_[t3]=CH3;t3++;}
if ((CH4>=0)&&(CH4<nn_)) {clusterNode4_[t4]=CH4;t4++;}
if ((CH5>=0)&&(CH5<nn_)) {clusterNode5_[t5]=CH5;t5++;}
if ((CH6>=0)&&(CH6<nn_)) {clusterNode6_[t6]=CH6;t6++;}
if ((CH7>=0)&&(CH7<nn_)) {clusterNode7_[t7]=CH7;t7++;}
if ((CH8>=0)&&(CH8<nn_)) {clusterNode8_[t8]=CH8;t8++;}
if ((CH9>=0)&&(CH9<nn_)) {clusterNode9_[t9]=CH9;t9++;}
if ((CH10>=0)&&(CH10<nn_)) {clusterNode10_[t10]=CH10;t10++;}


//----------Get distance for all node in cluster 1 before sorting
double ddi=0.0,ddj=0.0,maxd=0.0;int vitri=0;int yy=0;
// ----------------------Sort for cluster 1---------------

//printf("\n ---Kiem tra ma tran nodeDist[][] cho cluster 1\n");yy=0;
for (int i = 0; i < t1; i++) {nodesDist_[clusterNode1_[i]][CH1]=getDist(nodesX_[clusterNode1_[i]],nodesY_[clusterNode1_[i]],nodesX_[CH1],nodesY_[CH1]);
printf("%d->%d,(%.4f)  ",clusterNode1_[i],CH1,nodesDist_[clusterNode1_[i]][CH1]);
}
 
do {	yy++;
	for (int i = 0; i < t1; i++) {
		for (int j = 1; j < t1; j++){if (clusterNode1_[j]==next_node[clusterNode1_[i]]){
//	printf("\n------da tim thay-%d(%.4f)->%d(%.4f)=%d,----------yy=%d ", clusterNode1_[i],nodesDist_[clusterNode1_[i]][CH1],clusterNode1_[j],nodesDist_[clusterNode1_[j]][CH1],next_node[clusterNode1_[i]],yy);
		if (nodesDist_[clusterNode1_[i]][CH1]<nodesDist_[clusterNode1_[j]][CH1])	nodesDist_[clusterNode1_[i]][CH1]=nodesDist_[clusterNode1_[j]][CH1]+1;
	}}}

} while(yy<t1);
//printf("\n ---Kiem tra ma tran nodeDist[][]\n");for (int i = 0; i < t1; i++) {printf("%d->%d,(%.4f)  ",clusterNode1_[i],CH1,nodesDist_[clusterNode1_[i]][CH1]);}

//------------------Begin sortting
if (t1>1){
	for (int i = 0; i < t1-1; i++) {ddi=nodesDist_[clusterNode1_[i]][CH1]; maxd=0.0;
	for (int j = i+1; j < t1; j++) {ddj= nodesDist_[clusterNode1_[j]][CH1]; 		
		if (ddj>maxd){maxd=ddj; vitri=j;}
		//printf("\n---j=%d-maxd=%.4f-vitri=%d-: ddi[%d->%d]=%.3f, ddj[%d->%d]=%.3f",j,maxd,vitri,clusterNode1_[i],CH1,ddi,clusterNode1_[j],CH1,ddj);
	}
		ddj=nodesDist_[clusterNode1_[vitri]][CH1]; 
		if (ddj>ddi) {	tg=clusterNode1_[i];clusterNode1_[i]=clusterNode1_[vitri];clusterNode1_[vitri]=tg;	}
	}
}


//---------------------------- Sort for cluster2
// ----------------------Sort for cluster 2---------------
ddi=0.0;ddj=0.0;maxd=0.0;vitri=0;yy=0;
//printf("\n ---Kiem tra ma tran nodeDist[][] cho cluster 2\n");yy=0;
for (int i = 0; i < t2; i++) {nodesDist_[clusterNode2_[i]][CH2]=getDist(nodesX_[clusterNode2_[i]],nodesY_[clusterNode2_[i]],nodesX_[CH2],nodesY_[CH2]);
printf("%d->%d,(%.4f)  ",clusterNode2_[i],CH2,nodesDist_[clusterNode2_[i]][CH2]);
}
 
do {	yy++;
	for (int i = 0; i < t2; i++) {
		for (int j = 1; j < t2; j++){if (clusterNode2_[j]==next_node[clusterNode2_[i]]){
//	printf("\n------da tim thay-%d(%.4f)->%d(%.4f)=%d,----------yy=%d ", clusterNode2_[i],nodesDist_[clusterNode2_[i]][CH2],clusterNode2_[j],nodesDist_[clusterNode2_[j]][CH2],next_node[clusterNode2_[i]],yy);
		if (nodesDist_[clusterNode2_[i]][CH2]<nodesDist_[clusterNode2_[j]][CH2])	nodesDist_[clusterNode2_[i]][CH2]=nodesDist_[clusterNode2_[j]][CH2]+1;
	}}}

} while(yy<t2);
//printf("\n ---Kiem tra ma tran nodeDist[][]\n");for (int i = 0; i < t2; i++) {printf("%d->%d,(%.4f)  ",clusterNode2_[i],CH2,nodesDist_[clusterNode2_[i]][CH2]);}

//------------------Begin sortting
if (t2>1){
	for (int i = 0; i < t2-1; i++) {ddi=nodesDist_[clusterNode2_[i]][CH2]; maxd=0.0;
	for (int j = i+1; j < t2; j++) {ddj= nodesDist_[clusterNode2_[j]][CH2]; 		
		if (ddj>maxd){maxd=ddj; vitri=j;}
		//printf("\n---j=%d-maxd=%.4f-vitri=%d-: ddi[%d->%d]=%.3f, ddj[%d->%d]=%.3f",j,maxd,vitri,clusterNode2_[i],CH2,ddi,clusterNode2_[j],CH2,ddj);
	}
		ddj=nodesDist_[clusterNode2_[vitri]][CH2]; 
		if (ddj>ddi) {	tg=clusterNode2_[i];clusterNode2_[i]=clusterNode2_[vitri];clusterNode2_[vitri]=tg;	}
	}
}

// //----------------------------Sort for cluster3
// ----------------------Sort for cluster 3---------------
ddi=0.0;ddj=0.0;maxd=0.0;vitri=0;yy=0;
//printf("\n ---Kiem tra ma tran nodeDist[][] cho cluster 3\n");yy=0;
for (int i = 0; i < t3; i++) {nodesDist_[clusterNode3_[i]][CH3]=getDist(nodesX_[clusterNode3_[i]],nodesY_[clusterNode3_[i]],nodesX_[CH3],nodesY_[CH3]);
printf("%d->%d,(%.4f)  ",clusterNode3_[i],CH3,nodesDist_[clusterNode3_[i]][CH3]);
}
 
do {	yy++;
	for (int i = 0; i < t3; i++) {
		for (int j = 1; j < t3; j++){if (clusterNode3_[j]==next_node[clusterNode3_[i]]){
//	printf("\n------da tim thay-%d(%.4f)->%d(%.4f)=%d,----------yy=%d ", clusterNode3_[i],nodesDist_[clusterNode3_[i]][CH3],clusterNode3_[j],nodesDist_[clusterNode3_[j]][CH3],next_node[clusterNode3_[i]],yy);
		if (nodesDist_[clusterNode3_[i]][CH3]<nodesDist_[clusterNode3_[j]][CH3])	nodesDist_[clusterNode3_[i]][CH3]=nodesDist_[clusterNode3_[j]][CH3]+1;
	}}}

} while(yy<t3);
//printf("\n ---Kiem tra ma tran nodeDist[][]\n");for (int i = 0; i < t3; i++) {printf("%d->%d,(%.4f)  ",clusterNode3_[i],CH3,nodesDist_[clusterNode3_[i]][CH3]);}

//------------------Begin sortting
if (t3>1){
	for (int i = 0; i < t3-1; i++) {ddi=nodesDist_[clusterNode3_[i]][CH3]; maxd=0.0;
	for (int j = i+1; j < t3; j++) {ddj= nodesDist_[clusterNode3_[j]][CH3]; 		
		if (ddj>maxd){maxd=ddj; vitri=j;}
		//printf("\n---j=%d-maxd=%.4f-vitri=%d-: ddi[%d->%d]=%.3f, ddj[%d->%d]=%.3f",j,maxd,vitri,clusterNode3_[i],CH3,ddi,clusterNode3_[j],CH3,ddj);
	}
		ddj=nodesDist_[clusterNode3_[vitri]][CH3]; 
		if (ddj>ddi) {	tg=clusterNode3_[i];clusterNode3_[i]=clusterNode3_[vitri];clusterNode3_[vitri]=tg;	}
	}
}

//---------------------------- Sort for cluster4
// ----------------------Sort for cluster 4---------------
ddi=0.0;ddj=0.0;maxd=0.0;vitri=0;yy=0;
//printf("\n ---Kiem tra ma tran nodeDist[][] cho cluster 4\n");yy=0;
for (int i = 0; i < t4; i++) {nodesDist_[clusterNode4_[i]][CH4]=getDist(nodesX_[clusterNode4_[i]],nodesY_[clusterNode4_[i]],nodesX_[CH4],nodesY_[CH4]);
printf("%d->%d,(%.4f)  ",clusterNode4_[i],CH4,nodesDist_[clusterNode4_[i]][CH4]);
}
 
do {	yy++;
	for (int i = 0; i < t4; i++) {
		for (int j = 1; j < t4; j++){if (clusterNode4_[j]==next_node[clusterNode4_[i]]){
//	printf("\n------da tim thay-%d(%.4f)->%d(%.4f)=%d,----------yy=%d ", clusterNode4_[i],nodesDist_[clusterNode4_[i]][CH4],clusterNode4_[j],nodesDist_[clusterNode4_[j]][CH4],next_node[clusterNode4_[i]],yy);
		if (nodesDist_[clusterNode4_[i]][CH4]<nodesDist_[clusterNode4_[j]][CH4])	nodesDist_[clusterNode4_[i]][CH4]=nodesDist_[clusterNode4_[j]][CH4]+1;
	}}}

} while(yy<t4);
//printf("\n ---Kiem tra ma tran nodeDist[][]\n");for (int i = 0; i < t4; i++) {printf("%d->%d,(%.4f)  ",clusterNode4_[i],CH4,nodesDist_[clusterNode4_[i]][CH4]);}

//------------------Begin sortting
if (t4>1){
	for (int i = 0; i < t4-1; i++) {ddi=nodesDist_[clusterNode4_[i]][CH4]; maxd=0.0;
	for (int j = i+1; j < t4; j++) {ddj= nodesDist_[clusterNode4_[j]][CH4]; 		
		if (ddj>maxd){maxd=ddj; vitri=j;}
		//printf("\n---j=%d-maxd=%.4f-vitri=%d-: ddi[%d->%d]=%.4f, ddj[%d->%d]=%.4f",j,maxd,vitri,clusterNode4_[i],CH4,ddi,clusterNode4_[j],CH4,ddj);
	}
		ddj=nodesDist_[clusterNode4_[vitri]][CH4]; 
		if (ddj>ddi) {	tg=clusterNode4_[i];clusterNode4_[i]=clusterNode4_[vitri];clusterNode4_[vitri]=tg;	}
	}
}


// Sort for cluster5
// ----------------------Sort for cluster 5---------------
ddi=0.0;ddj=0.0;maxd=0.0;vitri=0;yy=0;
//printf("\n ---Kiem tra ma tran nodeDist[][] cho cluster 5\n");yy=0;
for (int i = 0; i < t5; i++) {nodesDist_[clusterNode5_[i]][CH5]=getDist(nodesX_[clusterNode5_[i]],nodesY_[clusterNode5_[i]],nodesX_[CH5],nodesY_[CH5]);
printf("%d->%d,(%.5f)  ",clusterNode5_[i],CH5,nodesDist_[clusterNode5_[i]][CH5]);
}
 
do {	yy++;
	for (int i = 0; i < t5; i++) {
		for (int j = 1; j < t5; j++){if (clusterNode5_[j]==next_node[clusterNode5_[i]]){
//	printf("\n------da tim thay-%d(%.5f)->%d(%.5f)=%d,----------yy=%d ", clusterNode5_[i],nodesDist_[clusterNode5_[i]][CH5],clusterNode5_[j],nodesDist_[clusterNode5_[j]][CH5],next_node[clusterNode5_[i]],yy);
		if (nodesDist_[clusterNode5_[i]][CH5]<nodesDist_[clusterNode5_[j]][CH5])	nodesDist_[clusterNode5_[i]][CH5]=nodesDist_[clusterNode5_[j]][CH5]+1;
	}}}

} while(yy<t5);
//printf("\n ---Kiem tra ma tran nodeDist[][]\n");for (int i = 0; i < t5; i++) {printf("%d->%d,(%.5f)  ",clusterNode5_[i],CH5,nodesDist_[clusterNode5_[i]][CH5]);}

//------------------Begin sortting
if (t5>1){
	for (int i = 0; i < t5-1; i++) {ddi=nodesDist_[clusterNode5_[i]][CH5]; maxd=0.0;
	for (int j = i+1; j < t5; j++) {ddj= nodesDist_[clusterNode5_[j]][CH5]; 		
		if (ddj>maxd){maxd=ddj; vitri=j;}
		//printf("\n---j=%d-maxd=%.5f-vitri=%d-: ddi[%d->%d]=%.5f, ddj[%d->%d]=%.5f",j,maxd,vitri,clusterNode5_[i],CH5,ddi,clusterNode5_[j],CH5,ddj);
	}
		ddj=nodesDist_[clusterNode5_[vitri]][CH5]; 
		if (ddj>ddi) {	tg=clusterNode5_[i];clusterNode5_[i]=clusterNode5_[vitri];clusterNode5_[vitri]=tg;	}
	}
}


// Sort for cluster6
// ----------------------Sort for cluster 6---------------
ddi=0.0;ddj=0.0;maxd=0.0;vitri=0;yy=0;
//printf("\n ---Kiem tra ma tran nodeDist[][] cho cluster 6\n");yy=0;
for (int i = 0; i < t6; i++) {nodesDist_[clusterNode6_[i]][CH6]=getDist(nodesX_[clusterNode6_[i]],nodesY_[clusterNode6_[i]],nodesX_[CH6],nodesY_[CH6]);
printf("%d->%d,(%.6f)  ",clusterNode6_[i],CH6,nodesDist_[clusterNode6_[i]][CH6]);
}
 
do {	yy++;
	for (int i = 0; i < t6; i++) {
		for (int j = 1; j < t6; j++){if (clusterNode6_[j]==next_node[clusterNode6_[i]]){
//	printf("\n------da tim thay-%d(%.4f)->%d(%.4f)=%d,----------yy=%d ", clusterNode6_[i],nodesDist_[clusterNode6_[i]][CH6],clusterNode6_[j],nodesDist_[clusterNode6_[j]][CH6],next_node[clusterNode6_[i]],yy);
		if (nodesDist_[clusterNode6_[i]][CH6]<nodesDist_[clusterNode6_[j]][CH6])	nodesDist_[clusterNode6_[i]][CH6]=nodesDist_[clusterNode6_[j]][CH6]+1;
	}}}

} while(yy<t6);
//printf("\n ---Kiem tra ma tran nodeDist[][]\n");for (int i = 0; i < t6; i++) {printf("%d->%d,(%.6f)  ",clusterNode6_[i],CH6,nodesDist_[clusterNode6_[i]][CH6]);}

//------------------Begin sortting
if (t6>1){
	for (int i = 0; i < t6-1; i++) {ddi=nodesDist_[clusterNode6_[i]][CH6]; maxd=0.0;
	for (int j = i+1; j < t6; j++) {ddj= nodesDist_[clusterNode6_[j]][CH6]; 		
		if (ddj>maxd){maxd=ddj; vitri=j;}
		//printf("\n---j=%d-maxd=%.4f-vitri=%d-: ddi[%d->%d]=%.4f, ddj[%d->%d]=%.4f",j,maxd,vitri,clusterNode6_[i],CH6,ddi,clusterNode6_[j],CH6,ddj);
	}
		ddj=nodesDist_[clusterNode6_[vitri]][CH6]; 
		if (ddj>ddi) {	tg=clusterNode6_[i];clusterNode6_[i]=clusterNode6_[vitri];clusterNode6_[vitri]=tg;	}
	}
}
// ----------------------Sort for cluster 7---------------
ddi=0.0;ddj=0.0;maxd=0.0;vitri=0;yy=0;
//printf("\n ---Kiem tra ma tran nodeDist[][] cho cluster 7\n");yy=0;
for (int i = 0; i < t7; i++) {nodesDist_[clusterNode7_[i]][CH7]=getDist(nodesX_[clusterNode7_[i]],nodesY_[clusterNode7_[i]],nodesX_[CH7],nodesY_[CH7]);
printf("%d->%d,(%.4f)  ",clusterNode7_[i],CH7,nodesDist_[clusterNode7_[i]][CH7]);
}
 
do {	yy++;
	for (int i = 0; i < t7; i++) {
		for (int j = 1; j < t7; j++){if (clusterNode7_[j]==next_node[clusterNode7_[i]]){
//	printf("\n------da tim thay-%d(%.4f)->%d(%.4f)=%d,----------yy=%d ", clusterNode7_[i],nodesDist_[clusterNode7_[i]][CH7],clusterNode7_[j],nodesDist_[clusterNode7_[j]][CH7],next_node[clusterNode7_[i]],yy);
		if (nodesDist_[clusterNode7_[i]][CH7]<nodesDist_[clusterNode7_[j]][CH7])	nodesDist_[clusterNode7_[i]][CH7]=nodesDist_[clusterNode7_[j]][CH7]+1;
	}}}

} while(yy<t7);
//printf("\n ---Kiem tra ma tran nodeDist[][]\n");for (int i = 0; i < t7; i++) {printf("%d->%d,(%.4f)  ",clusterNode7_[i],CH7,nodesDist_[clusterNode7_[i]][CH7]);}

//------------------Begin sortting
if (t7>1){
	for (int i = 0; i < t7-1; i++) {ddi=nodesDist_[clusterNode7_[i]][CH7]; maxd=0.0;
	for (int j = i+1; j < t7; j++) {ddj= nodesDist_[clusterNode7_[j]][CH7]; 		
		if (ddj>maxd){maxd=ddj; vitri=j;}
		//printf("\n---j=%d-maxd=%.4f-vitri=%d-: ddi[%d->%d]=%.4f, ddj[%d->%d]=%.4f",j,maxd,vitri,clusterNode7_[i],CH7,ddi,clusterNode7_[j],CH7,ddj);
	}
		ddj=nodesDist_[clusterNode7_[vitri]][CH7]; 
		if (ddj>ddi) {	tg=clusterNode7_[i];clusterNode7_[i]=clusterNode7_[vitri];clusterNode7_[vitri]=tg;}
	}
}
// ----------------------Sort for cluster 8---------------
ddi=0.0;ddj=0.0;maxd=0.0;vitri=0;yy=0;
//printf("\n ---Kiem tra ma tran nodeDist[][] cho cluster 8\n");yy=0;
for (int i = 0; i < t8; i++) {nodesDist_[clusterNode8_[i]][CH8]=getDist(nodesX_[clusterNode8_[i]],nodesY_[clusterNode8_[i]],nodesX_[CH8],nodesY_[CH8]);
printf("%d->%d,(%.4f)  ",clusterNode8_[i],CH8,nodesDist_[clusterNode8_[i]][CH8]);
}
 
do {	yy++;
	for (int i = 0; i < t8; i++) {
		for (int j = 1; j < t8; j++){if (clusterNode8_[j]==next_node[clusterNode8_[i]]){
//	printf("\n------da tim thay-%d(%.4f)->%d(%.4f)=%d,----------yy=%d ", clusterNode8_[i],nodesDist_[clusterNode8_[i]][CH8],clusterNode8_[j],nodesDist_[clusterNode8_[j]][CH8],next_node[clusterNode8_[i]],yy);
		if (nodesDist_[clusterNode8_[i]][CH8]<nodesDist_[clusterNode8_[j]][CH8])	nodesDist_[clusterNode8_[i]][CH8]=nodesDist_[clusterNode8_[j]][CH8]+1;
	}}}

} while(yy<t8);
//printf("\n ---Kiem tra ma tran nodeDist[][]\n");for (int i = 0; i < t8; i++) {printf("%d->%d,(%.4f)  ",clusterNode8_[i],CH8,nodesDist_[clusterNode8_[i]][CH8]);}

//------------------Begin sortting
if (t8>1){
	for (int i = 0; i < t8-1; i++) {ddi=nodesDist_[clusterNode8_[i]][CH8]; maxd=0.0;
	for (int j = i+1; j < t8; j++) {ddj= nodesDist_[clusterNode8_[j]][CH8]; 		
		if (ddj>maxd){maxd=ddj; vitri=j;}
		//printf("\n---j=%d-maxd=%.4f-vitri=%d-: ddi[%d->%d]=%.4f, ddj[%d->%d]=%.4f",j,maxd,vitri,clusterNode8_[i],CH8,ddi,clusterNode8_[j],CH8,ddj);
	}
		ddj=nodesDist_[clusterNode8_[vitri]][CH8]; 
		if (ddj>ddi) {	tg=clusterNode8_[i];clusterNode8_[i]=clusterNode8_[vitri];clusterNode8_[vitri]=tg;	}
	}
}


// ----------------------Sort for cluster 9---------------
ddi=0.0;ddj=0.0;maxd=0.0;vitri=0;yy=0;
//printf("\n ---Kiem tra ma tran nodeDist[][] cho cluster 9\n");yy=0;
for (int i = 0; i < t9; i++) {nodesDist_[clusterNode9_[i]][CH9]=getDist(nodesX_[clusterNode9_[i]],nodesY_[clusterNode9_[i]],nodesX_[CH9],nodesY_[CH9]);
printf("%d->%d,(%.4f)  ",clusterNode9_[i],CH9,nodesDist_[clusterNode9_[i]][CH9]);
}
 
do {	yy++;
	for (int i = 0; i < t9; i++) {
		for (int j = 1; j < t9; j++){if (clusterNode9_[j]==next_node[clusterNode9_[i]]){
//	printf("\n------da tim thay-%d(%.4f)->%d(%.4f)=%d,----------yy=%d ", clusterNode9_[i],nodesDist_[clusterNode9_[i]][CH9],clusterNode9_[j],nodesDist_[clusterNode9_[j]][CH9],next_node[clusterNode9_[i]],yy);
		if (nodesDist_[clusterNode9_[i]][CH9]<nodesDist_[clusterNode9_[j]][CH9])	nodesDist_[clusterNode9_[i]][CH9]=nodesDist_[clusterNode9_[j]][CH9]+1;
	}}}

} while(yy<t9);
//printf("\n ---Kiem tra ma tran nodeDist[][]\n");for (int i = 0; i < t9; i++) {printf("%d->%d,(%.4f)  ",clusterNode9_[i],CH9,nodesDist_[clusterNode9_[i]][CH9]);}

//------------------Begin sortting
if (t9>1){
	for (int i = 0; i < t9-1; i++) {ddi=nodesDist_[clusterNode9_[i]][CH9]; maxd=0.0;
	for (int j = i+1; j < t9; j++) {ddj= nodesDist_[clusterNode9_[j]][CH9]; 		
		if (ddj>maxd){maxd=ddj; vitri=j;}
		//printf("\n---j=%d-maxd=%.4f-vitri=%d-: ddi[%d->%d]=%.4f, ddj[%d->%d]=%.4f",j,maxd,vitri,clusterNode9_[i],CH9,ddi,clusterNode9_[j],CH9,ddj);
	}
		ddj=nodesDist_[clusterNode9_[vitri]][CH9]; 
		if (ddj>ddi) {	tg=clusterNode9_[i];clusterNode9_[i]=clusterNode9_[vitri];clusterNode9_[vitri]=tg;	}
	}
}


// ----------------------Sort for cluster 10---------------
ddi=0.0;ddj=0.0;maxd=0.0;vitri=0;yy=0;
//printf("\n ---Kiem tra ma tran nodeDist[][] cho cluster 10\n");yy=0;
for (int i = 0; i < t10; i++) {nodesDist_[clusterNode10_[i]][CH10]=getDist(nodesX_[clusterNode10_[i]],nodesY_[clusterNode10_[i]],nodesX_[CH10],nodesY_[CH10]);
printf("%d->%d,(%.4f)  ",clusterNode10_[i],CH10,nodesDist_[clusterNode10_[i]][CH10]);
}
 
do {	yy++;
	for (int i = 0; i < t10; i++) {
		for (int j = 1; j < t10; j++){if (clusterNode10_[j]==next_node[clusterNode10_[i]]){
//	printf("\n------da tim thay-%d(%.4f)->%d(%.4f)=%d,----------yy=%d ", clusterNode10_[i],nodesDist_[clusterNode10_[i]][CH10],clusterNode10_[j],nodesDist_[clusterNode10_[j]][CH10],next_node[clusterNode10_[i]],yy);
		if (nodesDist_[clusterNode10_[i]][CH10]<nodesDist_[clusterNode10_[j]][CH10])	nodesDist_[clusterNode10_[i]][CH10]=nodesDist_[clusterNode10_[j]][CH10]+1;
	}}}

} while(yy<t10);
//printf("\n ---Kiem tra ma tran nodeDist[][]\n");for (int i = 0; i < t10; i++) {printf("%d->%d,(%.4f)  ",clusterNode10_[i],CH10,nodesDist_[clusterNode10_[i]][CH10]);}

//------------------Begin sortting
if (t10>1){
	for (int i = 0; i < t10-1; i++) {ddi=nodesDist_[clusterNode10_[i]][CH10]; maxd=0.0;
	for (int j = i+1; j < t10; j++) {ddj= nodesDist_[clusterNode10_[j]][CH10]; 		
		if (ddj>maxd){maxd=ddj; vitri=j;}
		//printf("\n---j=%d-maxd=%.4f-vitri=%d-: ddi[%d->%d]=%.4f, ddj[%d->%d]=%.4f",j,maxd,vitri,clusterNode10_[i],CH10,ddi,clusterNode10_[j],CH10,ddj);
	}
		ddj=nodesDist_[clusterNode10_[vitri]][CH10]; 
		if (ddj>ddi) {	tg=clusterNode10_[i];clusterNode10_[i]=clusterNode10_[vitri];clusterNode10_[vitri]=tg;	}
	}
}

//----------end sort--------------------------------


printf("\nsortedC1:CH:%d _%d(",CH1,t1);for (int i = 0; i < t1; i++) {printf("%d(%.4f) ",clusterNode1_[i],nodesDist_[clusterNode1_[i]][CH1]);}
printf("\nsortedC2:CH:%d _%d(",CH2,t2);for (int i = 0; i < t2; i++) {printf("%d(%.4f) ",clusterNode2_[i],nodesDist_[clusterNode2_[i]][CH2]);}
printf("\nsortedC3:CH:%d _%d(",CH3,t3);for (int i = 0; i < t3; i++) {printf("%d(%.4f) ",clusterNode3_[i],nodesDist_[clusterNode3_[i]][CH3]);}
printf("\nsortedC4:CH:%d _%d(",CH4,t4);for (int i = 0; i < t4; i++) {printf("%d(%.4f) ",clusterNode4_[i],nodesDist_[clusterNode4_[i]][CH4]);}
printf("\nsortedC5:CH:%d _%d(",CH5,t5);for (int i = 0; i < t5; i++) {printf("%d(%.4f) ",clusterNode5_[i],nodesDist_[clusterNode5_[i]][CH5]);}
printf("\nsortedC6:CH:%d _%d(",CH6,t6);for (int i = 0; i < t6; i++) {printf("%d(%.4f) ",clusterNode6_[i],nodesDist_[clusterNode6_[i]][CH6]);}
printf("\nsortedC7:CH:%d _%d(",CH7,t7);for (int i = 0; i < t7; i++) {printf("%d(%.4f) ",clusterNode7_[i],nodesDist_[clusterNode7_[i]][CH7]);}
printf("\nsortedC8:CH:%d _%d(",CH4,t8);for (int i = 0; i < t8; i++) {printf("%d(%.4f) ",clusterNode8_[i],nodesDist_[clusterNode8_[i]][CH8]);}
printf("\nsortedC9:CH:%d _%d(",CH5,t9);for (int i = 0; i < t9; i++) {printf("%d(%.4f) ",clusterNode9_[i],nodesDist_[clusterNode9_[i]][CH9]);}
printf("\nsortedC10:CH:%d _%d(",CH10,t10);for (int i = 0; i < t10; i++) {printf("%d(%.4f) ",clusterNode10_[i],nodesDist_[clusterNode10_[i]][CH10]);}

//printf("\n=========================================================================");
printf("\n------ k1=%d, k2=%d, k3=%d,k4=%d,k5=%d,k6=%d,k7=%d,k8=%d,k9=%d,k10=%d",k1,k2,k3,k4,k5,k6,k7,k8,k9,k10);
//fflush(stdout);
tg=0;int uu=0;
for (int i = 0; i < k1; i++) {allNode_[uu]=clusterNode1_[i];uu++;clusterTDMA_[i]=clusterNode1_[i];tg++;}allNode_[uu]=-9;uu++;
for (int i = 0; i < k2; i++) {allNode_[uu]=clusterNode2_[i];uu++;clusterTDMA_[i]=clusterNode2_[i];tg++;}allNode_[uu]=-9;uu++;
for (int i = 0; i < k3; i++) {allNode_[uu]=clusterNode3_[i];uu++;clusterTDMA_[i]=clusterNode3_[i];tg++;}allNode_[uu]=-9;uu++;
for (int i = 0; i < k4; i++) {allNode_[uu]=clusterNode4_[i];uu++;clusterTDMA_[i]=clusterNode4_[i];tg++;}allNode_[uu]=-9;uu++;
for (int i = 0; i < k5; i++) {allNode_[uu]=clusterNode5_[i];uu++;clusterTDMA_[i]=clusterNode5_[i];tg++;}allNode_[uu]=-9;uu++;
for (int i = 0; i < k6; i++) {allNode_[uu]=clusterNode6_[i];uu++;clusterTDMA_[i]=clusterNode6_[i];tg++;}allNode_[uu]=-9;uu++;
for (int i = 0; i < k7; i++) {allNode_[uu]=clusterNode7_[i];uu++;clusterTDMA_[i]=clusterNode7_[i];tg++;}allNode_[uu]=-9;uu++;
for (int i = 0; i < k8; i++) {allNode_[uu]=clusterNode8_[i];uu++;clusterTDMA_[i]=clusterNode8_[i];tg++;}allNode_[uu]=-9;uu++;
for (int i = 0; i < k9; i++) {allNode_[uu]=clusterNode9_[i];uu++;clusterTDMA_[i]=clusterNode9_[i];tg++;}allNode_[uu]=-9;uu++;
for (int i = 0; i < k10; i++) {allNode_[uu]=clusterNode10_[i];uu++;clusterTDMA_[i]=clusterNode10_[i];tg++;}allNode_[uu]=-9;uu++;

//printf("\n--2--- clusters1[i] =(");  for (int i = 0; i < nn_; i++) {printf("%d ",clusters1[i]); } printf(")\n");
//printf("\n====next_node_=(");for (int i = 0; i < uu; i++) {printf("%d->%d ",i,next_node[i]);}printf(")\n");
//printf("\n======allNode_=(");for (int i = 0; i < uu; i++) {printf("%d ",allNode_[i]);}printf(")\n");
//printf("\n=clusterTDMA_ =(");  for (int i = 0; i < nn_; i++) {printf("%d ",clusterTDMA_[i]); } printf(")\n");fflush(stdout);
int Order[21]; kk=5; int kkk=0;
/*
//-----------------------------for Single-hop in Itra communication-----------------------------------
	printf("\n------Single-hop in Itra-communication=%d, k2=%d, k3=%d,k4=%d,k5=%d,k6=%d,k7=%d,k8=%d,k9=%d,k10=%d",k1,k2,k3,k4,k5,k6,k7,k8,k9,k10);
		for (int i = 0; i < k1; i++) {next_node[clusterNode1_[i]]=CH1;}
		for (int i = 0; i < k2; i++) {next_node[clusterNode2_[i]]=CH2;}
		for (int i = 0; i < k3; i++) {next_node[clusterNode3_[i]]=CH3;}
		for (int i = 0; i < k4; i++) {next_node[clusterNode4_[i]]=CH4;}
		for (int i = 0; i < k5; i++) {next_node[clusterNode5_[i]]=CH5;}
		for (int i = 0; i < k6; i++) {next_node[clusterNode6_[i]]=CH6;}
		for (int i = 0; i < k7; i++) {next_node[clusterNode7_[i]]=CH7;}
		for (int i = 0; i < k8; i++) {next_node[clusterNode8_[i]]=CH8;}
		for (int i = 0; i < k9; i++) {next_node[clusterNode9_[i]]=CH9;}
		for (int i = 0; i < k10; i++) {next_node[clusterNode10_[i]]=CH10;}
*/
CH[0]=nn_;  //CH[0] is Base station as root node

if (currentE_[CH1]>0){kkk++;CH[kkk]=CH1;}
if (currentE_[CH2]>0){kkk++;CH[kkk]=CH2;}
if (currentE_[CH3]>0){kkk++;CH[kkk]=CH3;}
if (currentE_[CH4]>0){kkk++;CH[kkk]=CH4;}
if (currentE_[CH5]>0){kkk++;CH[kkk]=CH5;}
if (currentE_[CH6]>0){kkk++;CH[kkk]=CH6;}
if (currentE_[CH7]>0){kkk++;CH[kkk]=CH7;}
if (currentE_[CH8]>0){kkk++;CH[kkk]=CH8;}
if (currentE_[CH9]>0){kkk++;CH[kkk]=CH9;}
if (currentE_[CH10]>0){kkk++;CH[kkk]=CH10;} 

//printf("\n------Single-hop in Iter-communication=%d, k2=%d, k3=%d,k4=%d,k5=%d,k6=%d,k7=%d,k8=%d,k9=%d,k10=%d",k1,k2,k3,k4,k5,k6,k7,k8,k9,k10);
//for (i=1;i<=kkk;i++){next_node[CH[i]]=nn_;}
//printf("\n=All ===next_node_=[");for (int i = 0; i < uu; i++) {printf("%d->%d ",i,next_node[i]);}printf("]\n");

/*
next_node[CH[0]]=nn_;
next_node[CH[1]]=CH[0];
next_node[CH[2]]=CH[1];
next_node[CH[3]]=CH[0];
next_node[CH[4]]=CH[2];
*/


//Begin for Inter-connection -----------------Check Dist array --->OK
//for (int i=0; i<=nn_; i++) { printf("%d:\n",i);  for (int j=0; j<=nn_; j++) printf("%.1f ",nodesDist_[i][j]);}

//------------------------------All code for MST of CH------------------------------------
kkk++;
for (i=0;i<kkk;i++){
	anfa1[i]=getDist(nodesX_[CH[i]],nodesY_[CH[i]],bx, by);     Order[i]=CH[i];
//	printf("\n%d==CH[%d]->bs=%.4f, nodesDist_[%d][%d]=%.4f, nodesDist_[%d][%d]=%.4f, kkk=%d",CH[i],i,anfa1[i],CH[i],nn_,nodesDist_[CH[i]][nn_],nn_,CH[i],nodesDist_[nn_][CH[i]],kkk);
}
//---------------------tree for CHs--------------------------------------------------------------------------
/*
//---------------------MST of CHs---------------------------------------------------------------------------
if (kkk>1){ u=0;v=0;
//	printf("\nCH=");fflush(stdout);
	for (int i=0; i<=nn_; i++) { d[i]=9999;Free[i]=0;traceNode[i]=-1;}d[CH[0]]=0;
//	printf("\nd=");for (int i = 0; i <= nn_; i++) {printf("%d ",d[i]);}
//	printf("\nFree=");for (int i = 0; i <= nn_; i++) {printf("%d ",Free[i]);}printf("\n");fflush(stdout);
	
		for (int k=0; k<kkk; k++) {
			u=9999;min=9999;
			for (int i=0; i<kkk; i++) {
				if ((Free[CH[i]]==0)&&(d[CH[i]]<min)){
					min=d[CH[i]];
					u=CH[i];
				}
			}
				if (u==9999){break;}
				Free[u]=9;
				printf("u=%d<--",u);fflush(stdout);
				
			for(int v=0;v<kkk;v++){ 
			//	printf("Xet den nut: d(%d,%d)= %.4f \n", CH[v],u,nodeDist(CH[v], u));fflush(stdout);
				if ((Free[CH[v]]==0)&&(d[CH[v]]>nodeDist(CH[v], u))){
					d[CH[v]]=nodeDist(CH[v], u);
					traceNode[CH[v]]=u; //printf("\n");for (int ii = 0; ii < nn_; ii++) {printf("%d ",traceNode[ii]);}
				}
			}
		}
//Truy vet tree1
//	printf("\n------------------The minning CH:-----------\n");for (int i = 0; i < kkk; i++) {printf("%d ",CH[i]);}

printf("\nTrace After CH=");	for (int i = 0; i <=nn_; i++) {
							if (traceNode[i]>=0){ printf("%d(%d) ",i,traceNode[i]);
								next_node[i]=traceNode[i];
							}}	printf("\n");fflush(stdout);

	for(int v=1;v<kkk;v++){if (traceNode[tree3_[v]]>0) next_node[CH[v]]=traceNode[CH[v]];
		printf("(%d---->%d),%.5f\n",CH[v],traceNode[CH[v]],nodeDist(CH[v],traceNode[CH[v]]));
	}fflush(stdout);
printf("\nAfter CH next_node=");for(int v=0;v<=nn_;v++){if (next_node[v]>0)printf("%d(%d) ",v,next_node[v]);}
}
printf("\n====next_node_=(");for (int i = 0; i < uu; i++) {printf("%d->%d ",i,next_node[i]);}printf(")\n");

*/
//---------------------Create MST for CHs---------------------------------------------------------------------------
if (kkk>1){ u=0;v=0;
//	printf("\nCH=");fflush(stdout);
	for (int i=0; i<=nn_; i++) { d[i]=9999;Free[i]=0;traceNode[i]=-1;}d[CH[0]]=0;
	//printf("\nd=");for (int i = 0; i < nn_; i++) {printf("%d ",d[i]);}
	//printf("\nFree=");for (int i = 0; i < nn_; i++) {printf("%d ",Free[i]);}printf("\n");fflush(stdout);	
		for (int k=0; k<kkk; k++) {
			u=9999;min=9999;
			for (int i=0; i<kkk; i++) {
				if ((Free[CH[i]]==0)&&(d[CH[i]]<min)){
					min=d[CH[i]];
					u=CH[i];
				}
			}
				if (u==9999){break;}
				Free[u]=9;
				//printf("\nDa chon duoc u=%d<--",u);fflush(stdout);
				//printf("u=%d<--",u);fflush(stdout);
			for(int v=0;v<kkk;v++){ 
				//printf("Xet den nut: d(%d,%d)= %.4f \n", CH[v],u,nodeDist(CH[v], u));fflush(stdout);
				if ((Free[CH[v]]==0)&&(d[CH[v]]>nodeDist(CH[v], u))){
					d[CH[v]]=nodeDist(CH[v], u);
					traceNode[CH[v]]=u; //printf("\n");for (int ii = 0; ii < nn_; ii++) {printf("%d ",traceNode[ii]);}
				}
			}
		}

//Truy vet tree20
	//printf("\n------------------The minning CH:-----------\n");for (int i = 0; i < kkk; i++) {printf("%d ",CH[i]);}
printf("\nTrace After CH=");	for (int i = 0; i < nn_; i++) {
							if (traceNode[i]>=0){ printf("%d(%d) ",i,traceNode[i]);
								next_node[i]=traceNode[i];
							}}	printf("\n");fflush(stdout);
printf("\n++++CH  next_node_=(");for (int i = 0; i < uu; i++) {printf("%d->%d ",i,next_node[i]);}printf(")\n");
printf("\nAfter CH next_node=");for(int v=0;v<nn_;v++){if (next_node[v]>0)printf("%d(%d) ",v,next_node[v]);}
//printf("\nAll tree next_node=");for(int v=0;v<nn_;v++){printf("%d(%d) ",v,next_node[v]);}fflush(stdout);

}



//----------End of DuyTan---------------------------------------------



//----------End of DuyTan---------------------------------------------
  /* 
   * This is needed to pass Tcl the cluster-head information as a string.
	* -1 talk that node has deaded
   */


 // char *char_clusters = new char[10*nn_];
//  char *holder = char_clusters;
char xx[4094];
  char *char_clusters = xx;
//  char *char_clusters = new char[10*nn_];
  char *holder = char_clusters;


  for (int i=0; i<nn_; i++) {
    if (currentE_[i] > 0) 
      itoa(clusters1[i], holder);
    else 
      itoa(-1, holder);
    holder += strlen(holder);
    *holder = ' ';
    holder += 1;
  }
 // *holder = '\0';

//--------------------------Added by DuyTan --------------
//for next hop
	 for (int i=0; i<nn_; i++) {
	//    if (currentE_[i] > 0) 
	      itoa(next_node[i], holder);
	//    else 
	//    itoa(-1, holder);
	    holder += strlen(holder);
	    *holder = ' ';
	    holder += 1;
	  }
//for TDMA
/*	 for (int i=0; i<tg; i++) {
	   // if (currentE_[i] > 0) 
	      itoa(clusterTDMA_[i], holder);
	   // else 
//	    itoa(-1, holder);
	    holder += strlen(holder);
	    *holder = ' ';
	    holder += 1;
	  }
*/
//for TDMA replace by allNode_
	 for (int i=0; i<uu; i++) {
	   // if (currentE_[i] > 0) 
	      itoa(allNode_[i], holder);
	   // else 
//	    itoa(-1, holder);
	    holder += strlen(holder);
	    *holder = ' ';
	    holder += 1;
	  }


  *holder = '\0';

//----------------------------------------------------------------
  /*
   * Recv_code: 0 == packet from ll, 1 == BS setup return.
   */
  recv_code_ = 1;
//printf("\n ============1= char_clusters[i] =%s",char_clusters);  fflush(stdout);
  app_->recv(char_clusters);

  printf("\n++++++++++Da gui toi tcl xong...round=%d, N=%d, k1=%d,k2=%d,k3=%d,k4=%d,k5=%d, k6=%d, k7=%d,k8=%d,k9=%d,k10=%d, \n",round,N, k1,k2,k3,k4,k5,k6,k7,k8,k9,k10);fflush(stdout);

  delete[] prob; 
  delete[] ch_X; 
  delete[] ch_Y;
  delete[] new_ch_X;
  delete[] new_ch_Y;
  delete[] new_X;
  delete[] new_Y;


//delete[] tree1_;delete[] tree2_;delete[] tree3_;delete[] tree4_;delete[] tree5_;
//delete[] d;delete[] Free;delete[] Trace;delete[] next_node;delete[]  allNode_; delete[] hh;


  delete[] eligible;
  delete[] all_nodes;
  delete[] cluster_index;
  delete[] clusters;
  delete[] ch_index;
  delete[] new_ch_index;

}

/* ======================================================================
   This function is converts an integer to a string representation.
   ====================================================================== */
void BSAgent::itoa(int n, char s[])
{
  int i, sign, j, c;

  if ((sign = n) < 0)  n = -n;
  i = 0;
  do {
    s[i++] = n % 10 + '0';
  } while ((n /= 10) > 0);
  if (sign < 0)
    s[i++] = '-';
  s[i] = '\0';
  // reverse function
  for (i = 0, j = strlen(s)-1; i < j; i++, j--) {
    c = s[i];
    s[i] = s[j];
    s[j] = c;
  }
}

/* ======================================================================
   This function finds the minimum distance between two sets of nodes,
   C1 = {(X1, Y1)} of size size1 and C2 = {(X2, Y2)} of size size2, 
   using only nodes from C2 that are eligible.
   ====================================================================== */
double BSAgent::find_min_dist(double* X1, double* Y1, int size1, 
                               double* X2, double* Y2, int size2,
                               int* ch_index, int* eligible) 
{
    int new_index;
    double cost = 0, dsquare;
    double min_dist;

    for (int i = 0; i < size1; i++) {
      min_dist = 1000000;
      for (int j = 0; j < size2; j++) {
        if (eligible[j]) {
          dsquare = (X1[i] - X2[j]) * (X1[i] - X2[j]) + 
                    (Y1[i] - Y2[j]) * (Y1[i] - Y2[j]);
          if (dsquare < min_dist) {
            min_dist = dsquare;
            new_index = j;
          }
        }
      }
      cost += min_dist;
      ch_index[i] = new_index;
    }
    return cost;
}

#endif /* MIT_uAMPS */
//--------------------------------------Added by DuyTan-------------------
void BSAgent::getEnergyDist(){
//		int nn_=10;

//for (int x=0;x<nn_;x++){printf("\n");for (int y=0;y<nn_;y++){printf(" %.1f",Dist[x][y]);}}

}
//------------------------------------------------
double BSAgent::getDist(double x1, double y1,double x2, double y2){
      return sqrt((x2-x1)*(x2-x1)+(y2-y1)*(y2-y1));
}
//------------------------------------------------
double BSAgent::nodeDist(u_int32_t n1, u_int32_t n2){
	double x1 = 0.0, y1 = 0.0,x2=0.0,y2=0.0;double dd=0.0;
//	MobileNode  *iNode; 	
	iNode = (MobileNode *) (Node::get_node_by_address(n1));
	iNode->update_position();
	x1 = iNode->X();
	y1 = iNode->Y();
	iNode = (MobileNode *) (Node::get_node_by_address(n2));
	iNode->update_position();
	x2 = iNode->X();
	y2 = iNode->Y();
       dd=(double) sqrt((x2-x1)*(x2-x1)+(y2-y1)*(y2-y1));
//       printf("\nThe distance %d(%.4f,%.4f)-->%d(%.4f,%.4f)=%.4f",n1,x1,y1,n2,x2,y2,dd);
	return dd;
}
//------------------------------------------------
double BSAgent::getAvgEnergy(){
  	double avg_energy=0; 
  		for (int i = 0; i < nn_; i++){ avg_energy += currentE_[i];}
  		avg_energy /= nn_;
	return avg_energy;
}
//------------------------------------------------
int BSAgent::nodeInArea(int node,int cl){
	int kk=-1; //printf("\n++++++Tim kiem node:%d in %d",node,cl);
	if (cl==1){for (int ii=0;ii<nn_;ii++){if((clusterNode1_[ii]>=0)&&(clusterNode1_[ii]==node)){kk=1;ii=nn_;
	//	printf("....da thay:ii=%d, %d ==%d",ii,clusterNode1_[ii],node);
	}}}
	if (cl==2){for (int ii=0;ii<nn_;ii++){if((clusterNode2_[ii]>=0)&&(clusterNode2_[ii]==node)){kk=2;ii=nn_;}}}
	if (cl==3){for (int ii=0;ii<nn_;ii++){if((clusterNode3_[ii]>=0)&&(clusterNode3_[ii]==node)){kk=3;ii=nn_;}}}
	if (cl==4){for (int ii=0;ii<nn_;ii++){if((clusterNode4_[ii]>=0)&&(clusterNode4_[ii]==node)){kk=4;ii=nn_;}}}
	if (cl==5){for (int ii=0;ii<nn_;ii++){if((clusterNode5_[ii]>=0)&&(clusterNode5_[ii]==node)){kk=5;ii=nn_;}}}
//	printf("===========result node:%d in cluster %d, =%d",node,cl,kk);
	return kk;
}
//------------------------------------------------
int BSAgent::find_CH1(int clasteri){
		double bx=0.0,by=0.0, max_cost=0.0,cost=0.0;
		double avg_Er=getAvgEnergy();
		int my_CH=-1;my_CH=nn_;
//Get the position of BS
		iNode = (MobileNode *) (Node::get_node_by_address(nn_));
		iNode->update_position();		
		bx = iNode->X();
		by = iNode->Y();

//Calculate cost for all nodes to BS cluster1
	if (clasteri==1){for (int i=0;i<k1;i++){ 
			if (currentE_[clusterNode1_[i]] >0){
			if (currentE_[clusterNode1_[i]] >= avg_Er){ 			
				cost=(200*currentE_[clusterNode1_[i]]) / (5*getDist(nodesX_[clusterNode1_[i]],nodesY_[clusterNode1_[i]],bx, by));
			if (max_cost<cost) {max_cost=cost; my_CH=clusterNode1_[i];}
		printf("\n%d(%.4f,%.4f,%.4f) ------avgE=%.4f, cost=%.8f, ---max_cost=%.8f, my_CH=%d, dist=%.4f, Er=%.4f",clusterNode1_[i],nodesX_[clusterNode1_[i]],nodesY_[clusterNode1_[i]],currentE_[clusterNode1_[i]],avg_Er,cost,max_cost,my_CH, getDist(nodesX_[clusterNode1_[i]],nodesY_[clusterNode1_[i]],bx, by),currentE_[clusterNode1_[i]]);		  fflush(stdout);
				}}}
	}
//Calculate cost for all nodes to BS cluster2
	if (clasteri==2){for (int i=0;i<k2;i++){ 
			if (currentE_[clusterNode2_[i]] >0){
			if (currentE_[clusterNode2_[i]] >= avg_Er){ 			
				cost=(200*currentE_[clusterNode2_[i]]) / (5*getDist(nodesX_[clusterNode2_[i]],nodesY_[clusterNode2_[i]],bx, by));
			if (max_cost<cost) {max_cost=cost; my_CH=clusterNode2_[i];}
//		printf("\n%d(%.4f,%.4f,%.4f) ------avgE=%.4f, cost=%.8f, ---max_cost=%.8f, my_CH=%d, dist=%.4f, Er=%.4f",clusterNode2_[i],nodesX_[clusterNode2_[i]],nodesY_[clusterNode2_[i]],currentE_[clusterNode2_[i]],avg_Er,cost,max_cost,my_CH, getDist(nodesX_[clusterNode2_[i]],nodesY_[clusterNode2_[i]],bx, by),currentE_[clusterNode2_[i]]);		  fflush(stdout);
				}}}
	}
//Calculate cost for all nodes to BS cluster3
	if (clasteri==3){for (int i=0;i<k3;i++){ 
			if (currentE_[clusterNode3_[i]] >0){
			if (currentE_[clusterNode3_[i]] >= avg_Er){ 			
				cost=(300*currentE_[clusterNode3_[i]]) / (5*getDist(nodesX_[clusterNode3_[i]],nodesY_[clusterNode3_[i]],bx, by));
			if (max_cost<cost) {max_cost=cost; my_CH=clusterNode3_[i];}
		//printf("\n%d(%.4f,%.4f,%.4f) ------avgE=%.4f, cost=%.8f, ---max_cost=%.8f, my_CH=%d, dist=%.4f, Er=%.4f",clusterNode3_[i],nodesX_[clusterNode3_[i]],nodesY_[clusterNode3_[i]],currentE_[clusterNode3_[i]],avg_Er,cost,max_cost,my_CH, getDist(nodesX_[clusterNode3_[i]],nodesY_[clusterNode3_[i]],bx, by),currentE_[clusterNode3_[i]]);		  fflush(stdout);
				}}}
	}
//Calculate cost for all nodes to BS cluster4
	if (clasteri==4){for (int i=0;i<k4;i++){ 
			if (currentE_[clusterNode4_[i]] >0){
			if (currentE_[clusterNode4_[i]] >= avg_Er){ 			
				cost=(400*currentE_[clusterNode4_[i]]) / (5*getDist(nodesX_[clusterNode4_[i]],nodesY_[clusterNode4_[i]],bx, by));
			if (max_cost<cost) {max_cost=cost; my_CH=clusterNode4_[i];}
		//printf("\n%d(%.4f,%.4f,%.4f) ------avgE=%.4f, cost=%.8f, ---max_cost=%.8f, my_CH=%d, dist=%.4f, Er=%.4f",clusterNode4_[i],nodesX_[clusterNode4_[i]],nodesY_[clusterNode4_[i]],currentE_[clusterNode4_[i]],avg_Er,cost,max_cost,my_CH, getDist(nodesX_[clusterNode4_[i]],nodesY_[clusterNode4_[i]],bx, by),currentE_[clusterNode4_[i]]);		  fflush(stdout);
				}}}
	}
//Calculate cost for all nodes to BS cluster5
	if (clasteri==5){for (int i=0;i<k5;i++){ 
			if (currentE_[clusterNode5_[i]] >0){
			if (currentE_[clusterNode5_[i]] >= avg_Er){ 			
				cost=(500*currentE_[clusterNode5_[i]]) / (5*getDist(nodesX_[clusterNode5_[i]],nodesY_[clusterNode5_[i]],bx, by));
			if (max_cost<cost) {max_cost=cost; my_CH=clusterNode5_[i];}
		//printf("\n%d(%.5f,%.5f,%.5f) ------avgE=%.5f, cost=%.8f, ---max_cost=%.8f, my_CH=%d, dist=%.5f, Er=%.5f",clusterNode5_[i],nodesX_[clusterNode5_[i]],nodesY_[clusterNode5_[i]],currentE_[clusterNode5_[i]],avg_Er,cost,max_cost,my_CH, getDist(nodesX_[clusterNode5_[i]],nodesY_[clusterNode5_[i]],bx, by),currentE_[clusterNode5_[i]]);		  fflush(stdout);
				}}}
	}

	return my_CH;
}
//-----------------------------------------------------------------
int BSAgent::find_CH(int i){
		double bx=0.0,by=0.0, max_cost=0.0,cost=0.0;
		double avg_Er=getAvgEnergy();
		int my_CH=-1;
//		getEnergyDist();
//Get the position of BS
		iNode = (MobileNode *) (Node::get_node_by_address(nn_));
		iNode->update_position();		
		bx = iNode->X();
		by = iNode->Y();
//for (int i=0;i<nn_;i++){
//	printf("\n============BS=%d(%.4f,%.4f)===== %d(%.4f,%.4f), Ei=%.4f,   ",nn_,bx,by, i,nodesX_[i],nodesY_[i],currentE_[i]); //Da lay duoc toa do.
//}
  fflush(stdout);
//Calculate cost for all nodes to BS
	if (i==1){for (int i=0;i<nn_;i++){ 
			if ((nodeInArea(i,1)==1)&&(currentE_[i] >0)){my_CH=i;
			if (currentE_[i] >= avg_Er){ 	
					cost=(2*currentE_[i]) / (5*getDist(nodesX_[i],nodesY_[i],bx, by));
//		printf("\n%d(%.4f,%.4f,%.4f) ------avgE=%.4f, cost=%.4f, ---max_cost=%.4f, my_CH=%d, dist=%.4f, Er=%.4f",i,nodesX_[i],nodesY_[i],currentE_[i],avg_Er,cost,max_cost,my_CH,getDist(nodesX_[i],nodesY_[i],bx, by),currentE_[i]);		  fflush(stdout);
					if (max_cost<cost) {max_cost=cost;my_CH=i;}
				}}}
	}
	if (i==2){for (int i=0;i<nn_;i++){ if ((nodeInArea(i,2)==2)&&(currentE_[i] >0)){my_CH=i;
				if (currentE_[i] >= avg_Er){ 	
					cost=(2*currentE_[i]) / (5*getDist(nodesX_[i],nodesY_[i],bx, by));
//		printf("\n%d(%.4f,%.4f,%.4f) ------avgE=%.4f, cost=%.4f, ---max_cost=%.4f, my_CH=%d, dist=%.4f, Er=%.4f",i,nodesX_[i],nodesY_[i],currentE_[i],avg_Er,cost,max_cost,my_CH,getDist(nodesX_[i],nodesY_[i],bx, by),currentE_[i]);		  fflush(stdout);
					if (max_cost<cost) {max_cost=cost;my_CH=i;}
				}}}
	}
	if (i==3){for (int i=0;i<nn_;i++){ if ((nodeInArea(i,3)==3)&&(currentE_[i] >0)){my_CH=i;
					if (currentE_[i] >= avg_Er){ 	
					cost=(2*currentE_[i]) / (5*getDist(nodesX_[i],nodesY_[i],bx, by));
//		printf("\n%d(%.4f,%.4f,%.4f) ------avgE=%.4f, cost=%.4f, ---max_cost=%.4f, my_CH=%d, dist=%.4f, Er=%.4f",i,nodesX_[i],nodesY_[i],currentE_[i],avg_Er,cost,max_cost,my_CH,getDist(nodesX_[i],nodesY_[i],bx, by),currentE_[i]);		  fflush(stdout);
					if (max_cost<cost) {max_cost=cost;my_CH=i;}
				}}}
	}
	if (i==4){for (int i=0;i<nn_;i++){ if ((nodeInArea(i,4)==4)&&(currentE_[i] >0)){my_CH=i;
					if(currentE_[i] >= avg_Er){ 	
					cost=(2*currentE_[i]) / (5*getDist(nodesX_[i],nodesY_[i],bx, by));
//		printf("\n%d(%.4f,%.4f,%.4f) ------avgE=%.4f, cost=%.4f, ---max_cost=%.4f, my_CH=%d, dist=%.4f, Er=%.4f",i,nodesX_[i],nodesY_[i],currentE_[i],avg_Er,cost,max_cost,my_CH,getDist(nodesX_[i],nodesY_[i],bx, by),currentE_[i]);		  fflush(stdout);
					if (max_cost<cost) {max_cost=cost;my_CH=i;}
				}}}
	}
	if (i==5){for (int i=0;i<nn_;i++){ if ((nodeInArea(i,5)==5)&&(currentE_[i] >0)){my_CH=i;
					if (currentE_[i] >= avg_Er){ 	
					cost=(2*currentE_[i]) / (5*getDist(nodesX_[i],nodesY_[i],bx, by));
//		printf("\n%d(%.4f,%.4f,%.4f) ------avgE=%.4f, cost=%.4f, ---max_cost=%.4f, my_CH=%d, dist=%.4f, Er=%.4f",i,nodesX_[i],nodesY_[i],currentE_[i],avg_Er,cost,max_cost,my_CH,getDist(nodesX_[i],nodesY_[i],bx, by),currentE_[i]);		  fflush(stdout);
					if (max_cost<cost) {max_cost=cost;my_CH=i;}
				}}}
	}
	return my_CH;
}
//------------------------------------------------
void BSAgent::treeFormation(int i){


}
//------------------------------Added by DuyTan 02_15_14

double BSAgent::pktEnergy(int nbytes, double d)
{
 	int bandwidth_ = 1000000;                	// 100 Mbps
	int ss_ = 6;                             // amount of spreading
/* 
   * The power for transmission depends on the distance between
   * the transmitter and the receiver.  If this distance is
   * less than the crossover distance:
   *       (c_d)^2 =  16 * PI^2 * L * hr^2 * ht^2
   *               ---------------------------------
   *                           lambda^2
   * the power falls off using the Friss equation.  Otherwise, the
   * power falls off using the two-ray ground reflection model.
   * Therefore, the power for transmission of a bit is:
   *      Pt = Pfriss_amp_*d^2 if d < c_d
   *      Pt = Ptwo_ray_amp_*d^4 if d >= c_d. 
   * The total power dissipated per bit is PXcvr_ + Pt.
   */

	//double Efriss_amp_= 100 * 1e-12;	// Xmit amp energy (J/bit/m^2)	Efriss_amp_ = 100 * 1e-12;           	// Friss amp energy (J/bit/m^2)
	//double Etwo_ray_amp_= 0.013 * 1e-12;	// Xmit amp energy (J/bit/m^4)			Etwo_ray_amp_ = 0.013 * 1e-12;       // Two-ray amp energy (J/bit/m^4)
	double Efriss_amp_ = 0.0000000000096741659;           	// Friss amp energy (J/bit/m^2)
  	double Etwo_ray_amp_ = 0.0000000000000013037;       // Two-ray amp energy (J/bit/m^4)

	double EXcvr_= 50 * 1e-9;		// Xcvr energy (J/bit) 
	double PXcvr_;      	// Xcvr Power (W)
	double Pt_;		// transmitted signal power (W)

 		double hr=1.5, ht=1.5;        // height of recv and xmit antennas
//  		double tX, tY, tZ;    // transmitter location 
//  		double rX, rY, rZ;
			double freq_ = 914e6;						// frequency
			double lambda_ = SPEED_OF_LIGHT / freq_;	// wavelength (m)
			double L_=1;								// system loss factor
 	hr = ht;              // assume receiving node and antenna at same height
  double crossover_dist = sqrt((16 * PI * PI * L_ * ht * ht * hr * hr) / (lambda_ * lambda_));
  if (d < crossover_dist) 
    if (d > 1)
       Pt_ = Efriss_amp_ * bandwidth_ * d * d;
    else 
      // Pfriss_amp_ is the minimum transmit amplifier power.
      Pt_ = Efriss_amp_ * bandwidth_;
  else
    Pt_ = Etwo_ray_amp_ * bandwidth_ * d * d * d * d;

  PXcvr_ = EXcvr_ * bandwidth_;

  /* 
   * Energy (in Joules) is power (in Watts=Joules/sec) divided by 
   * bandwidth (in bits/sec) multiplied by the number of bytes, times 8 bits.
   */
  // If data has been spread, power per DATA bit should be the same
  // as if there was no spreading ==> divide transmit power
  // by spreading factor.

  double bits = (double) nbytes * 8;
   Pt_ /= ss_;
  double j = bits * ( Pt_ + PXcvr_) / bandwidth_;
//printf("\nPt_=%.5f, ss_=%d, PXcvr_=%.5f,crossover_dist=%.5f , ht=%.4f, d=%.5f, Ec=%.8f ", Pt_,ss_,PXcvr_,crossover_dist,ht,d,j);
//printf("\nPt_=%.5f, ss_=%d, PXcvr_=%.5f,crossover_dist=%.5f , ht=%.4f, d=%.5f, Efriss_amp_=%.19f, Etwo_ray_amp_=%.19f", Pt_,ss_,PXcvr_,crossover_dist,ht,d,Efriss_amp_,Etwo_ray_amp_);
//printf("\nPt_=%.5f, PXcvr_=%.5f----------------------Tansmit a packet size=%d (bytes) so bits=%.4f, distance=%.5f, Ec=%.14f   ",Pt_,PXcvr_,nbytes,bits,d,j);
  return(j);
}
//------------------------------------------------
double BSAgent::getAvgEnergy(int cl){
  	double avg_energy=0; 
if (cl==1){
  		for (int i = 0; i < k1; i++){ avg_energy += currentE_[clusterNode1_[i]];}
  		if (k1!=0) avg_energy /= k1;
}
if (cl==2){
  		for (int i = 0; i < k2; i++){ avg_energy += currentE_[clusterNode2_[i]];}
  		if (k2!=0) avg_energy /= k2;
}
if (cl==3){
  		for (int i = 0; i < k3; i++){ avg_energy += currentE_[clusterNode3_[i]];}
  		if (k3!=0) avg_energy /= k3;
}
if (cl==4){
  		for (int i = 0; i < k4; i++){ avg_energy += currentE_[clusterNode4_[i]];}
  		if (k4!=0) avg_energy /= k4;
}
if (cl==5){
  		for (int i = 0; i < k5; i++){ avg_energy += currentE_[clusterNode5_[i]];}
  		if (k5!=0) avg_energy /= k5;
}
if (cl==6){
  		for (int i = 0; i < k6; i++){ avg_energy += currentE_[clusterNode6_[i]];}
  		if (k6!=0) avg_energy /= k6;
}
if (cl==7){
  		for (int i = 0; i < k7; i++){ avg_energy += currentE_[clusterNode7_[i]];}
  		if (k7!=0) avg_energy /= k7;
}
if (cl==8){
  		for (int i = 0; i < k8; i++){ avg_energy += currentE_[clusterNode8_[i]];}
  		if (k8!=0) avg_energy /= k8;
}
if (cl==9){
  		for (int i = 0; i < k9; i++){ avg_energy += currentE_[clusterNode9_[i]];}
  		if (k9!=0) avg_energy /= k9;
}
if (cl==10){
  		for (int i = 0; i < k10; i++){ avg_energy += currentE_[clusterNode10_[i]];}
  		if (k10!=0) avg_energy /= k10;
}

	return avg_energy;
}
//------------------------------------------------
//------------------------------------------------
int BSAgent::getDensity(int node, int cl){
	int mm=1;
//Count number of node in R=20 for Cluster1
int maxdensity=0,density=0, nneibour=0;
if (cl==1){for (int j=0; j<k1; j++){
	  	 if ((node !=clusterNode1_[j])&&(nodesDist_[node][clusterNode1_[j]]<20)){ 
				density++;
				//printf("Dis from %d-%d=%.4f, density=%d \n",node,clusterNode1_[j],nodesDist_[node][clusterNode1_[j]],density);
	}}
		mm=density;
}
if (cl==2){for (int j=0; j<k2; j++){
	  	 if ((node !=clusterNode2_[j])&&(nodesDist_[node][clusterNode2_[j]]<20)){ 
				density++;
				//printf("Dis from %d-%d=%.4f, density=%d \n",node,clusterNode2_[j],nodesDist_[node][clusterNode2_[j]],density);
	}}
		mm=density;
}
if (cl==3){for (int j=0; j<k3; j++){
	  	 if ((node !=clusterNode3_[j])&&(nodesDist_[node][clusterNode3_[j]]<20)){ 
				density++;
				//printf("Dis from %d-%d=%.4f, density=%d \n",node,clusterNode3_[j],nodesDist_[node][clusterNode3_[j]],density);
	}}
		mm=density;
}
if (cl==4){for (int j=0; j<k4; j++){
	  	 if ((node !=clusterNode4_[j])&&(nodesDist_[node][clusterNode4_[j]]<20)){ 
				density++;
				//printf("Cluster 4   Dis from %d-%d=%.4f, density=%d \n",node,clusterNode4_[j],nodesDist_[node][clusterNode4_[j]],density);
	}}
		mm=density;
}
if (cl==5){for (int j=0; j<k5; j++){
	  	 if ((node !=clusterNode5_[j])&&(nodesDist_[node][clusterNode5_[j]]<20)){ 
				density++;
//				printf("Dis from %d-%d=%.5f, density=%d \n",node,clusterNode5_[j],nodesDist_[node][clusterNode5_[j]],density);
	}}
		mm=density;
}
if (cl==6){for (int j=0; j<k6; j++){
	  	 if ((node !=clusterNode6_[j])&&(nodesDist_[node][clusterNode6_[j]]<20)){ 
				density++;
//				printf("Dis from %d-%d=%.5f, density=%d \n",node,clusterNode6_[j],nodesDist_[node][clusterNode6_[j]],density);
	}}
		mm=density;
}
if (cl==7){for (int j=0; j<k7; j++){
	  	 if ((node !=clusterNode7_[j])&&(nodesDist_[node][clusterNode7_[j]]<20)){ 
				density++;
//				printf("Dis from %d-%d=%.5f, density=%d \n",node,clusterNode7_[j],nodesDist_[node][clusterNode7_[j]],density);
	}}
		mm=density;
}

if (cl==8){for (int j=0; j<k8; j++){
	  	 if ((node !=clusterNode8_[j])&&(nodesDist_[node][clusterNode8_[j]]<20)){ 
				density++;
//				printf("Dis from %d-%d=%.5f, density=%d \n",node,clusterNode8_[j],nodesDist_[node][clusterNode8_[j]],density);
	}}
		mm=density;
}
if (cl==9){for (int j=0; j<k9; j++){
	  	 if ((node !=clusterNode9_[j])&&(nodesDist_[node][clusterNode9_[j]]<20)){ 
				density++;
//				printf("Dis from %d-%d=%.5f, density=%d \n",node,clusterNode9_[j],nodesDist_[node][clusterNode9_[j]],density);
	}}
		mm=density;
}
if (cl==10){for (int j=0; j<k10; j++){
	  	 if ((node !=clusterNode10_[j])&&(nodesDist_[node][clusterNode10_[j]]<20)){ 
				density++;
//				printf("Dis from %d-%d=%.5f, density=%d \n",node,clusterNode10_[j],nodesDist_[node][clusterNode10_[j]],density);
	}}
		mm=density;
}

return mm;

}

//----------------------------------------------------
double 		BSAgent::getDistanceRate(int node, int cl){
	double mm=0.0; 
//Count number of node in R=20 for Cluster1
double ddn=0.0,minddn=99999,totalddn=1.0;
if (cl==1){for (int j=0; j<k1; j++){ ddn=nodesDist_[node][clusterNode1_[j]]; 	//printf("\n----k1--------------Dis from %d-%d=%.4f, totalddn=%.4f ",node,clusterNode1_[j],ddn,totalddn);
	 	 if ((node !=clusterNode1_[j])&&(ddn<15)){ 
				totalddn=totalddn+ddn;
				if (ddn<minddn) {minddn=ddn;}
				//printf("\n----k1--------------Dis from %d-%d=%.4f, totalddn=%.4f ",node,clusterNode1_[j],ddn,totalddn);
	}}
		mm=totalddn/minddn;
}

ddn=0.0,minddn=99999,totalddn=1.0;
if (cl==2){for (int j=0; j<k2; j++){ ddn=nodesDist_[node][clusterNode2_[j]];//printf("\n--------k2----------Dis from %d-%d=%.4f, totalddn=%.4f",node,clusterNode2_[j],ddn,totalddn);
	 	 if ((node !=clusterNode2_[j])&&(ddn<15)){ 
				totalddn=totalddn+ddn;
				if (ddn<minddn) {minddn=ddn;}
				//printf("\n--------k2----------Dis from %d-%d=%.4f, totalddn=%.4f",node,clusterNode2_[j],ddn,totalddn);
	}}
		mm=totalddn/minddn;
}
ddn=0.0,minddn=9999,totalddn=1.0;
if (cl==3){for (int j=0; j<k3; j++){ ddn=nodesDist_[node][clusterNode3_[j]];//printf("\n--------k2----------Dis from %d-%d=%.4f, totalddn=%.4f",node,clusterNode2_[j],ddn,totalddn);
	 	 if ((node !=clusterNode3_[j])&&(ddn<15)){ 
				totalddn=totalddn+ddn;
				if (ddn<minddn) {minddn=ddn;}
				//printf("\n--------k3----------Dis from %d-%d=%.4f, totalddn=%.4f ",node,clusterNode3_[j],ddn,totalddn);
	}}
		mm=totalddn/minddn;
}
ddn=0.0,minddn=9999,totalddn=1.0;
if (cl==4){for (int j=0; j<k4; j++){ ddn=nodesDist_[node][clusterNode4_[j]];//printf("\n-------k4-----------Dis from %d-%d=%.4f, totalddn=%.4f ",node,clusterNode4_[j],ddn,totalddn);
	 	 if ((node !=clusterNode4_[j])&&(ddn<15)){ 
				totalddn=totalddn+ddn;
				if (ddn<minddn) {minddn=ddn;}
				//printf("\n-------k4-----------Dis from %d-%d=%.4f, totalddn=%.4f ",node,clusterNode4_[j],ddn,totalddn);
	}}
		mm=totalddn/minddn;
}
ddn=0.0,minddn=9999,totalddn=1.0;
if (cl==5){for (int j=0; j<k5; j++){ ddn=nodesDist_[node][clusterNode5_[j]];//printf("\n---------k5 ---------Dis from %d-%d=%.4f, totalddn=%.4f ",node,clusterNode5_[j],ddn,totalddn);
	 	 if ((node !=clusterNode5_[j])&&(ddn<15)){ 
				totalddn=totalddn+ddn;
				if (ddn<minddn) {minddn=ddn;}
				//printf("\n---------k5 ---------Dis from %d-%d=%.4f, totalddn=%.4f ",node,clusterNode5_[j],ddn,totalddn);
	}}
		mm=totalddn/minddn;
}
ddn=0.0,minddn=9999,totalddn=1.0;
if (cl==6){for (int j=0; j<k6; j++){ ddn=nodesDist_[node][clusterNode6_[j]]; //printf("\n---------k6---------Dis from %d-%d=%.4f, totalddn=%.4f ",node,clusterNode6_[j],ddn,totalddn);
	 	 if ((node !=clusterNode6_[j])&&(ddn<15)){ 
				totalddn=totalddn+ddn;
				if (ddn<minddn) {minddn=ddn;}
				//printf("\n---------k6---------Dis from %d-%d=%.4f, totalddn=%.4f ",node,clusterNode6_[j],ddn,totalddn);
	}}
		mm=totalddn/minddn;
}

if (cl==7){for (int j=0; j<k7; j++){ ddn=nodesDist_[node][clusterNode7_[j]]; //printf("\n---------k7---------Dis from %d-%d=%.4f, totalddn=%.4f ",node,clusterNode7_[j],ddn,totalddn);
	 	 if ((node !=clusterNode7_[j])&&(ddn<15)){ 
				totalddn=totalddn+ddn;
				if (ddn<minddn) {minddn=ddn;}
				//printf("\n---------k7---------Dis from %d-%d=%.4f, totalddn=%.4f ",node,clusterNode7_[j],ddn,totalddn);
	}}
		mm=totalddn/minddn;
}

if (cl==8){for (int j=0; j<k8; j++){ ddn=nodesDist_[node][clusterNode8_[j]]; //printf("\n---------k8---------Dis from %d-%d=%.4f, totalddn=%.4f ",node,clusterNode8_[j],ddn,totalddn);
	 	 if ((node !=clusterNode8_[j])&&(ddn<15)){ 
				totalddn=totalddn+ddn;
				if (ddn<minddn) {minddn=ddn;}
				//printf("\n---------k8---------Dis from %d-%d=%.4f, totalddn=%.4f ",node,clusterNode8_[j],ddn,totalddn);
	}}
		mm=totalddn/minddn;
}

if (cl==9){for (int j=0; j<k9; j++){ ddn=nodesDist_[node][clusterNode9_[j]]; //printf("\n---------k9---------Dis from %d-%d=%.4f, totalddn=%.4f ",node,clusterNode9_[j],ddn,totalddn);
	 	 if ((node !=clusterNode9_[j])&&(ddn<15)){ 
				totalddn=totalddn+ddn;
				if (ddn<minddn) {minddn=ddn;}
				//printf("\n---------k9---------Dis from %d-%d=%.4f, totalddn=%.4f ",node,clusterNode9_[j],ddn,totalddn);
	}}
		mm=totalddn/minddn;
}

if (cl==10){for (int j=0; j<k10; j++){ ddn=nodesDist_[node][clusterNode10_[j]]; //printf("\n---------k10---------Dis from %d-%d=%.4f, totalddn=%.4f ",node,clusterNode10_[j],ddn,totalddn);
	 	 if ((node !=clusterNode10_[j])&&(ddn<15)){ 
				totalddn=totalddn+ddn;
				if (ddn<minddn) {minddn=ddn;}
				//printf("\n---------k10---------Dis from %d-%d=%.4f, totalddn=%.4f ",node,clusterNode10_[j],ddn,totalddn);
	}}
		mm=totalddn/minddn;
}

return mm;
}
//----------------------------------------------------
//------------------------------------------------
int BSAgent::getDensityAll(int node){
//Count number of node in R=20 for Cluster1
int density=0;
int dd; if(nn_<111){dd=11;} else {dd=13;}
for (int i = 0; i < nn_; i++) {
	  	 if ((currentE_[i]>0)&&(node !=nodeTT_[i])&&(nodesDist_[node][nodeTT_[i]]<dd)){ 
				density++;
				//printf("Dis from %d-%d=%.4f, density=%d \n",node,clusterNode1_[j],nodesDist_[node][clusterNode1_[j]],density);
	}}
return density;
}

//----------------------------------------------------

//------------------------------------------------------------------
void BSAgent::readBenchmarkData(vector<Point>& points)
{
    // load point cloud
    FILE *stream;
    //stream = fopen ("/home/tannd/ns-allinone-2.34/ns-2.34/mit/uAMPS/benchmark_hepta.dat","ra");
//stream = fopen ("/home/tannd/ns-allinone-2.34/ns-2.34/mit/uAMPS/sims/scen-100x200n09_.txt","ra");
//stream = fopen ("/home/tannd/ns-allinone-2.34/ns-2.34/mit/uAMPS/sims/scen-200n11_.txt","ra");
stream = fopen ("/home/tannd/ns-allinone-2.34/ns-2.34/mit/uAMPS/sims/scen-100n58_.txt","ra");
//Du lieu dau vao co cac truong cach nhau boi dau phay duoi**********
    unsigned int minpts, num_points, cluster=1, i = 0;
    double epsilon;
int nn=0;
 //   	fscanf(stream, "%u\n", &num_points);
	num_points=nn_;
    Point *p = (Point *) calloc(num_points, sizeof(Point));

    while (i < num_points)    {
  //        fscanf(stream, "%f,%f,%f,%d\n", &(p[i].x), &(p[i].y), &(p[i].z), &cluster);
	fscanf(stream, "%f,%f,\n", &(p[i].x), &(p[i].y));
	  p[i].z=0;	
          p[i].clusterID = UNCLASSIFIED;
          p[i].ID = nn;    nn++;
          points.push_back(p[i]);
          ++i;
    }

    free(p);
    fclose(stream);
/*
printf("\nCac phan tu da doc duoc tu FILE");
 vector<Point>::iterator iter;
    for(iter = points.begin(); iter != points.end(); ++iter)    {  
	printf("\nDB =iter->ID=%d(%.4f,%.4f)================================================",iter->ID,iter->x,iter->y); fflush(stdout);	
    }
*/



}
//---------------------------------------------------------------------
//----------------------------------------------------
int BSAgent::getSimilar(int k1, int k2, int k3){
	int similar=0;      
	if (((k1==k2-1)||(k1==k2+1)||(k2==k1-1)||(k2==k1+1)) and ((k1==k3-1)||(k1==k3+1)||(k3==k1-1)||(k3==k1+1))and ((k2==k3-1)||(k2==k3+1)||(k3==k2-1)||(k3==k2+1))){
		similar=9;
      }
return similar;
}
//------------------------------------------------------------------
void BSAgent::printResults(vector<Point>& points, int num_points)
{
    int i = 0; 
    printf("Number of points: %u\n"
        " x     y     z     cluster_id\n"
        "-----------------------------\n"
        , num_points);  fflush(stdout);	


    while (i < num_points)
    {
          printf("%d:\t%5.2lf, 	%5.2lf,	 %5.2lf: 	%d\n",points[i].ID,
                 points[i].x,
                 points[i].y, points[i].z,
                 points[i].clusterID);
          ++i;
    }
fflush(stdout);	
}

//-----------------------------------------------------------------

