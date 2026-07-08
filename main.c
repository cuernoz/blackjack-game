/*
 * main.c
 * Program entry point.
 * Initialises the game state and drives the main round loop.
 *
 * Compile:  make
 * Run:      ./blackjack
 */

#include "blackjack.h"

int main(void)
{
    GameState g;

    /* Set up shoe, players, and welcome screen */
    game_init(&g);

    /* ── Main game loop ──────────────────────────────────────────────────── */
    for (;;) {
        /* Check whether any players remain active */
        int active_count = 0;
        for (int i = 0; i < g.num_players; i++)
            if (g.players[i].active) active_count++;

        if (active_count == 0) {
            printf("\n  All players are out of chips. Game over!\n");
            break;
        }

        /* Play one full round */
        game_play_round(&g);

        /* After each round, ask whether to continue */
        ui_clear_screen();
        printf("\n  Play another round? (Y/N): ");
        char ch = ui_get_char("", "YN");
        if (ch == 'N') break;
    }

    /* ── Final standings ─────────────────────────────────────────────────── */
    ui_print_separator();
    printf("  FINAL STANDINGS\n");
    ui_print_separator();
    for (int i = 0; i < g.num_players; i++) {
        printf("  %-12s : $%d\n",
               g.players[i].name, g.players[i].balance);
    }
    ui_print_separator();
    printf("  Thanks for playing Blackjack!\n\n");

    /* ── Cleanup ─────────────────────────────────────────────────────────── */
    shoe_destroy(&g.shoe);
    return EXIT_SUCCESS;
}
