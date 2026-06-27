# tfrc_project.tcl
set ns [new Simulator]

# --------------------------
# MODE: 0 TCP only | 1 TCP+UDP no control | 2 TCP+UDP controlled
# اگر از خط فرمان عدد دادی، همونو می‌گیره:  ns tfrc_project.tcl 2
# --------------------------
set MODE 2
if {[info exists argv] && [llength $argv] > 0} {
  set MODE [lindex $argv 0]
}

# --------------------------
# Logging
# --------------------------
set tr [open out.tr w]
$ns trace-all $tr
set nf [open out.nam w]
$ns namtrace-all $nf

# فقط برای MODE=2
set rf [open rate.tr w]

# --------------------------
# Nodes
# --------------------------
set tcpSrc [$ns node]
set udpSrc [$ns node]
set r1 [$ns node]
set r2 [$ns node]
set sinkNode [$ns node]

# --------------------------
# Links
# --------------------------
$ns duplex-link $tcpSrc $r1 10Mb 10ms DropTail
$ns duplex-link $udpSrc $r1 10Mb 10ms DropTail
$ns duplex-link $r2 $sinkNode 10Mb 10ms DropTail

# Bottleneck
$ns duplex-link $r1 $r2 1Mb 20ms DropTail
$ns queue-limit $r1 $r2 50

# برای NAM
$ns duplex-link-op $r1 $r2 orient right
$ns duplex-link-op $tcpSrc $r1 orient right-up
$ns duplex-link-op $udpSrc $r1 orient right-down
$ns duplex-link-op $r2 $sinkNode orient right

# --------------------------
# Queue monitor (IMPORTANT)
# این آبجکت رو مستقیم می‌خونیم
# --------------------------
set qlog [open qmon.tr w]
set qmon [$ns monitor-queue $r1 $r2 $qlog 0.1]

# --------------------------
# Helpers
# --------------------------
proc bps_to_nsrate {bps} {
  if {$bps >= 1000000} {
    return "[expr {$bps/1000000.0}]Mb"
  } else {
    return "[expr {$bps/1000.0}]Kb"
  }
}

# سعی می‌کنه از qmon طول صف (packet count) رو بگیره.
# چون اسم فیلد تو نسخه‌ها فرق می‌کنه، چند حالت رو امتحان می‌کنه.
proc get_qlen_from_qmon {} {
  global qmon
  set qlen 0

  # چند اسم رایج
  foreach field {pkts_ parrivals_ qlen_} {
    if {[catch {set tmp [$qmon set $field]} err] == 0} {
      # tmp ممکنه cumulative باشه (مثلاً parrivals_)، ولی pkts_ معمولاً current queue pkts هست
      # ما فقط عددی بودن رو چک می‌کنیم
      if {[string is double -strict $tmp]} {
        set qlen $tmp
        break
      }
    }
  }
  return $qlen
}

# --------------------------
# Controller params (MODE=2)
# rate is in bps (عدد)
# --------------------------
set ctrl_dt 0.2
set rate 600000     ;# 600Kb شروع
set q_low 10
set q_mid 25
set q_high 35

# برای تشخیص drop هم یک شمارنده می‌گذاریم
set prev_drops 0

proc get_drops_from_qmon {} {
  global qmon
  # drops_ معمولاً وجود دارد
  if {[catch {set d [$qmon set drops_]} err] == 0} {
    if {[string is double -strict $d]} { return $d }
  }
  return 0
}

proc ctrl_udp {} {
  global ns cbr rate ctrl_dt rf q_low q_mid q_high prev_drops

  set qlen [get_qlen_from_qmon]
  set drops [get_drops_from_qmon]

  # اگر drop جدید داشتیم، سریع کاهش بده
  set newdrop 0
  if {$drops > $prev_drops} {
    set newdrop 1
  }
  set prev_drops $drops

  # سیاست کنترل (TFRC-like ساده):
  # - drop یا صف زیاد => کاهش
  # - صف کم => افزایش آهسته/سریع
  if {$newdrop == 1 || $qlen >= $q_high} {
    set rate [expr {$rate * 0.85}]
  } elseif {$qlen >= $q_mid} {
    set rate [expr {$rate * 1.001}]
  } elseif {$qlen >= $q_low} {
    set rate [expr {$rate * 1.005}]
  } else {
    set rate [expr {$rate * 1.02}]
  }

  # clamp (bps)
  if {$rate < 50000}   { set rate 50000 }
  if {$rate > 2000000} { set rate 2000000 }  ;# سقف 2Mb برای اینکه congest دیده بشه

  # اعمال روی CBR
  $cbr set rate_ [bps_to_nsrate $rate]

  # لاگ: time rate(bps) qlen(pkts) drops cumulative
  puts $rf "[$ns now] $rate $qlen $drops"
  flush $rf

  $ns at [expr {[$ns now] + $ctrl_dt}] "ctrl_udp"
}

# --------------------------
# TCP flow
# --------------------------
set tcp [new Agent/TCP/Newreno]
$ns attach-agent $tcpSrc $tcp
set tcpsink [new Agent/TCPSink]
$ns attach-agent $sinkNode $tcpsink
$ns connect $tcp $tcpsink

set ftp [new Application/FTP]
$ftp attach-agent $tcp

# --------------------------
# UDP flow (optional)
# --------------------------
if {$MODE != 0} {
  set udp [new Agent/UDP]
  $ns attach-agent $udpSrc $udp
  set null [new Agent/Null]
  $ns attach-agent $sinkNode $null
  $ns connect $udp $null

  set cbr [new Application/Traffic/CBR]
  $cbr attach-agent $udp
  $cbr set packetSize_ 1000
  $cbr set random_ false

  if {$MODE == 1} {
    $cbr set rate_ 2Mb
  } elseif {$MODE == 2} {
    $cbr set rate_ [bps_to_nsrate $rate]
  }

  $ns at 0.5 "$cbr start"
  $ns at 10.0 "$cbr stop"

  if {$MODE == 2} {
    $ns at 0.6 "ctrl_udp"
  }
}

# --------------------------
# Schedule TCP
# --------------------------
$ns at 0.5 "$ftp start"
$ns at 10.0 "$ftp stop"

# --------------------------
# Finish
# --------------------------
proc finish {} {
  global ns tr nf rf qlog
  $ns flush-trace
  close $tr
  close $nf
  close $rf
  close $qlog
  exit 0
}
$ns at 10.1 "finish"
$ns run
