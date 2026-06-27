BEGIN{
  tcp_sent_bytes=0; tcp_recv_bytes=0;
  udp_sent_bytes=0; udp_recv_bytes=0;

  tcp_sent_pkts=0;  tcp_recv_pkts=0;
  udp_sent_pkts=0;  udp_recv_pkts=0;

  t_start=-1;
  t_end=0;
}

{
  event=$1; time=$2; from=$3; to=$4; type=$5; size=$6;

  # شروع و پایان زمان شبیه‌سازی از روی اولین و آخرین event
  if (t_start < 0) t_start=time;
  if (time > t_end) t_end=time;

  # --- SENT (روی لینک اول: tcpSrc->r1 و udpSrc->r1) ---
  # در trace شما:
  # tcpSrc = node 0
  # udpSrc = node 1
  # r1     = node 2
  if (event=="+" && to==2) {
    if (type=="tcp") {
      tcp_sent_bytes += size;
      tcp_sent_pkts++;
    }
    if (type=="cbr") {
      udp_sent_bytes += size;
      udp_sent_pkts++;
    }
  }

  # --- RECEIVED (روی مقصد: r2->sinkNode یعنی 3->4 و event=r) ---
  # sinkNode = node 4
  if (event=="r" && to==4) {
    if (type=="tcp") {
      tcp_recv_bytes += size;
      tcp_recv_pkts++;
    }
    if (type=="cbr") {
      udp_recv_bytes += size;
      udp_recv_pkts++;
    }
  }
}

END{
  duration = t_end - t_start;
  if (duration <= 0) duration = 1;

  tcp_thr_mbps = (tcp_recv_bytes*8.0)/(duration*1000000.0);
  udp_thr_mbps = (udp_recv_bytes*8.0)/(duration*1000000.0);

  tcp_loss = 0;
  udp_loss = 0;
  if (tcp_sent_pkts > 0) tcp_loss = (tcp_sent_pkts - tcp_recv_pkts)*100.0/tcp_sent_pkts;
  if (udp_sent_pkts > 0) udp_loss = (udp_sent_pkts - udp_recv_pkts)*100.0/udp_sent_pkts;

  # Jain Fairness Index based on throughput
  x1 = tcp_thr_mbps;
  x2 = udp_thr_mbps;
  n = 2;
  denom = n*(x1*x1 + x2*x2);
  jain = 0;
  if (denom > 0) jain = ((x1+x2)*(x1+x2))/denom;

  printf("Duration: %.3f sec\n", duration);

  printf("\nTCP:\n");
  printf("  Sent pkts: %d | Recv pkts: %d | Loss: %.2f%%\n", tcp_sent_pkts, tcp_recv_pkts, tcp_loss);
  printf("  Throughput: %.4f Mbps\n", tcp_thr_mbps);

  printf("\nUDP (CBR):\n");
  printf("  Sent pkts: %d | Recv pkts: %d | Loss: %.2f%%\n", udp_sent_pkts, udp_recv_pkts, udp_loss);
  printf("  Throughput: %.4f Mbps\n", udp_thr_mbps);

  printf("\nJain Fairness (TCP vs UDP): %.4f\n", jain);
}
