#ifndef SR_MENU_SCREENS_H
#define SR_MENU_SCREENS_H
#include <stdint.h>
#include "menu_draw.h"
void menu_auth_status(void);
void menu_connecting(void);
unsigned menu_back(void);
void menu_credits(void);
void menu_server_headings(void);
void menu_version(void);
void menu_mute_list(void);
void menu_mute_row(unsigned id, int row, float x, float y, float width, float height, unsigned flags);
void menu_server_row(int index, unsigned row, float x, float y, float width, float height, unsigned flags);
uint64_t menu_appearance(void);
uint64_t menu_bank(int player);
uint64_t menu_trade(int player);
void menu_car_sale(int player);
void menu_editor_legend(void);
void menu_network_stats(void);
void menu_player_card(int player, int team);
void menu_spectator(void);
void menu_waveform(int index);
float menu_multiline(const char *s, float x, float y, float size);
uint64_t menu_team_choices(int player);
void menu_world_actions(int player);
void menu_player_actions(int player);
void menu_shop(int player);
void menu_catalog(int player);
#endif
