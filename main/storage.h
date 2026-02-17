#ifndef STORAGE_H
#define STORAGE_H

#include <stdbool.h>

void storage_init(void);
void storage_save_parameters(const char *device_id, const char *token_id,
                             const char *slave_id1, const char *slave_id2, 
                             const char *slave_id3);
bool storage_load_parameters(char *device_id, char *token_id,
                             char *slave_id1, char *slave_id2, 
                             char *slave_id3);
void storage_erase_parameters(void);
#define storage_erase_all storage_erase_parameters
void storage_save_wifi(const char *ssid, const char *pass);
bool storage_load_wifi(char *ssid, char *pass);

#endif
