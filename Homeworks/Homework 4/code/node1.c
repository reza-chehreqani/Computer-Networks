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
} dt1;

int directcosts1[] = {1, 0, 1, 999};
int neighbors1[] = {0, 2};

/* students to write the following two routines, and maybe some others */

int mincost1(n)
  int n;
{
  int min = dt1.costs[n][0];
  for (int v = 1; v < 4; v++)
    if (dt1.costs[n][v] < min) min = dt1.costs[n][v];
  return min;
}

void send_distancetable1()
{
  struct rtpkt pkt;
  pkt.sourceid = 1;
  for (int i = 0; i < 4; i++) pkt.mincost[i] = mincost1(i);

  printf("t=%f node1: sending [%d, %d, %d, %d] to neighbors.\n", clocktime, pkt.mincost[0], pkt.mincost[1], pkt.mincost[2], pkt.mincost[3]);

  for (int i = 0; i < 2; i++) {
    pkt.destid = neighbors1[i];
    tolayer2(pkt);
  }
}

rtinit1() 
{
  for (int i = 0; i < 4; i++)
    for (int j = 0; j < 4; j++)
      dt1.costs[i][j] = 999;

  for (int i = 0; i < 4; i++) dt1.costs[i][i] = directcosts1[i]; 

  printf("t=%f rtinit1: table initialized.\n", clocktime);
  printdt1(&dt1);

  send_distancetable1();
}

void rtupdate1(rcvdpkt)
  struct rtpkt *rcvdpkt;
{
  int updated = 0;

  for (int i = 0; i < 4; i++) {
    int new_cost = directcosts1[rcvdpkt->sourceid] + rcvdpkt->mincost[i];
    if (new_cost > 999) new_cost = 999;
    
    int old_mincost = mincost1(i);
    dt1.costs[i][rcvdpkt->sourceid] = new_cost;
    
    if (old_mincost != mincost1(i))
      updated = 1;
  }

  printf("t=%f rtupdate1: received [%d, %d, %d, %d] from node %d and mincosts %s\n", clocktime, rcvdpkt->mincost[0], rcvdpkt->mincost[1], rcvdpkt->mincost[2], rcvdpkt->mincost[3], rcvdpkt->sourceid, updated ? "updated" : "did not update");
  printdt1(&dt1);

  if (updated)
    send_distancetable1();
}


printdt1(dtptr)
  struct distance_table *dtptr;
  
{
  printf("             via   \n");
  printf("   D1 |    0     2 \n");
  printf("  ----|-----------\n");
  printf("     0|  %3d   %3d\n",dtptr->costs[0][0], dtptr->costs[0][2]);
  printf("dest 2|  %3d   %3d\n",dtptr->costs[2][0], dtptr->costs[2][2]);
  printf("     3|  %3d   %3d\n",dtptr->costs[3][0], dtptr->costs[3][2]);

}



linkhandler1(linkid, newcost)   
int linkid, newcost;   
/* called when cost from 1 to linkid changes from current value to newcost*/
/* You can leave this routine empty if you're an undergrad. If you want */
/* to use this routine, you'll need to change the value of the LINKCHANGE */
/* constant definition in prog3.c from 0 to 1 */
	
{
  int diff = newcost - directcosts1[linkid];
  directcosts1[linkid] = newcost;
  
  int changed = 0;

  for (int i = 0; i < 4; i++) {
    if (dt1.costs[i][linkid] != 999) {
      int new_cost = dt1.costs[i][linkid] + diff;
      if (new_cost > 999) new_cost = 999;

      int old_mincost = mincost1(i);
      dt1.costs[i][linkid] = new_cost;

      if (old_mincost != mincost1(i))
        changed = 1;
    }
  }

  printf("t=%f linkhandler1: cost to node %d changed to %d and mincosts %s\n", clocktime, linkid, newcost, changed ? "updated" : "did not update");
  printdt1(&dt1);

  if (changed)
    send_distancetable1();
}


