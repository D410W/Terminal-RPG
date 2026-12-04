#ifndef TERMINAL_H
#define TERMINAL_H

#include <stdint.h>

typedef struct {
  uint8_t r;
  uint8_t g;
  uint8_t b;
} Color;

typedef struct {
  Color foreground;
  Color background;
  char c;
} Cell;

typedef struct {
  uint16_t width;
  uint16_t height;
  Cell* cells;
} ScreenBuffer;

typedef struct {
  char key;
  uint8_t mods;
  uint8_t type;
} KeyEvent;

#define KEV_CAPACITY 32

typedef struct {
  KeyEvent events[KEV_CAPACITY];
  size_t start;
  size_t count;
} KeyEventBuffer;

void save_cursor_pos(void);
void load_cursor_pos(void);

void move_cursor_home(void);
void move_cursor_xy(size_t x, size_t y);
void move_cursor_up(size_t n);
void move_cursor_down(size_t n);
void move_cursor_right(size_t n);
void move_cursor_left(size_t n);

void hide_cursor(void);
void show_cursor(void);
void disable_autorepeat(void);
void enable_autorepeat(void);

void clear_cursor_to_end_screen();
void clear_start_screen_to_cursor(void);
void clear_screen(void);
void clear_scrollback_buffer(void);
void clear_cursor_to_end_of_line(void);
void clear_start_of_line_to_cursor(void);
void clear_line(void);

void assure_clean_exit(void);
bool assure_read_cin(void);

void goto_alternate_buffer(void);
void goto_main_buffer(void);

void reset_formatting(void);

void set_foreground_color_rgb(uint8_t r, uint8_t g, uint8_t b);
void set_background_color_rgb(uint8_t r, uint8_t g, uint8_t b);
void set_foreground_color(Color col);
void set_background_color(Color col);

bool color_eq(Color a, Color b);
bool cell_eq(Cell a, Cell b);

void term_cleanup(void);

void handle_fatal_signal(int sig);
void install_signal_handlers(void);

void enable_kitty_protocol(void);
void disable_kitty_protocol(void);
char read_char(void);
bool get_terminal_dims(uint16_t* width, uint16_t* height, uint16_t* pixel_width, uint16_t* pixel_height);

bool populate_key_event_buffer(KeyEventBuffer* kevbuf);
bool push_key_event_buffer(KeyEventBuffer* kevbuf, KeyEvent kev);
KeyEvent pop_key_event_buffer(KeyEventBuffer* kevbuf);

ScreenBuffer alloc_screen_buffer(void);
ScreenBuffer alloc_screen_buffer_wh(uint16_t width, uint16_t height);
void free_screen_buffer(ScreenBuffer buf);

bool set_cell(ScreenBuffer buf, uint16_t x, uint16_t y, Cell cell);
Cell get_cell(ScreenBuffer buf, uint16_t x, uint16_t y);

bool copy_screen_buffer(const ScreenBuffer first, ScreenBuffer* second);
bool swap_screen_buffer(ScreenBuffer* first, ScreenBuffer* second);

void draw_screen_buffer(ScreenBuffer curr);
void draw_screen_buffer_diff(ScreenBuffer old, ScreenBuffer curr);

#ifdef TERMINAL_IMPLEMENTATION

#include <signal.h>
#include <termios.h>
#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <string.h>

#define ESC "\x1b"
// #define ESC "\c33"

static struct termios g_orig_termios;
static bool g_has_termios = false;
static bool g_atexit_registered = false;
static bool g_cin_buff_disabled = false;

void move_cursor_home(void) {
  printf(ESC "[H");
}
void move_cursor_xy(size_t x, size_t y) {
  printf(ESC "[%zu;%zuH", y, x);
}

void move_cursor_up(size_t n) {
  printf(ESC "[%zuA", n);
}
void move_cursor_down(size_t n) {
  printf(ESC "[%zuB", n);
}
void move_cursor_right(size_t n) {
  printf(ESC "[%zuC", n);
}
void move_cursor_left(size_t n) {
  printf(ESC "[%zuD", n);
}

void save_cursor_pos(void) {
  printf(ESC "7");
}
void load_cursor_pos(void) {
  printf(ESC "8");
}

void hide_cursor(void) {
  printf(ESC "[?25l");
}
void show_cursor(void) {
  printf(ESC "[?25h");
}
void disable_autorepeat(void) {
  printf(ESC "[?8l");
}
void enable_autorepeat(void) {
  printf(ESC "[?8h");
}

void clear_cursor_to_end_screen() {
  printf(ESC "[J"); //  or \x1b[0J
}
void clear_start_screen_to_cursor(void) {
  printf(ESC "[1J");
}
void clear_screen(void) {
  printf(ESC "[2J");
}
void clear_scrollback_buffer(void) {
  printf(ESC "[3J");
}
void clear_cursor_to_end_of_line(void) {
  printf(ESC "[K"); // or \x1b[0K
}
void clear_start_of_line_to_cursor(void) {
  printf(ESC "[1K");
}
void clear_line(void) {
  printf(ESC "[2K");
}

void assure_clean_exit(void) {
  if (!g_has_termios && isatty(fileno(stdin))) {
    if (tcgetattr(fileno(stdin), &g_orig_termios) == 0) {
      g_has_termios = true;
    }
  }

  if (!g_atexit_registered) {
    if (atexit(term_cleanup) == 0) {
      g_atexit_registered = 1;
    }
  }
  install_signal_handlers();
}

bool assure_read_cin(void) {
  if (g_cin_buff_disabled)
    return true;
    
  assure_clean_exit();
  setvbuf(stdin, NULL, _IONBF, 0);
    
  struct termios term;
  if (tcgetattr(STDIN_FILENO, &term) == -1) return false;
  term.c_lflag &= ~(ICANON | ECHO);
  term.c_cc[VMIN] = 0;
  term.c_cc[VTIME] = 0;
  if (tcsetattr(STDIN_FILENO, TCSANOW, &term) == -1) return false;
  
  g_cin_buff_disabled = true;
  
  enable_kitty_protocol(); // TODO check if terminal supports it
  fflush(stdout);
  
  return true;
}

void goto_alternate_buffer(void) {
  assure_clean_exit();
  
  printf(ESC "[?1049h");
  fflush(stdout);
}
void goto_main_buffer(void) {
  printf(ESC "[?1049l");
  fflush(stdout);
}

void reset_formatting(void) {
  printf(ESC "[0m");
}

void set_foreground_color_rgb(uint8_t r, uint8_t g, uint8_t b) {
  printf(ESC "[38;2;%hhu;%hhu;%hhum", r, g, b);
}
void set_background_color_rgb(uint8_t r, uint8_t g, uint8_t b) {
  printf(ESC "[48;2;%hhu;%hhu;%hhum", r, g, b);
}
void set_foreground_color(Color col) {
  set_foreground_color_rgb(col.r, col.g, col.b);
}
void set_background_color(Color col) {
  set_background_color_rgb(col.r, col.g, col.b);
}

void term_cleanup(void) {
  reset_formatting();
  show_cursor();
  enable_autorepeat();
  disable_kitty_protocol();
  goto_main_buffer();
  
  if (g_has_termios) {
      tcsetattr(fileno(stdin), TCSAFLUSH, &g_orig_termios);
  }
}

void handle_fatal_signal(int sig) {
    term_cleanup();
    signal(sig, SIG_DFL);
    raise(sig);
}

void install_signal_handlers(void) {
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = handle_fatal_signal;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;

    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);
    sigaction(SIGQUIT, &sa, NULL);
    sigaction(SIGTSTP, &sa, NULL);
}

void enable_kitty_protocol(void) {
  fputs(ESC "[>11u", stdout);
}
void disable_kitty_protocol(void) {
  fputs(ESC "[<u", stdout);
}

char read_char(void) {
  assure_read_cin();

  char c;
  
  if (read(STDIN_FILENO, &c, 1) == 1) {
    return c;
  }
  
  return '\0';
}

bool get_terminal_dims(uint16_t* width, uint16_t* height, uint16_t* pixel_width, uint16_t* pixel_height) {
  struct winsize ws;

  if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == -1) {
    perror("ioctl");
    return false;
  }
  
  if (width != NULL) {
    *width = ws.ws_col;
  }
  if (height != NULL) {
    *height = ws.ws_row;
  }
  if (pixel_width != NULL) {
    *pixel_width = ws.ws_xpixel;
  }
  if (pixel_height != NULL) {
    *pixel_height = ws.ws_ypixel;
  }

  return true;
}

bool populate_key_event_buffer(KeyEventBuffer* kevbuf) {
  static char buf[64];
  const size_t buf_cap = sizeof(buf);
  size_t buf_start = 0;
  static ssize_t buf_len = 0;
  
  while (true) { // read key event codes
    ssize_t read_res = read(0, buf + buf_len, buf_cap - 1 - buf_len);

    if (read_res < 0)
      break; // cin read error
    if (read_res > 0)
      buf_len += read_res;
    else if (buf_len == 0 || read_res == 0)
      break; // no codes left to read
    
    buf[buf_len] = '\0';
    
    while (true) { // format key events that were read
      int key = 0, mods = 1, type = 1;
      int bytes_read = 0;
      if (buf[buf_start] == '\0') {
        break;
      }
      else if (sscanf(buf + buf_start, "\x1b[%d;%d:%du%n", &key, &mods, &type, &bytes_read) >= 3 && bytes_read > 0) {}
      else if (sscanf(buf + buf_start, "\x1b[%d;%du%n", &key, &mods, &bytes_read) >= 2 && bytes_read > 0) {}
      else if (sscanf(buf + buf_start, "\x1b[%du%n", &key, &bytes_read) >= 1 && bytes_read > 0) {}
      else {
        // find 'u' at the end, to detect incomplete code
        char* find_end = buf + buf_start + 1;
        while (*find_end != '\x1b' && *find_end != '\0' && (*find_end == '[' || *find_end < 0x40 || *find_end > 0x7e))
          ++find_end;
        
        if (*find_end == '\0') // code is incomplete
          break;
          
        if (*find_end == '\x1b')
          --find_end;
        
        // failed pattern matching. means unknown code
        
        // printf("key event code pattern not matched!!\n");
        // if (buf[buf_start] == '\x1b') {
        //   printf("buffer = ESC%s\n", buf + buf_start + 1);
        // } else {
        //   printf("buffer = %s\n", buf + buf_start);
        // }
        
        size_t length = find_end - (buf + buf_start) + 1;
        buf_start += length;
        continue;
      }
      
      if (!push_key_event_buffer(kevbuf, (KeyEvent){key, mods, type})) // kevbuf full
        goto kevbuf_full;
      
      buf_start += bytes_read;
    }
    
    // copy [buf_start, end) to the start
    memmove(buf, buf + buf_start, buf_len - buf_start);
    buf_len -= buf_start;
    buf_start = 0;
  }

  return true;
  
kevbuf_full:
  memmove(buf, buf + buf_start, buf_len - buf_start);
  buf_len -= buf_start;
  return false;
}
bool push_key_event_buffer(KeyEventBuffer* kevbuf, KeyEvent kev) {
  if (kevbuf == NULL)
    return false;
  if (kevbuf->count >= KEV_CAPACITY)
    return false;
  
  size_t new_elem_pos = (kevbuf->start + kevbuf->count) % KEV_CAPACITY;
  
  kevbuf->events[new_elem_pos] = kev;
  kevbuf->count += 1;
  
  return true;
}
KeyEvent pop_key_event_buffer(KeyEventBuffer* kevbuf) {
  if (kevbuf == NULL)
    return (KeyEvent){0};
  if (kevbuf->count == 0)
    return (KeyEvent){0};
    
  KeyEvent kev = kevbuf->events[kevbuf->start];
  
  kevbuf->count -= 1;
  kevbuf->start = (kevbuf->start + 1) % KEV_CAPACITY;
  
  return kev;
}

bool color_eq(Color a, Color b) {
  return a.r == b.r &&
         a.g == b.g &&
         a.b == b.b;
}

bool cell_eq(Cell a, Cell b) {
  return a.c == b.c &&
         color_eq(a.foreground, b.foreground) &&
         color_eq(a.background, b.background);
}

ScreenBuffer alloc_screen_buffer(void) {
  ScreenBuffer buf = {0};
  
  get_terminal_dims(&buf.width, &buf.height, NULL, NULL);
  
  size_t count = (size_t)buf.width * (size_t)buf.height;
  if (count == 0) {
    return buf;
  }
  
  buf.cells = calloc(count, sizeof(Cell));
  
  if (buf.cells == NULL) {
    buf.width = 0;
    buf.height = 0;
  }
  
  return buf;
}
ScreenBuffer alloc_screen_buffer_wh(uint16_t width, uint16_t height) {
  ScreenBuffer buf = {
    width, height, NULL
  };
  
  size_t count = (size_t)buf.width * (size_t)buf.height;
  if (count == 0) {
    return buf;
  }
  
  buf.cells = calloc(count, sizeof(Cell));
  
  if (buf.cells == NULL) {
    buf.width = 0;
    buf.height = 0;
  }
  
  return buf;
}
void free_screen_buffer(ScreenBuffer buf) {
  if (buf.cells != NULL) {
    free(buf.cells);
  }
}

bool set_cell(ScreenBuffer buf, uint16_t x, uint16_t y, Cell cell) {
  if (x >= buf.width || y >= buf.height) return false;
  
  buf.cells[y * buf.width + x] = cell;
  
  return true;
}
Cell get_cell(ScreenBuffer buf, uint16_t x, uint16_t y) {
  if (x >= buf.width || y >= buf.height)
    return (Cell){0};
  
  return buf.cells[y * buf.width + x];
}
bool copy_screen_buffer(const ScreenBuffer first, ScreenBuffer* second) {
  if (first.width != second->width || first.height != second->height)
    return false;
    
  size_t count = (size_t)first.width * (size_t)first.height;
  memcpy(second->cells, first.cells, count * sizeof(Cell));

  return true;
}
bool swap_screen_buffer(ScreenBuffer* first, ScreenBuffer* second) {
  if (first->cells == NULL || second->cells == NULL)
    return false;
  
  ScreenBuffer temp = *first;
  *first = *second;
  *second = temp;
  
  return true;
}

void draw_screen_buffer(ScreenBuffer curr) {
  if (curr.cells == NULL)
    return;
  if (curr.width == 0 || curr.height == 0)
    return;
  
  Color curr_foreground_color = curr.cells[0].foreground;
  Color curr_background_color = curr.cells[0].background;
  
  set_foreground_color(curr_foreground_color);
  set_background_color(curr_background_color);
  
  size_t last_x = 1;
  size_t last_y = 1;
  
  move_cursor_home();
  
  for (size_t i = 1; i <= curr.height; ++i) {
    for (size_t j = 1; j <= curr.width; ++j) {
      size_t idx = (j-1) + (i-1) * curr.width;
      Cell curr_cell = curr.cells[idx];
      
      if (curr_cell.c == '\0') continue;
      
      if (i != last_y || j != last_x) {
        move_cursor_xy(j, i);
        last_x = j;
        last_y = i;
      }
      
      if (!color_eq(curr_foreground_color, curr_cell.foreground)) {
        set_foreground_color(curr_cell.foreground);
        curr_foreground_color = curr_cell.foreground;
      }
      if (!color_eq(curr_background_color, curr_cell.background)) {
        set_background_color(curr_cell.background);
        curr_background_color = curr_cell.background;
      }
      
      printf("%c", curr_cell.c);
      
      last_x += 1;
      if (last_x > curr.width) {
        last_x = 1;
        last_y += 1;
      }
    }
  }
  
  reset_formatting();
  fflush(stdout);
}

void draw_screen_buffer_diff(ScreenBuffer old, ScreenBuffer curr) {
  if (curr.cells == NULL) return;
  if (old.cells == NULL) {
    draw_screen_buffer(curr);
    return;
  }
  if (old.width != curr.width || old.height != curr.height) {
    draw_screen_buffer(curr);
    return;
  }
  if (curr.width == 0 || curr.height == 0)
    return;
  
  Color curr_foreground_color = curr.cells[0].foreground;
  Color curr_background_color = curr.cells[0].background;
  
  set_foreground_color(curr_foreground_color);
  set_background_color(curr_background_color);
  
  size_t last_x = 1;
  size_t last_y = 1;
  
  move_cursor_home();
  
  for (size_t i = 1; i <= curr.height; ++i) {
    for (size_t j = 1; j <= curr.width; ++j) {
      size_t idx = (j-1) + (i-1) * curr.width;
      
      Cell curr_cell = curr.cells[idx];
      Cell old_cell = old.cells[idx]; // need to assure it exists, since i want
                                      // to handle terminal changing dims
      if (cell_eq(old_cell, curr_cell))
        continue;
      
      if (i != last_y || j != last_x) {
        move_cursor_xy(j, i);
        last_x = j;
        last_y = i;
      }
      
      if (!color_eq(curr_foreground_color, curr_cell.foreground)) {
        set_foreground_color(curr_cell.foreground);
        curr_foreground_color = curr_cell.foreground;
      }
      if (!color_eq(curr_background_color, curr_cell.background)) {
        set_background_color(curr_cell.background);
        curr_background_color = curr_cell.background;
      }
        
      printf("%c", curr_cell.c);
      
      last_x += 1;
      if (last_x > curr.width) {
        last_x = 1;
        last_y += 1;
      }
    }
  }
  
  reset_formatting();
  fflush(stdout);
}

#undef ESC

#endif // TERMINAL_IMPLEMENTATION

#endif // TERMINAL_H
