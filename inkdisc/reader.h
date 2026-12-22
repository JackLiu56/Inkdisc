#ifndef INK_READER_H
#define INK_READER_H

#include "app.h"
#include "text.h"

const char *duration_name(unsigned seconds);
#ifdef INK_TEST
void load_language(void);
void load_timeout(void);
#endif
void persist(void);
int cmp_entry(const void *a, const void *b);
#ifdef INK_TEST
void shelf(void);
#endif
int start_reader(const char *home);
#ifdef INK_TEST
void locate(Pos offset);
void reflow(Pos offset);
void open_book(const char *path, const char *name);
#endif
int reader_indexing(void);
Pos reader_page(void);
Pos reader_ready_pages(void);
int reader_jump(Pos page);
void turn(int dirn);
void toggle_menu(void);
void tap(int x, int y);
void header(const char *left);
void paint(void);
void tick(int elapsed);
void finish(void);
#ifdef INK_TEST
extern Entry *items;
extern void (*shelf_fixture)(void);
extern int total, first, limited;
extern char dir[CAP], bookid[64], title[256];
extern Byte *book;
extern Pos length, *pages, used, room, current, target;
extern int failed, dirty, delay_save, scale;
extern const int sizes[5];
#endif
extern enum View settings_origin;
#ifdef INK_TEST
extern const unsigned delays[6];
extern int timeout_saved;
extern int saved;
extern int lang_saved;
#endif

#endif
