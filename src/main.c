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
  
  ScreenBuffer front = alloc_screen_buffer();
  ScreenBuffer back = alloc_screen_buffer();
  
  Structure structure = alloc_structure(10, 10);
  
  Cell wall_cell = {
    .foreground = {255, 0, 0},
    .background = {127, 127, 127},
    .c = '#',
  };
  Info wall_info = {
    false, false, 127, 2,
  };
  
  Cell background_cell = {
    .foreground = {255, 0, 0},
    .background = {0, 0, 0},
    .c = ' ',
  };
  Info background_info = {
    false, false, 127, 1,
  };
  
  for (size_t i = 0; i < 10*10; ++i) {
    structure.cells.cells[i] = background_cell;
    structure.info_map.info[i] = background_info;
  }
  
  size_t idx1 = 1 * 10 + 1;
  size_t idx2 = 2 * 10 + 2;
  structure.cells.cells[idx1] = wall_cell;
  structure.info_map.info[idx1] = wall_info;
  structure.cells.cells[idx2] = wall_cell;
  structure.info_map.info[idx2] = wall_info;
  
  Entity player = (Entity){
    EntityType_PLAYER,
    {
      .c = '@',
      .foreground = {255, 255, 255},
      .background = {0, 0, 0}
    },
    {
      .has_collision = false,
      .is_floating = false,
      .size = 127,
      .height = 2
    },
    0, 0
  };
  
  Scene scn = alloc_scene();
  nob_da_append(&(scn.structures), structure);
  nob_da_append(&(scn.entities), player);
  
  
  KeyEventBuffer kevbuf = {0};
  while (true) {
    draw_scene(scn, front);
    draw_screen_buffer(front);
    
    populate_key_event_buffer(&kevbuf);
    
    while (kevbuf.count > 0) {
      KeyEvent kev = pop_key_event_buffer(&kevbuf);
      
      Entity* player = &(scn.entities.items[0]);
      switch (kev.key) {
        case 'w':
          player->y -= 1;
          break;
        case 's':
          player->y += 1;
          break;
        case 'a':
          player->x -= 1;
          break;
        case 'd':
          player->x += 1;
          break;
        default:
          break;
      }
      // printf("key=%d mods=%d event=%s\n", kev.key, kev.mods - 1,
      //      kev.type == 1 ? "press" : kev.type == 2 ? "repeat" : "release");
      
      if (kev.key == 'q')
        goto break_whiles;
    }
  }
  
break_whiles:
  
  free_scene(scn);
  free_screen_buffer(front);
  free_screen_buffer(back);
  
  return 0;
}
