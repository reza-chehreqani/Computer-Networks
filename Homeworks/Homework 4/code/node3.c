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
} dt3;

int directcosts3[] = {7, 999, 2, 0};
int neighbors3[] = {0, 2};

/* students to write the following two routines, and maybe some others */

int mincost3(n)
  int n;
{
  int min = dt3.costs[n][0];
  for (int v = 1; v < 4; v++)
    if (dt3.costs[n][v] < min) min = dt3.costs[n][v];
  return min;
}

void send_distancetable3()
{
  struct rtpkt pkt;
  pkt.sourceid = 3;
  for (int i = 0; i < 4; i++) pkt.mincost[i] = mincost3(i);

  printf("t=%f node3: sending [%d, %d, %d, %d] to neighbors.\n", clocktime, pkt.mincost[0], pkt.mincost[1], pkt.mincost[2], pkt.mincost[3]);

  for (int i = 0; i < 2; i++) {
    pkt.destid = neighbors3[i];
    tolayer2(pkt);
  }
}

void rtinit3() 
{
  for (int i = 0; i < 4; i++)
    for (int j = 0; j < 4; j++)
      dt3.costs[i][j] = 999;

  for (int i = 0; i < 4; i++) dt3.costs[i][i] = directcosts3[i]; 

  printf("t=%f rtinit3: table initialized.\n", clocktime);
  printdt3(&dt3);

  send_distancetable3();
}

void rtupdate3(rcvdpkt)
  struct rtpkt *rcvdpkt;
{
  int updated = 0;

  for (int i = 0; i < 4; i++) {
    int new_cost = directcosts3[rcvdpkt->sourceid] + rcvdpkt->mincost[i];
    if (new_cost > 999) new_cost = 999;
    
    int old_mincost = mincost3(i);
    dt3.costs[i][rcvdpkt->sourceid] = new_cost;
    
    if (old_mincost != mincost3(i))
      updated = 1;
  }

  printf("t=%f rtupdate3: received [%d, %d, %d, %d] from node %d and mincosts %s\n", clocktime, rcvdpkt->mincost[0], rcvdpkt->mincost[1], rcvdpkt->mincost[2], rcvdpkt->mincost[3], rcvdpkt->sourceid, updated ? "updated" : "did not update");
  printdt3(&dt3);

  if (updated) 
    send_distancetable3();
}


printdt3(dtptr)
  struct distance_table *dtptr;
  
{
  printf("             via     \n");
  printf("   D3 |    0     2 \n");
  printf("  ----|-----------\n");
  printf("     0|  %3d   %3d\n",dtptr->costs[0][0], dtptr->costs[0][2]);
  printf("dest 1|  %3d   %3d\n",dtptr->costs[1][0], dtptr->costs[1][2]);
  printf("     2|  %3d   %3d\n",dtptr->costs[2][0], dtptr->costs[2][2]);

}







