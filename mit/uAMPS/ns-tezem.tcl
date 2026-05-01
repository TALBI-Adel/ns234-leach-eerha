############################################################################
#
# This code was developed as part of the MIT uAMPS project. (June, 2000)
#
############################################################################


# Message Constants
# Message Constants
set DATA           3
set MAC_BROADCAST  0xffffffff
set LINK_BROADCAST 0xffffffff
set BYTES_ID       2
set INFO           4
set BS_CH_INFO     5
set opt(nnn_)          [expr $opt(nn) - 1] ;# Number of non-BS nodes
############################################################################
#
# LEACH-C Application
#
############################################################################

Class LEACH/TEZEM -superclass Application/LEACH


LEACH/TEZEM instproc init args {
  global gnewsch1 time1 TDMAdftbc_  allNextNode_ TDMA1_ TDMA2_ TDMA3_ TDMA4_ TDMA5_ TDMA6_ TDMA7_ TDMA8_ TDMA9_ TDMA10_  TDMA11_ TDMA12_ 
  global dataRecv1_ dataRecv2_ dataRecv3_ dataRecv4_ dataRecv5_ dataRecv6_ dataRecv7_ dataRecv8_ dataRecv9_ dataRecv10_ dataRecv11_ dataRecv12_ 
  $self instvar next_hop_ hasNextHop_ TDMAschedule_ my_CH_ parent_hop_ 
  $self next $args
 global numsend_ numrecv_  numsendAdv_  
	set gnewsch1 ""
  	set TDMAschedule_ ""
	set next_hop_ ""  
	set parent_hop_ ""
	set time1 0  
	set numsend_ 0
	set numrecv_ 0
        set hasNextHop_ 0
	set TDMAdftbc_ ""
	set my_CH_ ""
	set allNextNode_ ""
	set TDMA1_ ""
	set TDMA2_ ""
	set TDMA3_ ""
	set TDMA4_ ""
	set TDMA5_ ""
	set TDMA6_ ""
	set TDMA7_ ""
	set TDMA8_ ""
	set TDMA9_ ""
	set TDMA10_ ""
	set TDMA11_ ""
	set TDMA12_ ""


	set dataRecv1_ ""
	set dataRecv2_ ""
	set dataRecv3_ ""
	set dataRecv4_ ""
	set dataRecv5_ ""
	set dataRecv6_ ""
	set dataRecv7_ ""
	set dataRecv8_ ""
	set dataRecv9_ ""
	set dataRecv10_ ""
	set dataRecv11_ ""
	set dataRecv12_ ""
	set numsend_ 0
	set numrecv_ 0
	set numsendAdv_ 0
}

LEACH/TEZEM instproc start {} {
global gnewsch1 TDMAdftbc_ allNextNode_
  [$self mac] set node_num_ [$self nodeID]
  $self advertiseInfo
  $self checkAlive 
  set time1 0  
}
#--------------------------------------------------------------------------------------------
# Delete TDMA schedule every once for a ch_time (20 seconds)
#Ham nay goi bang lenh: $ns_ at $next_change_time_ "deleteTdma" 
proc deleteTdma {} {
  global gnewsch1 time1 ns_
  if {[$ns_ now] != $time1} {
    	set gnewsch1 ""
	set TDMAdftbc_ ""
	set allNextNode_ ""
	set TDMA1_ ""
	set TDMA2_ ""
	set TDMA3_ ""
	set TDMA4_ ""
	set TDMA5_ ""
	set TDMA5_ ""
	set TDMA7_ ""
	set TDMA8_ ""
	set TDMA9_ ""
	set TDMA10_ ""
	set TDMA11_ ""
	set TDMA12_ ""
    	set time1 [$ns_ now]
  }
  return 
}

####--------------------------------------------------------------------------------------------

############################################################################
#
# Centralized Cluster Formation Set-up Functions
#
############################################################################

LEACH/TEZEM instproc advertiseInfo {} {

  global ns_ chan opt bs INFO MAC_BROADCAST LINK_BROADCAST BYTES_ID  numsendAdv_

  $self instvar code_ beginningE_ now_ alive_

  # Check the alive status of the node.  If the node has run out of
  # energy, it no longer functions in the network.
  set ISalive [[[$self node] set netif_(0)] set alive_]
  if {$alive_ == 1 && $ISalive == 0} {
#    puts "Node [$self nodeID] is DEAD!!!! Energy = [[$self getER] query]"
    $chan removeif [[$self node] set netif_(0)]
    set alive_ 0
    set opt(nn_) [expr $opt(nn_) - 1]
  }
  if {$alive_ == 0} {return}

  # Send (X,Y)-coordinates and current energy information to BS.
  $self setCode $opt(bsCode)
  $self WakeUp
  set now_ [$ns_ now]
  set nodeID [$self nodeID]
  set X [$self getX]
  set Y [$self getY]
  set E [[$self getER] query]
  set mac_dst $MAC_BROADCAST
  set link_dst $LINK_BROADCAST
  set msg [list [list [list $X $Y $E]]]
  set datasize [expr $BYTES_ID * [llength [list $X $Y $E]]] 
  set dist [nodeToBSDist [$self node] $bs] 

 set dist [expr	[nodeToBSDist [$self node] $bs] +1 ]

  set beginningE_ $E
#puts "-------------------------------------------------opt(adv_info_time)=$opt(adv_info_time)"
  # Each node transmits to the base station in a given time slot.
  set xmitat [expr [$ns_ now] + [expr $nodeID * $opt(adv_info_time)]]
incr numsendAdv_  
  $ns_ at $xmitat "$self send $mac_dst $link_dst $INFO $msg $datasize $dist $code_"
  $self GoToSleep
  # Must wake up to hear cluster information from the base station. 
  set wakeUpTime [expr [$ns_ now] + $opt(finish_adv)]
  $ns_ at $wakeUpTime "$self WakeUp"
}
    
############################################################################
#
# Helper Functions from ns-leach
#
############################################################################

LEACH/TEZEM  instproc node {} {
  return [[$self agent] set node_]
}

LEACH/TEZEM  instproc nodeID {} {
  return [[$self node] id]
}

LEACH/TEZEM  instproc mac {} {
  return [[$self node] set mac_(0)]
}

LEACH/TEZEM  instproc getX {} {
  return [[$self node] set X_]
}

LEACH/TEZEM  instproc getY {} {
  return [[$self node] set Y_]
}

LEACH/TEZEM  instproc getER {} {
  set er [[$self node] getER]
  return $er
}

LEACH/TEZEM  instproc setCode code {
  $self instvar code_
  set code_ $code
  [$self mac] set code_ $code
}

LEACH/TEZEM  instproc GoToSleep {} {
  global opt ns_
  $self instvar begin_idle_ begin_sleep_
  set nodeID [$self nodeID]
   
  [[$self node] set netif_(0)] set sleep_ 1

  # If node has been awake, remove idle energy (e.g., the amount of energy
  # dissipated while the node is in the idle state).  Otherwise, the node
  # has been asleep and must remove sleep energy (e.g., the amount of
  # energy dissipated while the node is in the sleep state).
  if {$begin_idle_ > $begin_sleep_} {
    set idle_energy [expr $opt(Pidle) * [expr [$ns_ now] - $begin_idle_]]    
    [$self getER] remove $idle_energy
  } else {
    set sleep_energy [expr $opt(Psleep) * [expr [$ns_ now] - $begin_sleep_]]    
    [$self getER] remove $sleep_energy
  }
  set begin_sleep_ [$ns_ now]
  set begin_idle_ 0
}

LEACH/TEZEM  instproc WakeUp {} {
  global opt ns_ node_
  $self instvar begin_idle_ begin_sleep_
  $self instvar hasNextHop_ next_hop_  my_CH_
  set nodeID [$self nodeID]
#  
# Wake up sender and receiver
  [[$self node] set netif_(0)] set sleep_ 0

	if {$next_hop_ >0} {
		#set next_hop_ $my_CH_
	#	puts "------------next_hop_=$next_hop_ is waking up...   hasNextHop_=$hasNextHop_"
	      [$node_($next_hop_) set netif_(0)] set sleep_ 0
 	 }
  
  # If node has been asleep, remove sleep energy (e.g., the amount of energy
  # dissipated while the node is in the sleep state).  Otherwise, the node
  # has been idling and must remove idle energy (e.g., the amount of
  # energy dissipated while the node is in the idle state).
  if {$begin_sleep_ > $begin_idle_} {
    set sleep_energy [expr $opt(Psleep) * [expr [$ns_ now] - $begin_sleep_]]    
    [$self getER] remove $sleep_energy
  } else {
    set idle_energy [expr $opt(Pidle) * [expr [$ns_ now] - $begin_idle_]]  
    [$self getER] remove $idle_energy
  }
  set begin_idle_ [$ns_ now]
  set begin_sleep_ 0
}

############################################################################
#
# Cluster Head Functions - from LEACH
#
############################################################################

LEACH/TEZEM  instproc setClusterHead {} {
  $self instvar isch_ hasbeench_
  set isch_ 1
  set hasbeench_ 1
  return 
}

LEACH/TEZEM  instproc unsetClusterHead {} {
  $self instvar isch_
  set isch_ 0
  return 
}


############################################################################
#
# Receiving Functions
#
############################################################################

LEACH/TEZEM instproc recv {args} {

  global BS_CH_INFO DATA  numrecv_

  set msg_type [[$self agent] set packetMsg_]
  set chID [lindex $args 0]
  set sender [lindex $args 1]
  set data_size [lindex $args 2]
  set msg [lrange $args 3 end]
  set nodeID [$self nodeID]
# incr numrecv_
  if {$msg_type == $BS_CH_INFO} {
    $self recvBS_CH_INFO $msg
  } elseif {$msg_type == $DATA && $nodeID == $chID} {
    $self recvDATA $msg
  }

}
LEACH/TEZEM instproc recvDATA {msg} {

  global ns_ opt allNextNode_ dataRecv1_ dataRecv2_ dataRecv3_ dataRecv4_ dataRecv5_ dataRecv6_ dataRecv7_ dataRecv8_ dataRecv9_ dataRecv10_ dataRecv11_ dataRecv12_
	global TDMA1_ TDMA2_ TDMA3_ TDMA4_ TDMA5_  numrecv_  TDMA6_ TDMA7_ TDMA8_ TDMA9_ TDMA10_ TDMA11_ TDMA12_ 
  $self instvar TDMAschedule_ receivedFrom_ dataReceived_ my_CH_  

  set chID [$self nodeID]
  set nodeID [lindex $msg 0]

  set pos_node [expr [lsearch $TDMAschedule_ $nodeID]+0]    
 set pos_myCH [expr [lsearch $TDMAschedule_ $my_CH_] - 1]   

set ch_node  [lindex $allNextNode_ $nodeID]
 set last_node [expr [llength $TDMAschedule_] - 1]
  if {$chID == [lindex $TDMAschedule_ $last_node]} {
  	set last_node [expr $last_node - 1]
#	    set numrecv_ [expr $numrecv_ - 1]
  }
 if {[lsearch $TDMA1_ $nodeID] != -1} {
  	lappend dataRecv1_ $nodeID
	set receivedFrom_ $dataRecv1_
  }
 if {[lsearch $TDMA2_ $nodeID] != -1} {
  	lappend dataRecv2_ $nodeID
	set receivedFrom_ $dataRecv2_
  }
 if {[lsearch $TDMA3_ $nodeID] != -1} {
  	lappend dataRecv3_ $nodeID
	set receivedFrom_ $dataRecv3_
  }
 if {[lsearch $TDMA4_ $nodeID] != -1} {
  	lappend dataRecv4_ $nodeID
	set receivedFrom_ $dataRecv4_
  }
 if {[lsearch $TDMA5_ $nodeID] != -1} {
  	lappend dataRecv5_ $nodeID
	set receivedFrom_ $dataRecv5_
  }
 if {[lsearch $TDMA6_ $nodeID] != -1} {
  	lappend dataRecv6_ $nodeID
	set receivedFrom_ $dataRecv6_
  }
 if {[lsearch $TDMA7_ $nodeID] != -1} {
  	lappend dataRecv7_ $nodeID
	set receivedFrom_ $dataRecv7_
  }

 if {[lsearch $TDMA8_ $nodeID] != -1} {
  	lappend dataRecv8_ $nodeID
	set receivedFrom_ $dataRecv8_
  }

 if {[lsearch $TDMA9_ $nodeID] != -1} {
  	lappend dataRecv9_ $nodeID
	set receivedFrom_ $dataRecv9_
  }

 if {[lsearch $TDMA10_ $nodeID] != -1} {
  	lappend dataRecv10_ $nodeID
	set receivedFrom_ $dataRecv10_
  }
 if {[lsearch $TDMA11_ $nodeID] != -1} {
  	lappend dataRecv11_ $nodeID
	set receivedFrom_ $dataRecv11_
  }

 if {[lsearch $TDMA12_ $nodeID] != -1} {
  	lappend dataRecv12_ $nodeID
	set receivedFrom_ $dataRecv12_
  }

  incr numrecv_

#set numrecv_ [expr $numrecv_ + [llength $receivedFrom_]]
  #set receivedFrom_ [lappend receivedFrom_ $nodeID]

# puts "$chID<--$nodeID received data ($msg) from $nodeID at [$ns_ now], sender=$nodeID,$ch_node===$my_CH_, pos:$pos_node == $pos_myCH, numrecv_=$numrecv_ "

  if {$pos_node == $pos_myCH} {
	#$ch_node == $my_CH_
	#$pos_node == $pos_myCH
	#$nodeID == [lindex $TDMAschedule_ $last_node]
	    # After an entire frame of data has been received, the cluster-head
	    # must perform data aggregation functions and transmit the aggregate
	    # signal to the base station.
#	    puts "CH $chID -------------> must now perform comp and xmit to BS."
	    set num_sigs [llength $TDMAschedule_]
	    set compute_energy [bf $opt(sig_size) $num_sigs]
#	    pp "\tcompute_energy = $compute_energy"
	    [$self getER] remove $compute_energy
	    set receivedFrom_ [lappend receivedFrom_ $chID]
	    set dataReceived_ $receivedFrom_
	    set receivedFrom_ ""
			if {[lsearch $TDMA1_ $nodeID] != -1} {
				set dataRecv1_ ""
			  }
			 if {[lsearch $TDMA2_ $nodeID] != -1} {
				set dataRecv2_ ""
			  }
			 if {[lsearch $TDMA3_ $nodeID] != -1} {
				set dataRecv3_ ""
			  }
			 if {[lsearch $TDMA4_ $nodeID] != -1} {
				set dataRecv4_ ""
			  }
			 if {[lsearch $TDMA5_ $nodeID] != -1} {
				set dataRecv5_ ""
			  }
			 if {[lsearch $TDMA6_ $nodeID] != -1} {
				set dataRecv6_ ""
			  }
			 if {[lsearch $TDMA7_ $nodeID] != -1} {
				set dataRecv7_ ""
			  }
			 if {[lsearch $TDMA8_ $nodeID] != -1} {
				set dataRecv8_ ""
			  }
			 if {[lsearch $TDMA9_ $nodeID] != -1} {
				set dataRecv9_ ""
			  }
			 if {[lsearch $TDMA10_ $nodeID] != -1} {
				set dataRecv10_ ""
			  }
			 if {[lsearch $TDMA11_ $nodeID] != -1} {
				set dataRecv11_ ""
			  }
			 if {[lsearch $TDMA12_ $nodeID] != -1} {
				set dataRecv12_ ""
			  }
	    $self SendDataToBS1
  }
    $self GoToSleep 
}

LEACH/TEZEM instproc recvBS_CH_INFO {msg} {
	global gnewsch1 TDMAdftbc_ allNextNode_ TDMA1_ TDMA2_ TDMA3_ TDMA4_ TDMA5_  TDMA6_  TDMA7_ TDMA8_ TDMA9_ TDMA10_ TDMA11_ TDMA12_ 
     	global opt ns_ node_ opt bs numrecv_
    $self instvar currentCH_ clusterNodes_  
    $self instvar TDMAschedule_ next_hop_ my_CH_ parent_hop_ hasNextHop_
    $self instvar now_ next_change_time_ dist_ code_ dist1_
    $self instvar beginningE_ frame_time_ end_frm_time_ xmitTime_
#  incr numrecv_

    set next_change_time_ [expr $now_ + $opt(ch_change)]
    set clusters [lindex [lindex [lindex $msg 0] 0] 0]
    set id [$self nodeID]
    set my_ch [lindex $clusters $id]
    set currentCH_ $my_ch
	set my_CH_  $my_ch
    set CHnodes ""
		set allNodeAlive_ ""
#		set allNextNode_ ""
		set clusters1 ""
	    	for {set i 0} {$i < [expr $opt(nnn_)-0]} {incr i} {
				lappend clusters1 [lindex $clusters $i]
		}
  if {$gnewsch1 ==""} {
			set next_hop_ ""  
			set parent_hop_ ""

 		#puts "Node:$id, myCH=$my_CH_   received from BS: clusters=[llength $clusters] ($clusters)"		
		    	for {set i 0} {$i < [expr $opt(nnn_)-0]} {incr i} {
				lappend clusters1 [lindex $clusters $i]
				if {[lindex $clusters $i] >= 0} {
			   		lappend allNodeAlive_ $i
				}
		    	}

	    	for {set i $opt(nnn_)} {$i < [expr $opt(nnn_) + $opt(nnn_)]} {incr i} {
			   		lappend allNextNode_ [lindex $clusters $i]
		    	}
			set TDMAdftbc_ ""
			set vv [expr 2* $opt(nnn_)]
			set vvv [expr 3* $opt(nnn_) + 10]
#			puts "-----------------------------------vv=$vv, vvv=$vvv --------opt(nnn_) =$opt(nnn_) ---------opt(nn)=$opt(nn)-"
		    	for {set i $vv} {$i < [expr $opt(nnn_) + $vvv]} {incr i} {
			   		lappend TDMAdftbc_ [lindex $clusters $i]
		    	}

				set TDMAdftbc_ [join $TDMAdftbc_]
 #Tach thanh 5 chuoi khac nhau
			set hhh 1
			set TDMA1_ ""
			set TDMA2_ ""
			set TDMA3_ ""
			set TDMA4_ ""
			set TDMA5_ ""
			set TDMA6_ ""
			set TDMA7_ ""
			set TDMA8_ ""
			set TDMA9_ ""
			set TDMA10_ ""
			set TDMA11_ ""
			set TDMA12_ ""
#puts "====TDMAdftbc_==$TDMAdftbc_"
			set i 0
		while {$i <= [llength $TDMAdftbc_]} {
			   		set nnn [lindex $TDMAdftbc_ $i]
					if {$hhh == 1} {
						lappend TDMA1_ $nnn
					}			
					if {$nnn == -9 && $hhh == 1} {
						set hhh 2
						incr i
						set nnn [lindex $TDMAdftbc_ $i]	
					}
					if {$hhh == 2} {
						lappend TDMA2_ $nnn
					}
					if {$nnn == -9 && $hhh == 2} {
						set hhh 3
						incr i
						set nnn [lindex $TDMAdftbc_ $i]	
					}
					if {$hhh == 3} {
						lappend TDMA3_ $nnn
					}
					if {$nnn == -9 && $hhh == 3} {
						set hhh 4
						incr i
						set nnn [lindex $TDMAdftbc_ $i]	
					}
					if {$hhh == 4} {
						lappend TDMA4_ $nnn
					}
					if {$nnn == -9 && $hhh == 4} {
						set hhh 5
						incr i
						set nnn [lindex $TDMAdftbc_ $i]	
					}
					if {$hhh == 5} {
						lappend TDMA5_ $nnn
					}		
					if {$nnn == -9 && $hhh == 5} {
						set hhh 6
						incr i
						set nnn [lindex $TDMAdftbc_ $i]	
					}

					if {$hhh == 6} {
						lappend TDMA6_ $nnn
					}		
					if {$nnn == -9 && $hhh == 6} {
						set hhh 7
						incr i
						set nnn [lindex $TDMAdftbc_ $i]	
					}
					if {$hhh == 7} {
						lappend TDMA7_ $nnn
					}		
					if {$nnn == -9 && $hhh == 7} {
						set hhh 8
						incr i
						set nnn [lindex $TDMAdftbc_ $i]	
					}
					if {$hhh == 8} {
						lappend TDMA8_ $nnn
					}		
					if {$nnn == -9 && $hhh == 8} {
						set hhh 9
						incr i
						set nnn [lindex $TDMAdftbc_ $i]	
					}
					if {$hhh == 9} {
						lappend TDMA9_ $nnn
					}		
					if {$nnn == -9 && $hhh == 9} {
						set hhh 10
						incr i
						set nnn [lindex $TDMAdftbc_ $i]	
					}
					if {$hhh == 10} {
						lappend TDMA10_ $nnn
					}		
					if {$nnn == -9 && $hhh == 10} {
						set hhh 11
						incr i
						set nnn [lindex $TDMAdftbc_ $i]	
					}
					if {$hhh == 11} {
						lappend TDMA11_ $nnn
					}		
					if {$nnn == -9 && $hhh == 11} {
						set hhh 12
						incr i
						set nnn [lindex $TDMAdftbc_ $i]	
					}
					if {$hhh == 12} {
						lappend TDMA12_ $nnn
					}		
					if {$nnn == -9 && $hhh == 12} {
						set hhh 13
						incr i
						set nnn [lindex $TDMAdftbc_ $i]	
					}

			incr i
		}
			set clusters $allNodeAlive_
			#set TDMA1_ [lreplace $TDMA1_ [lsearch $TDMA1_ -9] [lsearch $TDMA1_ -9]]
			#set TDMA2_ [lreplace $TDMA2_ [lsearch $TDMA2_ -9] [lsearch $TDMA2_ -9] ]	
			#set TDMA3_ [lreplace $TDMA3_ [lsearch $TDMA3_ -9] [lsearch $TDMA3_ -9] ]	
			#set TDMA4_ [lreplace $TDMA4_ [lsearch $TDMA4_ -9] [lsearch $TDMA4_ -9] ]	
			#set TDMA5_ [lreplace $TDMA5_ [lsearch $TDMA5_ -9] [lsearch $TDMA5_ -9] ]	
			set TDMAdftbc_ [lreplace $TDMAdftbc_ [lsearch $TDMAdftbc_ -9] [lsearch $TDMAdftbc_ -9] ]	
	set TDMAdftbc_ [join $TDMAdftbc_]
#	puts "allNodeAlive_= [llength $allNodeAlive_]($allNodeAlive_)"
#		puts "allNextNode_= [llength $allNextNode_]($allNextNode_)"
#		puts "TDMAdftbc_= [llength $TDMAdftbc_]($TDMAdftbc_)"
			puts "TDMA1_= [llength $TDMA1_]($TDMA1_)"
			puts "TDMA2_= [llength $TDMA2_]($TDMA2_)"
			puts "TDMA3_= [llength $TDMA3_]($TDMA3_)"
			puts "TDMA4_= [llength $TDMA4_]($TDMA4_)"
			puts "TDMA5_= [llength $TDMA5_]($TDMA5_)"
			puts "TDMA6_= [llength $TDMA6_]($TDMA6_)"
			puts "TDMA7_= [llength $TDMA7_]($TDMA7_)"
			puts "TDMA8_= [llength $TDMA8_]($TDMA8_)"
			puts "TDMA9_= [llength $TDMA9_]($TDMA9_)"
			puts "TDMA10_= [llength $TDMA10_]($TDMA10_)"
			puts "TDMA11_= [llength $TDMA11_]($TDMA11_)"
			puts "TDMA12_= [llength $TDMA12_]($TDMA12_)"

			#set TDMAschedule_ [join $TDMAdftbc_]
		   	set gnewsch1 [join $TDMAdftbc_]  

   } elseif {$gnewsch1 != ""} {
	set newsch1 [join $gnewsch1] 
 }
set clusters [join $gnewsch1]  
#puts "--------ID=$id, clusters= [llength $clusters]($clusters)"
#puts "--------ID=$id, clusters1= [llength $clusters1]($clusters1)"
   # Determine slot in TDMA schedule from BS information.

    set i 0
    set sch ""
    foreach element $clusters1 {
#	puts "ID: $id, CH=$my_ch, :element=$element, i=$i, sch=$sch "
      	if {$element == $my_ch} {lappend sch $i}
      	incr i
    }


    # Determine code for each cluster from BS information.
    foreach element $clusters {
      if {[lsearch $CHnodes $element] == -1} {
        set CHnodes [lappend CHnodes $element]
      }
    }
    $self setCode [expr [lsearch $CHnodes $my_ch] + 5]

    set outf [open $opt(dirname)/startup.energy a]
    puts $outf "[$ns_ now]\t$id\t[expr $beginningE_ - [[$self getER] query]]"
    close $outf

 if {[lsearch $TDMA1_ $id] != -1} {
		set TDMAschedule_ [join $TDMA1_]
}
 if {[lsearch $TDMA2_ $id] != -1} {
		set TDMAschedule_ [join $TDMA2_]
}
 if {[lsearch $TDMA3_ $id] != -1} {
		set TDMAschedule_ [join $TDMA3_]
}
 if {[lsearch $TDMA4_ $id] != -1} {
		set TDMAschedule_ [join $TDMA4_]
}
 if {[lsearch $TDMA5_ $id] != -1} {
		set TDMAschedule_ [join $TDMA5_]
}
 if {[lsearch $TDMA6_ $id] != -1} {
		set TDMAschedule_ [join $TDMA6_]
}
 if {[lsearch $TDMA7_ $id] != -1} {
		set TDMAschedule_ [join $TDMA7_]
}
 if {[lsearch $TDMA8_ $id] != -1} {
		set TDMAschedule_ [join $TDMA8_]
}
 if {[lsearch $TDMA9_ $id] != -1} {
		set TDMAschedule_ [join $TDMA9_]
}
 if {[lsearch $TDMA10_ $id] != -1} {
		set TDMAschedule_ [join $TDMA10_]
}

 if {[lsearch $TDMA11_ $id] != -1} {
		set TDMAschedule_ [join $TDMA11_]
}
 if {[lsearch $TDMA12_ $id] != -1} {
		set TDMAschedule_ [join $TDMA12_]
}

# 	set TDMAschedule_ [join $sch]
#	set TDMAschedule_ [join $gnewsch1]
#-----------------------------------------------------------------------------
#puts "------ID=$id, myCH=$my_ch ----------TDMAschedule_= [llength $TDMAschedule_]($TDMAschedule_)"
#puts "-----ID=$id-----------------------------------TDMAdftbc_= [llength $TDMAdftbc_]($TDMAdftbc_)"
#puts "-----ID=$id-----------------------------------gnewsch1= [llength $gnewsch1]($gnewsch1)"


#------------------------------------------------------------------------------
	
#	lappend TDMAschedule_ $my_ch
   	set clusterNodes_ $sch
    	set frame_time_ [expr [expr 4+ [llength $TDMAschedule_]] * $opt(ss_slot_time)]
	set my_CH_ $my_ch
	set next_hop_ $my_ch   
    if {$my_ch == $id} {
#   		puts "Node $id's CH is $my_ch, code is $code_ at time [$ns_ now]" 
		      # Node is a CH for this round.  Record TDMA schedule.
#		      puts "CH $id:[llength $sch]($sch) TDMAschedule is [llength $TDMAschedule_]($TDMAschedule_)"
#		      puts "----------------------------------------------***----------------------------------------------"
		      set hasNextHop_ 0
		      $self WakeUp 
		      $self setClusterHead
		        set dist_ $opt(max_dist)
			set dist1_ $opt(max_dist)
		      set outf [open $opt(dirname)/TDMAschedule.[expr round($now_)].txt a]
		      puts $outf "$my_ch\t CH $id: TDMAschedule is [llength $sch]($sch) "
		      close $outf
		      if {[llength $TDMAschedule_] == 1} {
			puts "Warning!  There are no nodes in this cluster ($id)!"
			$self SendMyDataToBSW
		      }
		    $self GoToSleep


    } elseif {$my_ch > -1} {

		      # Node is a cluster member for this round.  Schedule a data
		      # transmission to the cluster-head during TDMA slot.
		    	 set position [lsearch $TDMAschedule_ $id]      
		     	 set next_hop_ -1 
			set parent_hop_ -1

		#----Node ke tiep se truyen du lieu o day     
		      		set next_hop_ $my_ch   

#				set parent_hop_ [lindex $allNextNode_ $id]   
#				set next_hop_ $parent_hop_
    					#-----------nhom cac chuoi co chon---03-20-14-------------------
					#	if { $position <= 1} {
					#		set next_hop_ 100
					#	} else {
					  #     		set next_hop_ [lindex $TDMAschedule_ [expr $position + 1]]  
					#	}
					#--------------------------------------------------------------------------------    
				set dist_ [expr [nodeDist [$self node] $node_($next_hop_)] + 5]

#			        puts "Node $id's CH is $my_ch, code is $code_ at time [$ns_ now] ($id-->$next_hop_, dist=$dist_)" 				   
			      $self unsetClusterHead			  
							#set dist_ [expr $dist_ - 7]
							#if {$dist_ <= 0} {
							#	set dist_ 1	
							#}	
			      set ind [lsearch $TDMAschedule_ $id]
				#set ind [expr [lsearch $TDMAschedule_ $id] + [llength $TDMAschedule_]]
			      if {$ind < 0} {
				puts "ERROR!!!!  $id does not have a transmit time!"
				exit 0
			      }
			      set xmitTime_ [expr $opt(ss_slot_time) * $ind]
			      set end_frm_time_ [expr $frame_time_ - $xmitTime_]
			      set xmitat [expr [$ns_ now] + $xmitTime_]
			      if {[expr $xmitat + $end_frm_time_] < [expr $next_change_time_ - 10 * $opt(ss_slot_time)]} {
					$ns_ at $xmitat "$self sendData1"
#					puts "Scheduling: $id -->$next_hop_ has position=$position, next_hop_=$next_hop_ ,  dist=  $dist_"
			      }
			      $self GoToSleep 
    }


    # For TEZEM, clusters are rotated at the beginning of each round.
    if {$opt(rcapp) == "LEACH/TEZEM"} {
     		$ns_ at $next_change_time_ "$self advertiseInfo"
#     		$ns_ at $next_change_time_ "$self advertiseInfo"
	  	$ns_ at $next_change_time_ "deleteTdma"
    }

}

############################################################################
#
# Sending Functions
#
############################################################################

LEACH/TEZEM instproc sendData1 {} {

  global ns_ node_ opt bs DATA MAC_BROADCAST BYTES_ID numsend_


  $self instvar next_change_time_ frame_time_ end_frm_time_
  $self instvar currentCH_ dist_ code_ alive_ TDMAschedule_ dist1_ parent_hop_
 $self instvar next_hop_ hasNextHop_   my_ch
  set nodeID [$self nodeID]
  set msg [list [list $nodeID , [$ns_ now]]]
  # Use DS-SS to send data messages to avoid inter-cluster interference.
  set spreading_factor $opt(spreading)
 set dist [nodeToBSDist [$self node] $bs] 
  set datasize [expr $spreading_factor * [expr [expr $BYTES_ID * [llength $msg]] + $opt(sig_size)]]
	set k 30

	set datasize [expr 1024 + $k]


  set hasNextHop_ 1
  $self WakeUp 
incr numsend_
#	set dist_ [expr [nodeDist [$self node] $node_($next_hop_)] +0]
	set dist1_ [expr [nodeDist [$self node] $node_($next_hop_)] + 10]
#	set dist1_ [expr [nodeDist [$self node] $node_($currentCH_)] + 0]
#puts "$nodeID-->$currentCH_ sending data $msg packetsize=$datasize to $currentCH_ at [$ns_ now] dist_ = $dist_ ($nodeID-->$parent_hop_, $dist1_)"
#  puts "$nodeID-->$parent_hop_ sending data $msg packetsize=$datasize to $parent_hop_ at [$ns_ now] ($nodeID-->$parent_hop_, $dist_) numsend_=$numsend_"
#puts "$nodeID-->$next_hop_ sending data $msg packetsize=$datasize to $next_hop_ at [$ns_ now] ($nodeID-->$next_hop_, $dist1_) ns-tezem.tcl"
  set mac_dst $MAC_BROADCAST
#  set link_dst $currentCH_
  set link_dst $next_hop_
  $self send $mac_dst $link_dst $DATA $msg $datasize $dist1_ $code_

  # Must transmit data again during slot in next TDMA frame.
  set xmitat [expr [$ns_ now] + $frame_time_]
  if {$alive_ && [expr $xmitat + $end_frm_time_] < [expr $next_change_time_ - 10 * $opt(ss_slot_time)]} {
    $ns_ at $xmitat "$self sendData1"
  } 
  set sense_energy [expr $opt(Esense) * $opt(sig_size) * 8]
#  pp "Node $nodeID removing sensing energy = $sense_energy J."
  [$self getER] remove $sense_energy

  if {$currentCH_ != $nodeID} {
    $self GoToSleep 
  }

}

LEACH/TEZEM instproc send {mac_dst link_dst type msg
                                      data_size dist code} {
  global ns_ 
  $self instvar rng_ 

  #set random_delay [expr 0.005 + [$rng_ uniform 0 0.005]]
  #$ns_ at [expr [$ns_ now] + $random_delay] "$self send_now $mac_dst \
  #  $link_dst $type $msg $data_size $dist"
  $ns_ at [$ns_ now]  "$self send_now $mac_dst $link_dst $type $msg $data_size $dist $code"
}

LEACH/TEZEM instproc send_now {mac_dst link_dst type msg \
                                          data_size dist code} {
    [$self agent] set packetMsg_ $type
    [$self agent] set dst_addr_ $mac_dst
    [$self agent] sendmsg $data_size $msg $mac_dst $link_dst $dist $code
}

LEACH/TEZEM instproc SendDataToBS1 {} {

      global ns_  node_ opt bs MAC_BROADCAST DATA BYTES_ID  numsend_ allNextNode_  numrecv_

      $self instvar code_ rng_ now_   dist1_ parent_hop_

      # Data must be sent directly to the basestation.
      set nodeID [$self nodeID]
      set msg [list [list [list $nodeID , [$ns_ now]]]]
      # Use DS-SS to send data messages to avoid inter-cluster interference.


      set spreading_factor $opt(spreading)
  	set dist [nodeToBSDist [$self node] $bs] 
	incr  numsend_
 #incr numrecv_
    set numrecv_ [expr $numrecv_ -5]

      set datasize [expr $spreading_factor * [expr $BYTES_ID * [llength $msg] + $opt(sig_size)]]
		#set datasize [expr $datasize - 887]

	set k 0

	set datasize [expr 1024 - $k]
      set mac_dst $MAC_BROADCAST
      set link_dst $opt(bsID)
      set random_delay [expr [$ns_ now] + [$rng_ uniform 0 0.01]]
	#Add by DuyTan,  if the destination of node is diferent BS, get a new dis
		     #   set parent_hop_ [lindex $allNextNode_ $nodeID]   
			#puts "---------------------dist1_=$dist1_"
			 if {$parent_hop_==$opt(nn)} {
			 #   	puts "Node $nodeID-->BS sending data $msg to BS at time $random_delay datasize=$datasize, dist=$dist"
			  } else {
			#	set dist1_ [expr [nodeDist [$self node] $node_($parent_hop_)] + 0]
			#	set dist $dist1_
					#set dist 30
			#	puts "Node $nodeID-->$parent_hop_ as BS sending data $msg to BS at time $random_delay datasize=$datasize, dist=$dist"			
			  }

	#------------------------------------------------
 puts "Node $nodeID-->BS sending data $msg to BS at time $random_delay datasize=$datasize, dist=$dist  ns-tezem.tcl"
      $ns_ at $random_delay "$self send $mac_dst $link_dst $DATA $msg $datasize $dist $opt(bsCode)"
}

LEACH/TEZEM instproc SendMyDataToBSW {} {
      global ns_ opt
      $self instvar next_change_time_ alive_
      puts "Data being sent to the Base Station"
      $self SendDataToBS1
      puts "Data was sent to the base station"
      set xmitat [expr [$ns_ now] + $opt(frame_time)]
      if {$alive_ && [expr $xmitat + $opt(frame_time)] < \
                 [expr $next_change_time_ - $opt(frame_time)]} {
        $ns_ at $xmitat "$self SendMyDataToBSW"
      } 
}
