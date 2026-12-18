#ifndef SR_CLIENT_BOOTSTRAP_H
#define SR_CLIENT_BOOTSTRAP_H
#include <stdint.h>
int64_t client_reset_record_count(void);
int64_t client_visit_profile(void);
void client_loading_screen(const char *message);
void client_reset_preview(void);
void client_bootstrap(void);
#endif
