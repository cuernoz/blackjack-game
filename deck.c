/*
 * deck.c
 * Shoe (draw-pile) creation, shuffling, and dealing.
 *
 * Data structures used:
 *   - Linked list : the ordered draw pile (Card *top)
 *   - Vector      : flat Card* array (shoe.index) used during Fisher-Yates
 *                   shuffle before the list is rebuilt
 */

#include "blackjack.h"

/* ── Internal helpers ─────────────────────────────────────────────────────── */

/* Allocate and initialise a single Card node */
static Card *make_card(Rank r, Suit s)
{
    Card *c = (Card *)malloc(sizeof(Card));
    if (!c) { perror("malloc card"); exit(EXIT_FAILURE); }
    c->rank      = r;
    c->suit      = s;
    c->face_down = 0;
    c->next      = NULL;
    return c;
}

/* ── Public API ───────────────────────────────────────────────────────────── */

/*
 * shoe_create – build a shoe of num_decks standard 52-card decks.
 * The index vector is populated first, then the linked list is built
 * in order so shuffle() can randomise and rebuild the list.
 */
Shoe shoe_create(int num_decks)
{
    static const Rank ranks[] = {
        RANK_2, RANK_3, RANK_4, RANK_5, RANK_6, RANK_7,
        RANK_8, RANK_9, RANK_10, RANK_J, RANK_Q, RANK_K, RANK_A
    };
    static const Suit suits[] = {
        SUIT_CLUBS, SUIT_DIAMONDS, SUIT_HEARTS, SUIT_SPADES
    };

    Shoe shoe;
    int  total   = num_decks * 52;
    shoe.num_decks   = num_decks;
    shoe.total_cards = total;
    shoe.capacity    = total;
    shoe.top         = NULL;

    /* ── Vector allocation ── */
    shoe.index = (Card **)malloc(sizeof(Card *) * (size_t)total);
    if (!shoe.index) { perror("malloc shoe index"); exit(EXIT_FAILURE); }

    /* Populate vector with one card per slot */
    int idx = 0;
    for (int d = 0; d < num_decks; d++)
        for (int s = 0; s < 4; s++)
            for (int r = 0; r < 13; r++)
                shoe.index[idx++] = make_card(ranks[r], suits[s]);

    /* Shuffle and build linked list */
    shoe_shuffle(&shoe);
    return shoe;
}

/*
 * shoe_shuffle – Fisher-Yates shuffle on the index vector,
 * then rebuild the linked list from index[0]…index[n-1].
 */
void shoe_shuffle(Shoe *shoe)
{
    int n = shoe->total_cards;

    /* If cards are already in a list, flatten them back to the vector first */
    if (shoe->top != NULL) {
        Card *cur = shoe->top;
        for (int i = 0; i < n && cur; i++) {
            shoe->index[i] = cur;
            cur = cur->next;
        }
        shoe->top = NULL;
    }

    /* Fisher-Yates in-place shuffle of the vector */
    for (int i = n - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        Card *tmp       = shoe->index[i];
        shoe->index[i]  = shoe->index[j];
        shoe->index[j]  = tmp;
    }

    /* Rebuild linked list from shuffled vector */
    for (int i = 0; i < n - 1; i++)
        shoe->index[i]->next = shoe->index[i + 1];
    shoe->index[n - 1]->next = NULL;
    shoe->top = shoe->index[0];
}

/*
 * shoe_deal – pop the top card from the linked list and return it.
 * The card's next pointer is cleared before returning.
 */
Card *shoe_deal(Shoe *shoe)
{
    if (!shoe->top || shoe->total_cards == 0) {
        fprintf(stderr, "Error: shoe is empty!\n");
        exit(EXIT_FAILURE);
    }
    Card *c      = shoe->top;
    shoe->top    = c->next;
    c->next      = NULL;
    shoe->total_cards--;
    return c;
}

/*
 * shoe_needs_reshuffle – returns 1 when remaining cards fall below the
 * reshuffle threshold (60–75 card window supplied by the caller).
 */
int shoe_needs_reshuffle(const Shoe *shoe, int max_cards)
{
    return shoe->total_cards < max_cards;
}

/*
 * shoe_destroy – free all remaining Card nodes and the index vector.
 */
void shoe_destroy(Shoe *shoe)
{
    Card *cur = shoe->top;
    while (cur) {
        Card *next = cur->next;
        free(cur);
        cur = next;
    }
    free(shoe->index);
    shoe->index      = NULL;
    shoe->top        = NULL;
    shoe->total_cards = 0;
}
