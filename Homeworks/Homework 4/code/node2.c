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
} dt2;

int directcosts2[] = {3, 1, 0, 2};
int neighbors2[] = {0, 1, 3};

/* students to write the following two routines, and maybe some others */

int mincost2(n)
  int n;
{
  int min = dt2.costs[n][0];
  for (int v = 1; v < 4; v++)
    if (dt2.costs[n][v] < min) min = dt2.costs[n][v];
  return min;
}

void send_distancetable2()
{
  struct rtpkt pkt;
  pkt.sourceid = 2;
  for (int i = 0; i < 4; i++) pkt.mincost[i] = mincost2(i);

  printf("t=%f node2: sending [%d, %d, %d, %d] to neighbors.\n", clocktime, pkt.mincost[0], pkt.mincost[1], pkt.mincost[2], pkt.mincost[3]);

  for (int i = 0; i < 3; i++) {
    pkt.destid = neighbors2[i];
    tolayer2(pkt);
  }
}

void rtinit2() 
{
  for (int i = 0; i < 4; i++)
    for (int j = 0; j < 4; j++)
      dt2.costs[i][j] = 999;

  for (int i = 0; i < 4; i++) dt2.costs[i][i] = directcosts2[i]; 

  printf("t=%f rtinit2: table initialized.\n", clocktime);
  printdt2(&dt2);

  send_distancetable2();
}

void rtupdate2(rcvdpkt)
  struct rtpkt *rcvdpkt;
{
  int updated = 0;

  for (int i = 0; i < 4; i++) {
    int new_cost = directcosts2[rcvdpkt->sourceid] + rcvdpkt->mincost[i];
    if (new_cost > 999) new_cost = 999;
    
    int old_mincost = mincost2(i);
    dt2.costs[i][rcvdpkt->sourceid] = new_cost;
    
    if (old_mincost != mincost2(i))
      updated = 1;
  }

  printf("t=%f rtupdate2: received [%d, %d, %d, %d] from node %d and mincosts %s\n", clocktime, rcvdpkt->mincost[0], rcvdpkt->mincost[1], rcvdpkt->mincost[2], rcvdpkt->mincost[3], rcvdpkt->sourceid, updated ? "updated" : "did not update");
  printdt2(&dt2);

  if (updated) 
    send_distancetable2();
}


printdt2(dtptr)
  struct distance_table *dtptr;
  
{
  printf("                via     \n");
  printf("   D2 |    0     1    3 \n");
  printf("  ----|-----------------\n");
  printf("     0|  %3d   %3d   %3d\n",dtptr->costs[0][0],
	 dtptr->costs[0][1],dtptr->costs[0][3]);
  printf("dest 1|  %3d   %3d   %3d\n",dtptr->costs[1][0],
	 dtptr->costs[1][1],dtptr->costs[1][3]);
  printf("     3|  %3d   %3d   %3d\n",dtptr->costs[3][0],
	 dtptr->costs[3][1],dtptr->costs[3][3]);
}







