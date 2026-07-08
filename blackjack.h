/*
 * blackjack.h
 * Main library header: enumerations, typedefs, structs, and function prototypes
 * for the Blackjack card game project.
 */

#ifndef BLACKJACK_H
#define BLACKJACK_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* ─── Constants ────────────────────────────────────────────────────────────── */
#define MAX_PLAYERS      4
#define MAX_HAND_CARDS  21       /* theoretical upper bound on cards in a hand */
#define MIN_BET          2
#define MAX_BET        500
#define BLACKJACK_VAL   21
#define DEALER_STAND    17

/* ─── Enumerations ──────────────────────────────────────────────────────────── */

/* Card suits */
typedef enum {
    SUIT_CLUBS    = 0,
    SUIT_DIAMONDS = 1,
    SUIT_HEARTS   = 2,
    SUIT_SPADES   = 3
} Suit;

/* Card ranks */
typedef enum {
    RANK_2  =  2,
    RANK_3  =  3,
    RANK_4  =  4,
    RANK_5  =  5,
    RANK_6  =  6,
    RANK_7  =  7,
    RANK_8  =  8,
    RANK_9  =  9,
    RANK_10 = 10,
    RANK_J  = 11,
    RANK_Q  = 12,
    RANK_K  = 13,
    RANK_A  = 14
} Rank;

/* Game outcome for a single player round */
typedef enum {
    OUTCOME_WIN        = 0,  /* player beats dealer               */
    OUTCOME_BLACKJACK  = 1,  /* player natural (1.5x payout)      */
    OUTCOME_LOSS       = 2,  /* player busts or dealer wins       */
    OUTCOME_PUSH       = 3,  /* stand-off, non-natural: dealer wins */
    OUTCOME_PUSH_BJ    = 4,  /* stand-off, both naturals: no loss */
    OUTCOME_PENDING    = 5   /* round not yet resolved            */
} Outcome;

/* Player action choices */
typedef enum {
    ACTION_HIT        = 0,
    ACTION_STAND      = 1,
    ACTION_DOUBLE_DOWN = 2
} Action;

/* ─── Card (linked-list node) ───────────────────────────────────────────────── */

/*
 * Each Card is a node in a singly-linked list used for the shoe (draw pile)
 * and for each hand.
 */
typedef struct CardNode {
    Rank            rank;       /* numeric rank (2-14)        */
    Suit            suit;       /* suit enum                  */
    int             face_down;  /* 1 = hidden (dealer hole)   */
    struct CardNode *next;      /* next card in list          */
} Card;

/* ─── Hand (linked list of cards) ──────────────────────────────────────────── */

typedef struct {
    Card *head;         /* first card in hand         */
    int   count;        /* number of cards            */
} Hand;

/* ─── Player ────────────────────────────────────────────────────────────────── */

typedef struct {
    char    name[32];   /* player display name        */
    int     balance;    /* current chip balance ($)   */
    int     bet;        /* current round bet ($)      */
    Hand    hand;       /* cards currently held       */
    Outcome outcome;    /* result of this round       */
    int     active;     /* 1 = still in game          */
    int     doubled;    /* 1 = player doubled down    */
} Player;

/* ─── Shoe (the draw pile — implemented as linked list + vector metadata) ───── */

/*
 * The shoe uses a linked list for the ordered draw pile and a dynamically
 * allocated vector (array) to track deck composition for reshuffling.
 */
typedef struct {
    Card  *top;             /* top of the draw-pile linked list   */
    int    total_cards;     /* current cards remaining            */
    int    num_decks;       /* number of decks in use             */
    int    capacity;        /* allocated size of the index vector */
    Card **index;           /* vector: flat pointer array of all cards */
} Shoe;

/* ─── Game state ────────────────────────────────────────────────────────────── */

typedef struct {
    Shoe    shoe;                       /* the draw pile              */
    Player  players[MAX_PLAYERS];       /* 1-4 human players          */
    int     num_players;                /* active player count        */
    Player  dealer;                     /* the dealer                 */
    int     round;                      /* current round number       */
} GameState;

/* ─── Function Prototypes ───────────────────────────────────────────────────── */

/* deck.c — deck/shoe management */
Shoe  shoe_create(int num_decks);
void  shoe_destroy(Shoe *shoe);
Card *shoe_deal(Shoe *shoe);
void  shoe_shuffle(Shoe *shoe);
int   shoe_needs_reshuffle(const Shoe *shoe, int max_cards);

/* hand.c — hand operations */
void  hand_init(Hand *hand);
void  hand_add_card(Hand *hand, Card *card);
void  hand_clear(Hand *hand);
int   hand_value(const Hand *hand);
int   hand_is_natural(const Hand *hand);
int   hand_is_bust(const Hand *hand);
void  hand_print(const Hand *hand, const char *owner, int reveal_hole);

/* player.c — player operations */
void  player_init(Player *p, const char *name, int balance);
void  player_reset_round(Player *p);
int   player_place_bet(Player *p);
void  player_resolve(Player *p, const Player *dealer);
void  player_print_result(const Player *p);

/* game.c — game flow */
void  game_init(GameState *g);
void  game_play_round(GameState *g);
void  game_deal_initial(GameState *g);
void  game_player_turns(GameState *g);
void  game_dealer_turn(GameState *g);
void  game_resolve_all(GameState *g);
void  game_print_table(const GameState *g, int reveal_dealer);

/* ui.c — input/output helpers */
int   ui_get_int(const char *prompt, int lo, int hi);
char  ui_get_char(const char *prompt, const char *valid);
void  ui_clear_screen(void);
void  ui_print_separator(void);
void  ui_print_card(const Card *card, int reveal);
const char *suit_str(Suit s);
const char *rank_str(Rank r);

#endif /* BLACKJACK_H */
