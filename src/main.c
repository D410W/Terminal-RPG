#include <stdio.h>

#define TERMINAL_IMPLEMENTATION
#include "terminal.h"

#include "scene.h"

int main(void) {
  goto_alternate_buffer();
  hide_cursor();
    
  if (!assure_read_cin())
    return -1;
  disable_autorepeat();
    
  ScreenBuffer front = alloc_screenbuffer();
  ScreenBuffer back = alloc_screenbuffer();
  
  draw_screenbuffer(front);
  draw_screenbuffer_diff(front, back);
  
  KeyEventBuffer kevbuf = {0};
  while (true) {
    populate_key_event_buffer(&kevbuf);
    
    while (kevbuf.count > 0) {
      KeyEvent kev = pop_key_event_buffer(&kevbuf);
      
      printf("key=%d mods=%d event=%s\n", kev.key, kev.mods - 1,
           kev.type == 1 ? "press" : kev.type == 2 ? "repeat" : "release");
      
      if (kev.key == 'q')
        goto break_whiles;
    }
  }
  
break_whiles:
  
  free_screenbuffer(front);
  free_screenbuffer(back);
  
  return 0;
}
