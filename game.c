/*
 * game.c
 * High-level game flow: initialisation, round orchestration,
 * initial deal, player turns, dealer turn, and resolution.
 */

#include "blackjack.h"

/* ── Forward declarations for internal helpers ────────────────────────────── */
static void collect_all_hands(GameState *g);

/* ─────────────────────────────────────────────────────────────────────────── */

/*
 * game_init – welcome the user, configure the shoe, and create players.
 */
void game_init(GameState *g)
{
    ui_clear_screen();
    printf("╔══════════════════════════════════════════╗\n");
    printf("║          BLACKJACK  (Console)            ║\n");
    printf("╚══════════════════════════════════════════╝\n\n");

    srand((unsigned int)time(NULL));

    /* Number of decks (1–8) */
    printf("How many decks? (1-8): ");
    int num_decks = ui_get_int("", 1, 8);

    /* Number of players (1–4) */
    printf("How many players? (1-4): ");
    g->num_players = ui_get_int("", 1, MAX_PLAYERS);

    /* Initialise dealer */
    player_init(&g->dealer, "Dealer", 0);

    /* Initialise each human player */
    char name_buf[32];
    for (int i = 0; i < g->num_players; i++) {
        printf("Player %d name: ", i + 1);
        if (!fgets(name_buf, sizeof(name_buf), stdin))
            snprintf(name_buf, sizeof(name_buf), "Player%d", i + 1);
        /* Strip trailing newline */
        name_buf[strcspn(name_buf, "\n")] = '\0';
        if (name_buf[0] == '\0')
            snprintf(name_buf, sizeof(name_buf), "Player%d", i + 1);

        printf("Starting balance for %s ($100-$10000): ", name_buf);
        int bal = ui_get_int("", 100, 10000);
        player_init(&g->players[i], name_buf, bal);
    }

    /* Build shoe */
    g->shoe  = shoe_create(num_decks);
    g->round = 0;

    printf("\nShoe created: %d deck(s), %d cards.\n", num_decks, g->shoe.total_cards);
    printf("Press ENTER to begin...");
    /* Flush any residual newline before waiting */
    int flush;
    while ((flush = getchar()) != '\n' && flush != EOF);
    getchar();
}

/* ─────────────────────────────────────────────────────────────────────────── */

/*
 * game_print_table – display the current table state.
 * reveal_dealer controls whether the hole card is shown.
 */
void game_print_table(const GameState *g, int reveal_dealer)
{
    ui_print_separator();
    printf("  Round %d  |  Shoe: %d cards remaining\n",
           g->round, g->shoe.total_cards);
    ui_print_separator();
    hand_print(&g->dealer.hand, "Dealer", reveal_dealer);
    ui_print_separator();
    for (int i = 0; i < g->num_players; i++) {
        const Player *p = &g->players[i];
        if (!p->active) continue;
        char label[48];
        snprintf(label, sizeof(label), "%s($%d)", p->name, p->bet);
        hand_print(&p->hand, label, 1 /* player cards always face-up */);
    }
    ui_print_separator();
}

/* ─────────────────────────────────────────────────────────────────────────── */

/*
 * game_deal_initial – collect bets then deal two cards to each participant.
 * Dealer receives one face-up and one face-down (hole) card.
 */
void game_deal_initial(GameState *g)
{
    printf("\n── Place bets ─────────────────────────────\n");
    for (int i = 0; i < g->num_players; i++) {
        Player *p = &g->players[i];
        if (!p->active) continue;
        player_place_bet(p);
    }

    /* Deal: two passes around the table (standard procedure) */
    for (int pass = 0; pass < 2; pass++) {
        for (int i = 0; i < g->num_players; i++) {
            Player *p = &g->players[i];
            if (!p->active) continue;
            Card *c = shoe_deal(&g->shoe);
            c->face_down = 0;            /* all player cards face-up */
            hand_add_card(&p->hand, c);
        }
        /* Dealer card: second card (pass==1) is the hole card */
        Card *dc = shoe_deal(&g->shoe);
        dc->face_down = (pass == 1) ? 1 : 0;
        hand_add_card(&g->dealer.hand, dc);
    }
}

/* ─────────────────────────────────────────────────────────────────────────── */

/*
 * game_player_turns – each active player hits, stands, or doubles down.
 */
void game_player_turns(GameState *g)
{
    for (int i = 0; i < g->num_players; i++) {
        Player *p = &g->players[i];
        if (!p->active) continue;

        /* Skip a player who has a natural */
        if (hand_is_natural(&p->hand)) {
            printf("\n  %s has BLACKJACK!\n", p->name);
            continue;
        }

        int player_done = 0;
        while (!player_done) {
            ui_clear_screen();
            game_print_table(g, 0 /* hide hole card */);
            printf("\n  %s — Hand value: %d\n", p->name, hand_value(&p->hand));

            /* Build action menu based on hand state */
            int can_double = (!p->doubled &&
                              p->hand.count == 2 &&
                              (p->balance >= p->bet) &&
                              (hand_value(&p->hand) >= 9 &&
                               hand_value(&p->hand) <= 11));

            if (can_double)
                printf("  (H)it  (S)tand  (D)ouble down\n  > ");
            else
                printf("  (H)it  (S)tand\n  > ");

            char valid[4] = "HS";
            if (can_double) { valid[2] = 'D'; valid[3] = '\0'; }
            char ch = ui_get_char("", valid);

            if (ch == 'H') {
                /* Hit */
                Card *c = shoe_deal(&g->shoe);
                c->face_down = 0;
                hand_add_card(&p->hand, c);
                if (hand_is_bust(&p->hand)) {
                    printf("  %s BUSTS! (%d)\n", p->name, hand_value(&p->hand));
                    player_done = 1;
                }
            } else if (ch == 'S') {
                /* Stand */
                player_done = 1;
            } else if (ch == 'D') {
                /* Double down: double bet, take exactly one more card, then stand */
                p->bet    *= 2;
                p->doubled = 1;
                Card *c = shoe_deal(&g->shoe);
                c->face_down = 0;
                hand_add_card(&p->hand, c);
                printf("  %s DOUBLES DOWN — drew %s%s — hand: %d\n",
                       p->name,
                       rank_str(c->rank), suit_str(c->suit),
                       hand_value(&p->hand));
                player_done = 1;
            }
        }
    }
}

/* ─────────────────────────────────────────────────────────────────────────── */

/*
 * game_dealer_turn – reveal hole card then draw until hand >= DEALER_STAND.
 * Dealer must treat Aces as 11 unless it would bust (handled in hand_value).
 */
void game_dealer_turn(GameState *g)
{
    /* Reveal hole card */
    Card *cur = g->dealer.hand.head;
    while (cur) {
        cur->face_down = 0;
        cur = cur->next;
    }

    ui_clear_screen();
    game_print_table(g, 1 /* reveal */);
    printf("\n  Dealer reveals hole card.\n");

    /* Dealer draws until 17+ */
    while (hand_value(&g->dealer.hand) < DEALER_STAND) {
        Card *c = shoe_deal(&g->shoe);
        c->face_down = 0;
        hand_add_card(&g->dealer.hand, c);
        printf("  Dealer draws %s%s — total: %d\n",
               rank_str(c->rank), suit_str(c->suit),
               hand_value(&g->dealer.hand));
    }

    if (hand_is_bust(&g->dealer.hand))
        printf("  Dealer BUSTS! (%d)\n", hand_value(&g->dealer.hand));
    else
        printf("  Dealer stands at %d.\n", hand_value(&g->dealer.hand));
}

/* ─────────────────────────────────────────────────────────────────────────── */

/*
 * game_resolve_all – resolve each player's outcome and print results.
 */
void game_resolve_all(GameState *g)
{
    ui_print_separator();
    printf("  RESULTS — Round %d\n", g->round);
    ui_print_separator();
    for (int i = 0; i < g->num_players; i++) {
        Player *p = &g->players[i];
        if (!p->active) continue;
        player_resolve(p, &g->dealer);
        player_print_result(p);

        /* Mark player inactive if bankrupt */
        if (p->balance <= 0) {
            printf("  %s is out of chips and leaves the table.\n", p->name);
            p->active = 0;
        }
    }
    ui_print_separator();
}

/* ─────────────────────────────────────────────────────────────────────────── */

/*
 * collect_all_hands – free all hand nodes after a round is finished
 * so memory is reclaimed before the next deal.
 */
static void collect_all_hands(GameState *g)
{
    hand_clear(&g->dealer.hand);
    hand_init(&g->dealer.hand);
    for (int i = 0; i < g->num_players; i++) {
        player_reset_round(&g->players[i]);
    }
}

/* ─────────────────────────────────────────────────────────────────────────── */

/*
 * game_play_round – orchestrate one complete round and handle reshuffling.
 * Returns 1 if the game should continue, 0 if all players are out.
 */
void game_play_round(GameState *g)
{
    g->round++;

    /* ── Reshuffle check (60-card threshold window) ── */
    int threshold = 60 + rand() % 16;   /* 60–75 card cut window */
    if (shoe_needs_reshuffle(&g->shoe, threshold)) {
        printf("\n  *** Reshuffling the shoe... ***\n");
        /* Rebuild the shoe from scratch with the same deck count */
        shoe_destroy(&g->shoe);
        g->shoe = shoe_create(g->shoe.num_decks);
        printf("  Shoe reset to %d cards.\n\n", g->shoe.total_cards);
    }

    /* ── Deal ── */
    ui_clear_screen();
    game_deal_initial(g);

    /* ── Player turns ── */
    game_player_turns(g);

    /* ── Dealer turn (only if at least one non-bust player remains) ── */
    int any_live = 0;
    for (int i = 0; i < g->num_players; i++) {
        if (g->players[i].active && !hand_is_bust(&g->players[i].hand))
            any_live = 1;
    }
    if (any_live)
        game_dealer_turn(g);

    /* ── Resolve ── */
    game_resolve_all(g);

    /* ── Clean up hands for next round ── */
    collect_all_hands(g);

    printf("\n  Press ENTER to continue...");
    { int fc; while ((fc = getchar()) != '\n' && fc != EOF); }
}
