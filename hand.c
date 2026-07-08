/*
 * hand.c
 * Hand management: adding cards (linked list), computing hand values,
 * detecting naturals / busts, and printing.
 *
 * A Hand is a singly-linked list of Card nodes.
 */

#include "blackjack.h"

/* ── Initialise an empty hand ─────────────────────────────────────────────── */
void hand_init(Hand *hand)
{
    hand->head  = NULL;
    hand->count = 0;
}

/*
 * hand_add_card – append a dealt card to the tail of the hand's linked list.
 */
void hand_add_card(Hand *hand, Card *card)
{
    card->next = NULL;
    if (!hand->head) {
        hand->head = card;
    } else {
        /* Walk to tail */
        Card *cur = hand->head;
        while (cur->next) cur = cur->next;
        cur->next = card;
    }
    hand->count++;
}

/*
 * hand_clear – free all card nodes in the hand and reset it.
 * Called after each round to reclaim memory.
 */
void hand_clear(Hand *hand)
{
    Card *cur = hand->head;
    while (cur) {
        Card *next = cur->next;
        free(cur);
        cur = next;
    }
    hand->head  = NULL;
    hand->count = 0;
}

/*
 * hand_value – compute the best legal value of a hand.
 * Aces count as 11 unless that would bust the hand, per dealer rules.
 * Face-down cards are included in the calculation (internal use).
 */
int hand_value(const Hand *hand)
{
    int total = 0;
    int aces  = 0;

    Card *cur = hand->head;
    while (cur) {
        Rank r = cur->rank;
        if (r >= RANK_2 && r <= RANK_10) {
            total += (int)r;          /* numeric value */
        } else if (r == RANK_J || r == RANK_Q || r == RANK_K) {
            total += 10;              /* face cards = 10 */
        } else {                      /* Ace */
            aces++;
            total += 11;              /* start optimistically */
        }
        cur = cur->next;
    }

    /* Reduce Aces from 11 to 1 as needed to avoid bust */
    while (total > BLACKJACK_VAL && aces > 0) {
        total -= 10;
        aces--;
    }
    return total;
}

/*
 * hand_is_natural – returns 1 if this is a two-card 21 (blackjack).
 */
int hand_is_natural(const Hand *hand)
{
    return (hand->count == 2 && hand_value(hand) == BLACKJACK_VAL);
}

/*
 * hand_is_bust – returns 1 if hand value exceeds 21.
 */
int hand_is_bust(const Hand *hand)
{
    return hand_value(hand) > BLACKJACK_VAL;
}

/*
 * hand_print – display all cards in the hand.
 * If reveal_hole is 0 the first face-down card is shown as "[ ?? ]".
 */
void hand_print(const Hand *hand, const char *owner, int reveal_hole)
{
    printf("  %-10s: ", owner);
    Card *cur = hand->head;
    while (cur) {
        ui_print_card(cur, reveal_hole || !cur->face_down);
        printf(" ");
        cur = cur->next;
    }
    /* Show value only when all cards are visible */
    if (reveal_hole) {
        printf("  [%d]", hand_value(hand));
    }
    printf("\n");
}
