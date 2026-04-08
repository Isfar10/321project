#include <pthread.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#define max_process 64
#define max_children 64
#define MAX_LINE 256

typedef struct pcb {
    int pid;
    int ppid;
    states state;
    int status;
    int children[max_children];
    int child_counter;

    pthread_cond_t child_exit_cond;
} pcb;

typedef enum {
    running_state = 0,
    waiting_state = 1,
    zombie_state  = 2
} states;



typedef struct {
    pcb *table[max_process];
    int active_count;
    int next_pid;
    pthread_mutex_t lock;
} Process_manager;

static Process_manager pm;



const char *get_state_name(states state) {
    switch (state) {
        case running_state: return "RUNNING";
        case waiting_state: return "BLOCKED";
        case zombie_state:  return "ZOMBIE";
        default:            return "UNKNOWN";
    }
}

pcb *make_process(int pid, int ppid) {
    pcb *p = (pcb *)calloc(1, sizeof(pcb));
    if (p == NULL) {
        return NULL;
    }

    p->pid = pid;
    p->ppid = ppid;
    p->state = running_state;
    p->status = 0;
    p->child_counter = 0;

    if (pthread_cond_init(&p->child_exit_cond, NULL) != 0) {
        free(p);
        return NULL;
    }

    return p;
}

void free_process(pcb *p) {
    if (p == NULL) {
        return;
    }

    pthread_cond_destroy(&p->child_exit_cond);
    free(p);
}

pcb *find_process(int pid) {
    for (int i = 0; i < max_process; i++) {
        if (pm.table[i] != NULL && pm.table[i]->pid == pid) {
            return pm.table[i];
        }
    }
    return NULL;
}

int find_index(int pid) {
    for (int i = 0; i < max_process; i++) {
        if (pm.table[i] != NULL && pm.table[i]->pid == pid) {
            return i;
        }
    }
    return -1;
}

bool add_process(pcb *p) {
    if (p == NULL || pm.active_count >= max_process) {
        return false;
    }

    for (int i = 0; i < max_process; i++) {
        if (pm.table[i] == NULL) {
            pm.table[i] = p;
            pm.active_count++;
            return true;
        }
    }

    return false;
}

pcb *remove_process(int pid) {
    int n = find_index(pid);
    if (n == -1) {
        return NULL;
    }

    pcb *removed = pm.table[n];
    pm.table[n] = NULL;
    pm.active_count--;

    return removed;
}

