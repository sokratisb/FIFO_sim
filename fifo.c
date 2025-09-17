#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define NO_REQ 0
#define NQ_REQ 1
#define DQ_REQ 2
#define BOTH   3
#define MAX_CC 100
#define MAX_PRIORITIES 3
#define MAX_ENTRIES 16

struct list_node{
    unsigned int ID;
    struct list_node *next;
}typedef NODE;

NODE *LIST_HEAD;
unsigned int TID_count;
unsigned int clock_cycle;

unsigned int empty[MAX_PRIORITIES];
unsigned int head[MAX_PRIORITIES];
unsigned int tail[MAX_PRIORITIES];
unsigned int NextPtr[MAX_ENTRIES];

void    remove_from_list(NODE *prev, NODE *curr){
    NODE *p = curr;
    if(prev==NULL)
        LIST_HEAD = curr->next;
    else
        prev->next = curr->next;

    TID_count--;
    
    free(p);
}

void    count_TIDs(void){
    int i;
    unsigned int count=0;
    NODE *p=LIST_HEAD;

    while( p!=NULL ){
        count++;
        p = p->next;
    }
    printf("[Real] TID count = %d\n", count);
}

int     pick_available_transferID(void){
    int i, M;
    int transfer_ID;
    NODE *curr = LIST_HEAD;
    NODE *prev = NULL;
    
    if( TID_count>0 ){
        M = rand() % TID_count;
        for(i=0; i<M; i++){
            prev = curr;
            curr = curr->next;
        }
        transfer_ID = curr->ID;
        remove_from_list(prev, curr);
        return transfer_ID;
    }
    else{
        return -1;
    }
}

void    return_TID_to_available_list(unsigned int ID){
    NODE *curr = LIST_HEAD;
    NODE *prev = NULL;
    NODE *new = malloc(sizeof(NODE));
    
    new->ID = ID;
    while ( curr!=NULL ){
        if( ID < curr->ID )
            break;
        prev = curr;
        curr = curr->next;
    }
    if( prev==NULL ){
        new->next = LIST_HEAD;
        LIST_HEAD = new;
    }
    else{
        new->next = curr;
        prev->next = new;
    }
    TID_count++;
}

void    enqueue(unsigned int data, unsigned int priority){
    if( empty[priority] ){
        head[priority] = data;
        empty[priority] = 0;
    }
    else
        NextPtr[ tail[priority] ] = data;

    tail[priority] = data;
}

unsigned int    dequeue(unsigned int priority){
    unsigned int head_next = NextPtr[ head[priority] ];
    unsigned int tmp;

    if( head[priority]==tail[priority] && !empty[priority] ){
        empty[priority] = 1;
        return head[priority];
    }
    else if( empty[priority] )
        printf("cc(%d):Error! Dequeue on empty, priority: %d\n", clock_cycle-1, priority);
    else{
        tmp = head[priority];
        head[priority] = head_next;
        return tmp;
    }
}

void    print_FIFO_values(int dq_priority){
    int i;
    FILE *fp = fopen("output.txt", "a");

    fprintf(fp, "_______________________________\n");
    fprintf(fp, "CC(%d):\n", clock_cycle);
    for(i=0; i<MAX_PRIORITIES; i++){
        fprintf(fp, "\t________________________\n");
        fprintf(fp, "\t| %d | H: %d\t| T: %d\t|\n", empty[i], head[i], tail[i]);
    }
    for(i=0; i<MAX_PRIORITIES; i++){
        if( i == dq_priority )
            fprintf(fp, "\t\t\t\t\t\t\t{rd_data = %d}\n\n", head[i]);
    }
    fclose(fp);
}

void    init_list(void){
    int i;
    LIST_HEAD   = malloc(sizeof(NODE));
    LIST_HEAD->ID = 0;
    LIST_HEAD->next = NULL;
    TID_count   = MAX_ENTRIES;

    NODE *prev = LIST_HEAD;
    NODE *new;

    for(i=1; i<MAX_ENTRIES; i++){
        new = malloc(sizeof(NODE));
        new->ID = i;
        new->next = NULL;
        prev->next = new;
        prev = new;
    }
}

void    init(void){
    int i;
    
    init_list();
    clock_cycle = 0;

    for(i=0; i<MAX_PRIORITIES; i++){
        head[i]  = 0;
        tail[i]  = 0;
        empty[i] = 1;
    }
    for(i=0; i<MAX_ENTRIES; i++)
        NextPtr[i] = 0;
    print_FIFO_values(0);
}

int     main(void){
    int i;
    unsigned int request = NO_REQ;
    int transfer_ID;
    unsigned int dq_priority = 0; 
    unsigned int nq_priority;
    unsigned int all_queues_empty;
    unsigned int enq_deq_print_flag;
    time_t t;
    FILE *fp = fopen("operations.txt", "w");

    init();
    srand((unsigned) time(&t));

    while( clock_cycle<MAX_CC ){
        clock_cycle++;

        switch( request ){
            case NO_REQ:{
                printf("CC(%d):\tNO-OP\n", clock_cycle-1);
                fprintf(fp, "CC(%d):\tNO-OP\n", clock_cycle-1);
                break;
            }
            case NQ_REQ:{
                nq_priority = rand()%MAX_PRIORITIES;
                transfer_ID = pick_available_transferID();
                if( transfer_ID>=0 ){
                    enqueue(transfer_ID, nq_priority );
                    fprintf(fp, "CC(%d):\tENQUEUE\t\t\t-> {DATA = %d,\tNQ_PRIOR = %d}\n", clock_cycle-1, transfer_ID, nq_priority);
                }
                else{
                    fprintf(fp, "CC(%d):\tNO-OP\t(enqueue failed)\n", clock_cycle-1);
                }
                break;
            }
            case DQ_REQ:{
                if( !all_queues_empty ){
                    transfer_ID = dequeue( dq_priority );
                    return_TID_to_available_list(transfer_ID);
                    fprintf(fp, "CC(%d):\tDEQUEUE\t\t\t-> {DQ_PRIOR = %d}\n", clock_cycle-1, dq_priority);
                }
                else{
                    fprintf(fp, "CC(%d):\tNO-OP\t(dequeue failed)\n", clock_cycle-1);
                }
                break;
            }
            case BOTH:{
                enq_deq_print_flag = 0;
                if( !all_queues_empty ){
                    transfer_ID = dequeue( dq_priority );
                    return_TID_to_available_list(transfer_ID);
                    enq_deq_print_flag+=1;
                }
                transfer_ID = pick_available_transferID();
                if( transfer_ID>0 ){
                    nq_priority = rand()%MAX_PRIORITIES;
                    enqueue(transfer_ID, nq_priority );
                    enq_deq_print_flag+=2;
                }
                if( enq_deq_print_flag==1 )
                    fprintf(fp, "CC(%d):\tDEQUEUE\t\t\t-> {DQ_PRIOR = %d}\n", clock_cycle-1, dq_priority);
                else if( enq_deq_print_flag==2 )
                    fprintf(fp, "CC(%d):\tENQUEUE\t\t\t-> {DATA = %d,\tNQ_PRIOR = %d}\n", clock_cycle-1, transfer_ID, nq_priority);
                else if( enq_deq_print_flag==3 )
                    fprintf(fp, "CC(%d):\tENQUEUE-DEQUEUE\t-> {DATA = %d,\tNQ_PRIOR = %d,\tDQ_PRIOR = %d}\n", clock_cycle-1, transfer_ID, nq_priority, dq_priority);
                else
                    fprintf(fp, "CC(%d):\tNO-OP\t(enq-dq failed)\n", clock_cycle-1);

                break;
            }
            default:
                printf("Error! Wrong request number : %d\n", request);
        }
        request = (rand() % 3)+1;
        all_queues_empty = empty[0];

        for(i=1; i<MAX_PRIORITIES;i++)
            all_queues_empty = all_queues_empty & empty[i]; 

        if( (all_queues_empty==0) && ((request==DQ_REQ) || (request==BOTH)) ){
            do{
                dq_priority = rand() % MAX_PRIORITIES;
            }while( empty[dq_priority] );
        }
        print_FIFO_values(dq_priority);
    }

    fclose(fp);
    return 0;
}