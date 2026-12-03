#include <stdio.h>

#define TERMINAL_IMPLEMENTATION
#include "terminal.h"

int main(void) {
  // goto_alternate_buffer();
  // hide_cursor();
    
  if (!assure_read_cin())
    return -1;
  disable_autorepeat();
    
  // MemBuffer front = alloc_membuffer();
  // MemBuffer back = alloc_membuffer();
  
  // draw_membuffer(front);
  // draw_membuffer_diff(front, back);

  // while (true) {
  //   char c = read_char();
    
  //   if (c == 27) { // esc
  //     break;
  //   } else 
  //   if (c != '\0') {
  //     printf("You pressed: %hhu\n", c);
  //   }
  // }
  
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
  
  // free_membuffer(front);
  // free_membuffer(back);
  
  return 0;
}
