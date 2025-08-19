/*
Rylee Glover
*/
/*
 * The program simulates a Token Ring LAN by forking off a process
 * for each LAN node, that communicate via shared memory, instead
 * of network cables. To keep the implementation simple, it jiggles
 * out bytes instead of bits.
 *
 * It keeps a count of packets sent and received for each node.
 */
 #include <stdio.h>
 #include <signal.h>
 #include <sys/time.h>
 #include <sys/ipc.h>
 #include <sys/shm.h>
 #include <sys/sem.h>
 #include <stdlib.h>
 #include <unistd.h>
 #include <errno.h>
 #include <pthread.h>
 #include <string.h>
 
 #include "tokenRing.h"
 
 /*
  * This function is the body of a child process emulating a node.
  */
 void *token_node(void *arg) 
 // void token_node(control, num) struct TokenRingData *control;
 // int num;
 {
	 int rcv_state = TOKEN_FLAG, not_done = 1, sending = 0, len;
	 unsigned char byte;
	 int received = 0;
	 
	 struct ThreadArgs *args = (struct ThreadArgs *)arg;
	 struct TokenRingData *control = args->control;
	 int num = args->num;
 
	 /*
	  * If this is node #0, start the ball rolling by creating the
	  * token.
	  */
	 // TO DO
	 if (num == 0){
		 printf("Node 0 initializing the token\n");
		 send_byte(control, num, '1');
	 }
 
	 /*
	  * Loop around processing data, until done.
	  */
	 // TO DO
	 while (not_done){
 
		 //printf("Node %d\n", num);
		 byte = rcv_byte(control, num);
 
		 // Check to see if terminate loop
		 WAIT_SEM(control, CRIT);
		 if (control->shared_ptr->node[num].terminate) {
 
			//  printf("Trying to terminate\n");
			 
			 int numNodes = 6;
			 int r = 0, s = 0;
 
			 while(numNodes >= 0){
				 r += control->shared_ptr->node[numNodes].received;
				 s += control->shared_ptr->node[numNodes].sent;
				 numNodes--;
			 }
 
			 numNodes = 6;
 
			 // printf("Node %d: Terminating, signaling TO_SEND\n", num);
 
			 SIGNAL_SEM(control, TO_SEND(num));
 
			 SIGNAL_SEM(control, CRIT);
 
			 if(s == r){
				 // printf("Yes\n");
				 while(numNodes >= 0){
					 SIGNAL_SEM(control, FILLED(numNodes)); 
					 SIGNAL_SEM(control, EMPTY(numNodes));  
					 numNodes--;
				 }
				 break;
			 }
		 } else {
			 SIGNAL_SEM(control, CRIT);
		 }
		 
		 /*
		 * Handle the byte, based upon current state.
		 */
		 switch (rcv_state) {
			 case TOKEN_FLAG:
				 //printf("Node %d in TOKEN_FLAG state, received byte: %d\n", num, byte);
	 
				 if (byte == '1') {
					 //printf("Node %d has the token\n", num);
					 
					 if (control->shared_ptr->node[num].to_send.length > 0 && !sending) {
						 // printf("Node %d starts sending a packet, to %d\n", num, control->shared_ptr->node[num].to_send.to);
						 sending = 1;
						 control->shared_ptr->node[num].to_send.token_flag = '0';
						 
					 } else {
						 //printf("Node %d passing token forward\n", num);
						 send_byte(control, num, '1');
 
						 WAIT_SEM(control, CRIT);
						 control->shared_ptr->node[num].to_send.length = 0;
						 SIGNAL_SEM(control, CRIT);
					 }
				 } else {
					 //printf("Node %d transitioning to TO state\n", num);
					 if(!sending) {
						 rcv_state = TO;
						 send_byte(control, num, byte);
					 }
				 }
				 // Send packet
				 if(sending){
					 // printf("send pack\n");
					 send_pkt(control, num);
 
					 if(control->snd_state == DONE){
						 // printf("done send pack\n");
						 send_pkt(control, num);
						 sending = 0;
					 }
				 } 
				 break;
	 
			 case TO:
				 // printf("Node %d in TO state, received byte: %d\n", num, byte);
	 
				 if (byte == num) {
					 // Byte is for this node
					 // printf("Node %d received their packet\n", num);
					 received = 1;
				 } 
 
				 send_byte(control, num, byte);
				 rcv_state = FROM;
				 break;
	 
			 case FROM:
				 // printf("Node %d in FROM state, received byte: %d\n", num, byte);
				 send_byte(control, num, byte);
				 rcv_state = LEN;
				 break;
	 
			 case LEN:
				 // printf("Node %d in LEN state, received byte: %d\n", num, byte);
				 len = byte;
				 send_byte(control, num, byte);
				 rcv_state = DATA;
				 break;
	 
			 case DATA:
				 // printf("len of %d: %d\n", num, len);
				 send_byte(control, num, byte);
 
				 // Check to see done receiving
				 
				 if (len-- == 0) {
					 WAIT_SEM(control, CRIT);
 
					 // if recieved, then increment the count
					 if (received) {
						 // printf("Node %d: completed packet\n", num);
						 control->shared_ptr->node[num].received++;
						 received = 0;
					 }
					 SIGNAL_SEM(control, CRIT);
					 rcv_state = TOKEN_FLAG;
				 }
				 break;
		 };
	 }
	 pthread_exit(NULL);
	 // printf("After loop in token node\n");
 }
 
 /*
  * This function sends a data packet followed by the token, one byte each
  * time it is called.
  */
 // TO DO
 void send_pkt(struct TokenRingData *control, int num) {
	 //printf("do %d: sndpos=%d, sndlen=%d, state=%d\n", num, sndpos[num], sndlen[num], control->snd_state);
 
	 static int sndpos, sndlen;
 
	 switch (control->snd_state) {
		 case TOKEN_FLAG:
			 send_byte(control, num, control->shared_ptr->node[num].to_send.token_flag);
			 control->snd_state = TO;
			 //printf("Sent to TO\n");
			 break;
 
		 case TO:
			 send_byte(control, num, control->shared_ptr->node[num].to_send.to);
			 control->snd_state = FROM;
			 //printf("Sent to FROM\n");
			 break;
 
		 case FROM:
			 send_byte(control, num, control->shared_ptr->node[num].to_send.from);
			 control->snd_state = LEN;
			 //printf("Sent to LEN\n");
			 break;
 
		 case LEN:
			 send_byte(control, num, control->shared_ptr->node[num].to_send.length);
			 control->snd_state = DATA;
			 sndlen = control->shared_ptr->node[num].to_send.length;
			 sndpos = 0;
 
			 //printf("Sent to DATA\n");
			 break;
 
		 case DATA:
			 if (sndpos < sndlen) {
				 // printf("send p byte\n");
				 send_byte(control, num, control->shared_ptr->node[num].to_send.data[sndpos]);
				 sndpos++;
				 //printf("Node %d DATA state: sndpos=%d, sndlen=%d\n", num, sndpos[num], sndlen[num]);
			 } else {
				 // printf("done p byte\n");
				 control->snd_state = DONE;
			 }
			 
			 break;
 
		 case DONE:
			 send_byte(control, num, '1'); // Send the token
 
			 // Update the sent counter
			 WAIT_SEM(control, CRIT);
			 control->shared_ptr->node[num].sent++;
 
			 // Clear packet
			 control->shared_ptr->node[num].to_send.length = 0; 
			 // memset(&control->shared_ptr->node[num].to_send, 0, sizeof(struct data_pkt));
		 
			 // printf("Node %d: Clearing to_send buffer and signaling TO_SEND\n", num);
 
			 sndpos = 0; 
			 sndlen = 0;
		 
			 SIGNAL_SEM(control, TO_SEND(num));
			 SIGNAL_SEM(control, CRIT);
		 
			 
			 control->snd_state = TOKEN_FLAG;
 
			 break;
	 }
 }
 
 /*
  * Send a byte to the next node on the ring.
  */
 // TO DO
 void
	 send_byte(control, num, byte) struct TokenRingData *control;
 int num;
 unsigned byte;
 {
	 // Get next node
	 int next_node = (num + 1) % N_NODES;
 
	 WAIT_SEM(control, EMPTY(next_node));
	 control->shared_ptr->node[next_node].data_xfer = byte;
	 // printf("Node %d sent byte: %c to Node %d\n", num, byte, next_node); 
	 SIGNAL_SEM(control, FILLED(next_node));
 
 }
 
 /*
  * Receive a byte for this node.
  */
 // TO DO
 unsigned char
 rcv_byte(control, num)
 struct TokenRingData *control;
 int num;
 {
	 unsigned char byte;
 
	 WAIT_SEM(control, FILLED(num));
	 byte = control->shared_ptr->node[num].data_xfer;
	 // printf("Node %d received byte %d\n", num, byte);
	 SIGNAL_SEM(control, EMPTY(num));
	 
	 return byte;
 }
 