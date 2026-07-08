/*
 * ui.c
 * Terminal I/O helpers: safe integer/character input, card printing,
 * suit/rank string conversion, and screen formatting.
 */

#include "blackjack.h"

/* ── String helpers ───────────────────────────────────────────────────────── */

/* Return a short display string for a suit */
const char *suit_str(Suit s)
{
    switch (s) {
        case SUIT_CLUBS:    return "C";
        case SUIT_DIAMONDS: return "D";
        case SUIT_HEARTS:   return "H";
        case SUIT_SPADES:   return "S";
        default:            return "?";
    }
}

/* Return a display string for a rank */
const char *rank_str(Rank r)
{
    switch (r) {
        case RANK_2:  return  "2";
        case RANK_3:  return  "3";
        case RANK_4:  return  "4";
        case RANK_5:  return  "5";
        case RANK_6:  return  "6";
        case RANK_7:  return  "7";
        case RANK_8:  return  "8";
        case RANK_9:  return  "9";
        case RANK_10: return "10";
        case RANK_J:  return  "J";
        case RANK_Q:  return  "Q";
        case RANK_K:  return  "K";
        case RANK_A:  return  "A";
        default:      return  "?";
    }
}

/* ── Card display ─────────────────────────────────────────────────────────── */

/*
 * ui_print_card – render a card as [RS] e.g. [AD], [10H], or [??] if hidden.
 */
void ui_print_card(const Card *card, int reveal)
{
    if (!reveal)
        printf("[??]");
    else
        printf("[%s%s]", rank_str(card->rank), suit_str(card->suit));
}

/* ── Screen formatting ────────────────────────────────────────────────────── */

void ui_clear_screen(void)
{
    /* ANSI escape: works on Linux/macOS terminals */
    printf("\033[2J\033[H");
    fflush(stdout);
}

void ui_print_separator(void)
{
    printf("────────────────────────────────────────────────────────\n");
}

/* ── Safe integer input ───────────────────────────────────────────────────── */

/*
 * ui_get_int – prompt the user and return an integer in [lo, hi].
 * Loops until valid input is received.
 */
int ui_get_int(const char *prompt, int lo, int hi)
{
    int  val;
    char buf[64];

    for (;;) {
        if (prompt && *prompt) printf("%s", prompt);
        if (!fgets(buf, sizeof(buf), stdin)) {
            /* EOF / pipe closed — treat as minimum */
            return lo;
        }
        if (sscanf(buf, "%d", &val) == 1 && val >= lo && val <= hi)
            return val;
        printf("  Please enter a number between %d and %d: ", lo, hi);
    }
}

/* ── Safe character input ─────────────────────────────────────────────────── */

/*
 * ui_get_char – prompt the user and return the first character if it
 * appears in the null-terminated 'valid' string (case-insensitive).
 */
char ui_get_char(const char *prompt, const char *valid)
{
    char buf[64];
    for (;;) {
        printf("%s", prompt);
        if (!fgets(buf, sizeof(buf), stdin)) return valid[0];
        char c = buf[0];
        /* Case fold to upper */
        if (c >= 'a' && c <= 'z') c = (char)(c - 32);
        if (strchr(valid, c)) return c;
        printf("  Invalid choice. Options: %s\n  > ", valid);
    }
}
