#include <stdio.h>

struct rtpkt {
  int sourceid;       /* id of sending router sending this pkt */
  int destid;         /* id of router to which pkt being sent 
                         (must be an immediate neighbor) */
  int mincost[4];    /* min cost to node 0 ... 3 */
  };

extern int TRACE;
extern int YES;
extern int NO;
extern float clocktime;

struct distance_table 
{
  int costs[4][4];
} dt0;

int directcosts0[] = {0, 1, 3, 7};
int neighbors0[] = {1, 2, 3};

/* students to write the following two routines, and maybe some others */

int mincost0(n)
  int n;
{
  int min = dt0.costs[n][0];
  for (int v = 1; v < 4; v++)
    if (dt0.costs[n][v] < min) min = dt0.costs[n][v];
  return min;
}

void send_distancetable0()
{
  struct rtpkt pkt;
  pkt.sourceid = 0;
  for (int i = 0; i < 4; i++) pkt.mincost[i] = mincost0(i);

  printf("t=%f node0: sending [%d, %d, %d, %d] to neighbors.\n", clocktime, pkt.mincost[0], pkt.mincost[1], pkt.mincost[2], pkt.mincost[3]);

  for (int i = 0; i < 3; i++) {
    pkt.destid = neighbors0[i];
    tolayer2(pkt);
  }
}

void rtinit0() 
{
  for (int i = 0; i < 4; i++)
    for (int j = 0; j < 4; j++)
      dt0.costs[i][j] = 999;

  for (int i = 0; i < 4; i++) dt0.costs[i][i] = directcosts0[i]; 

  printf("t=%f rtinit0: table initialized.\n", clocktime);
  printdt0(&dt0);

  send_distancetable0();
}

void rtupdate0(rcvdpkt)
  struct rtpkt *rcvdpkt;
{
  int updated = 0;

  for (int i = 0; i < 4; i++) {
    int new_cost = directcosts0[rcvdpkt->sourceid] + rcvdpkt->mincost[i];
    if (new_cost > 999) new_cost = 999;
    
    int old_mincost = mincost0(i);
    dt0.costs[i][rcvdpkt->sourceid] = new_cost;
    
    if (old_mincost != mincost0(i))
      updated = 1;
  }

  printf("t=%f rtupdate0: received [%d, %d, %d, %d] from node %d and mincosts %s\n", clocktime, rcvdpkt->mincost[0], rcvdpkt->mincost[1], rcvdpkt->mincost[2], rcvdpkt->mincost[3], rcvdpkt->sourceid, updated ? "updated" : "did not update");
  printdt0(&dt0);

  if (updated)
    send_distancetable0();
}


printdt0(dtptr)
  struct distance_table *dtptr;
  
{
  printf("                via     \n");
  printf("   D0 |    1     2    3 \n");
  printf("  ----|-----------------\n");
  printf("     1|  %3d   %3d   %3d\n",dtptr->costs[1][1],
	 dtptr->costs[1][2],dtptr->costs[1][3]);
  printf("dest 2|  %3d   %3d   %3d\n",dtptr->costs[2][1],
	 dtptr->costs[2][2],dtptr->costs[2][3]);
  printf("     3|  %3d   %3d   %3d\n",dtptr->costs[3][1],
	 dtptr->costs[3][2],dtptr->costs[3][3]);
}

linkhandler0(linkid, newcost)   
  int linkid, newcost;

/* called when cost from 0 to linkid changes from current value to newcost*/
/* You can leave this routine empty if you're an undergrad. If you want */
/* to use this routine, you'll need to change the value of the LINKCHANGE */
/* constant definition in prog3.c from 0 to 1 */
	
{
  int diff = newcost - directcosts0[linkid];
  directcosts0[linkid] = newcost;
  
  int changed = 0;

  for (int i = 0; i < 4; i++) {
    if (dt0.costs[i][linkid] != 999) {
      int new_cost = dt0.costs[i][linkid] + diff;
      if (new_cost > 999) new_cost = 999;

      int old_mincost = mincost0(i);
      dt0.costs[i][linkid] = new_cost;
      
      if (old_mincost != mincost0(i))
        changed = 1;
    }
  }

  printf("t=%f linkhandler0: cost to node %d changed to %d and mincosts %s\n", clocktime, linkid, newcost, changed ? "updated" : "did not update");
  printdt0(&dt0);

  if (changed)
    send_distancetable0();
}

