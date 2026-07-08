/*
 * player.c
 * Player lifecycle: initialisation, betting, outcome resolution,
 * and result display.
 */

#include "blackjack.h"

/* ── Initialise a new player ──────────────────────────────────────────────── */
void player_init(Player *p, const char *name, int balance)
{
    strncpy(p->name, name, sizeof(p->name) - 1);
    p->name[sizeof(p->name) - 1] = '\0';
    p->balance = balance;
    p->bet     = 0;
    p->outcome = OUTCOME_PENDING;
    p->active  = 1;
    p->doubled = 0;
    hand_init(&p->hand);
}

/*
 * player_reset_round – clear hand and round-specific state between rounds.
 */
void player_reset_round(Player *p)
{
    hand_clear(&p->hand);
    p->bet     = 0;
    p->outcome = OUTCOME_PENDING;
    p->doubled = 0;
}

/*
 * player_place_bet – prompt a player to wager between MIN_BET and
 * the lesser of MAX_BET and their current balance.
 * Returns the bet amount.
 */
int player_place_bet(Player *p)
{
    int hi = (p->balance < MAX_BET) ? p->balance : MAX_BET;
    printf("  %s (balance: $%d) — bet [$%d–$%d]: ",
           p->name, p->balance, MIN_BET, hi);
    fflush(stdout);
    p->bet = ui_get_int("", MIN_BET, hi);
    return p->bet;
}

/*
 * player_resolve – compare this player's hand to the dealer's and set outcome.
 * Handles naturals, busts, double-down, and standard wins/losses.
 */
void player_resolve(Player *p, const Player *dealer)
{
    int pval     = hand_value(&p->hand);
    int dval     = hand_value(&dealer->hand);
    int p_bj     = hand_is_natural(&p->hand);
    int d_bj     = hand_is_natural(&dealer->hand);
    int p_bust   = pval > BLACKJACK_VAL;
    int d_bust   = dval > BLACKJACK_VAL;

    if (p_bust) {
        /* Player busted — always loses */
        p->outcome  = OUTCOME_LOSS;
        p->balance -= p->bet;
    } else if (p_bj && d_bj) {
        /* Both naturals — stand-off: no money lost */
        p->outcome  = OUTCOME_PUSH_BJ;
    } else if (p_bj) {
        /* Player natural, dealer does not — 1.5× payout */
        p->outcome  = OUTCOME_BLACKJACK;
        p->balance += (int)(p->bet * 1.5);
    } else if (d_bj) {
        /* Dealer natural, player does not — player loses */
        p->outcome  = OUTCOME_LOSS;
        p->balance -= p->bet;
    } else if (d_bust) {
        /* Dealer busted, player did not */
        p->outcome  = OUTCOME_WIN;
        p->balance += p->bet;
    } else if (pval > dval) {
        /* Player closer to 21 */
        p->outcome  = OUTCOME_WIN;
        p->balance += p->bet;
    } else if (pval == dval) {
        /* Tie, non-natural: dealer wins per rules */
        p->outcome  = OUTCOME_PUSH;
        p->balance -= p->bet;
    } else {
        /* Dealer wins */
        p->outcome  = OUTCOME_LOSS;
        p->balance -= p->bet;
    }
}

/*
 * player_print_result – display round outcome and updated balance.
 */
void player_print_result(const Player *p)
{
    const char *msg;
    switch (p->outcome) {
        case OUTCOME_BLACKJACK: msg = "BLACKJACK! +$"; break;
        case OUTCOME_WIN:       msg = "WIN  +$";        break;
        case OUTCOME_LOSS:      msg = "LOSS -$";        break;
        case OUTCOME_PUSH:      msg = "PUSH (tie, dealer wins) -$"; break;
        case OUTCOME_PUSH_BJ:   msg = "PUSH (both BJ, no loss) $0"; break;
        default:                msg = "PENDING";        break;
    }

    int amount = (p->outcome == OUTCOME_BLACKJACK) ? (int)(p->bet * 1.5) : p->bet;

    if (p->outcome == OUTCOME_PUSH_BJ)
        printf("  %-10s : %s  |  Balance: $%d\n", p->name, msg, p->balance);
    else
        printf("  %-10s : %s%d  |  Balance: $%d\n",
               p->name, msg, amount, p->balance);
}
