#ifndef STATE_MANAGER_H
#define STATE_MANAGER_H

#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

#define MAX_STRING_LEN 64
#define MAX_ID_LEN 20

typedef struct {
    char device_id[MAX_ID_LEN];
    char token_id[MAX_ID_LEN];
    char slave_id1[MAX_ID_LEN];
    char slave_id2[MAX_ID_LEN];
    char slave_id3[MAX_ID_LEN];
    
    char v1[8], v2[8], v3[8], v4[8], v5[8], v6[8], v7[8], v8[8];
    char vs1[8], vs2[8], vs3[8], vs4[8], vs5[8], vs6[8], vs7[8], vs8[8];
    
    char v1s1[8], v1s2[8], v1s3[8], v1s4[8], v1s5[8], v1s6[8], v1s7[8], v1s8[8];
    char v2s1[8], v2s2[8], v2s3[8], v2s4[8], v2s5[8], v2s6[8], v2s7[8], v2s8[8];
    char v3s1[8], v3s2[8], v3s3[8], v3s4[8], v3s5[8], v3s6[8], v3s7[8], v3s8[8];
    
    char v1s11[8], v1s22[8], v1s33[8], v1s44[8], v1s55[8], v1s66[8], v1s77[8], v1s88[8];
    char v2s11[8], v2s22[8], v2s33[8], v2s44[8], v2s55[8], v2s66[8], v2s77[8], v2s88[8];
    char v3s11[8], v3s22[8], v3s33[8], v3s44[8], v3s55[8], v3s66[8], v3s77[8], v3s88[8];
    
    char vu1[8], vu2[8], vu3[8], vu4[8], vu5[8], vu6[8], vu7[8], vu8[8];
    char vack1[8], vack2[8], vack3[8], vack4[8], vack5[8], vack6[8], vack7[8], vack8[8];
    char state1[8], state2[8], state3[8], state4[8], state5[8], state6[8], state7[8], state8[8];
    
    char SID[8];
    char rec[256];
    char pending_cmd[512];
    
    int val;
    bool server_update_pending;
    bool wifi_connected;
    bool internet_ready;
    bool require_setup;
} system_state_t;

extern system_state_t g_state;
extern SemaphoreHandle_t g_state_mutex;
extern SemaphoreHandle_t g_cmd_mutex;

void state_manager_init(void);
void state_lock(void);
void state_unlock(void);
bool state_try_lock(TickType_t timeout);

#endif
