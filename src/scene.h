#ifndef SCENE_H
#define SCENE_H

#include "nob.h"
#include "terminal.h"
#include "memutil.h"

#define CELL_DEFAULT_SIZE 127
// 127 is the size for a full cell

typedef struct {
  bool has_collision;
  bool is_floating;
  uint8_t size;
  uint8_t height;
} Info;

typedef struct {
  uint16_t width;
  uint16_t height;
  Info* info;
} InfoMatrix;

typedef struct {
  ScreenBuffer cells;
  InfoMatrix info_map;
  int16_t x;
  int16_t y;
} Structure;

typedef enum {
  EntityType_NONE = 0,
  EntityType_PLAYER,
  EntityType_ORC,
} EntityType;

typedef struct {
  EntityType type;
  Cell sprite;
  Info info;
  int16_t x;
  int16_t y;
} Entity;

typedef struct {
  Structure* items;
  size_t count;
  size_t capacity;
} StructureDA;
typedef struct {
  Entity* items;
  size_t count;
  size_t capacity;
} EntityDA;

typedef struct {
  StructureDA structures;
  EntityDA entities;
} Scene;

InfoMatrix alloc_info_matrix(uint16_t width, uint16_t height);
void free_info_matrix(InfoMatrix imat);

Structure alloc_structure(uint16_t width, uint16_t height);
void free_structure(Structure structure);

Scene alloc_scene();
void free_scene(Scene scn);
Structure get_structure(Scene scn, size_t idx);

void draw_structure(Structure structure, ScreenBuffer buf, uint8_t* heights);
void draw_entity(Entity entity, ScreenBuffer buf, uint8_t* heights);
void draw_scene(Scene scn, ScreenBuffer buf);

InfoMatrix alloc_info_matrix(uint16_t width, uint16_t height) {
  InfoMatrix imat = {
    width, height, NULL
  };
  
  size_t count = (size_t)width * (size_t)height;
  imat.info = calloc(count, sizeof(Info));
  
  if (imat.info == NULL) {
    imat.width = 0;
    imat.height = 0;
  }
  
  return imat;
}
void free_info_matrix(InfoMatrix imat) {
  if (imat.info != NULL) {
    free(imat.info);
  }
}

Structure alloc_structure(uint16_t width, uint16_t height) {
  Structure structure = {0};
  
  structure.cells = alloc_screen_buffer_wh(width, height);
  structure.info_map = alloc_info_matrix(width, height);
  
  return structure;
}
void free_structure(Structure structure) {
  free_screen_buffer(structure.cells);
  free_info_matrix(structure.info_map);
}

Scene alloc_scene() {
  Scene scn = {0};
  return scn;
}
void free_scene(Scene scn) {
  nob_da_foreach(Structure, px, &(scn.structures)) {
    free_structure(*px);
  }
  
  nob_da_free(scn.structures);
  nob_da_free(scn.entities);
}
// Structure get_structure(Scene scn, size_t idx) {
  
// }
void draw_structure(Structure structure, ScreenBuffer buf, uint8_t* heights) {
  int16_t start_x = structure.x;
  int16_t start_y = structure.y;
  
  ScreenBuffer struct_buf = structure.cells;
  InfoMatrix info_map = structure.info_map;
  
  for (int16_t struct_cell_y = 0; struct_cell_y < struct_buf.height; ++struct_cell_y) {
    for (int16_t struct_cell_x = 0; struct_cell_x < struct_buf.width; ++struct_cell_x) {
      int16_t buf_x = struct_cell_x + start_x;
      int16_t buf_y = struct_cell_y + start_y;
      
      // validating idx
      if (buf_x < 0 || buf_y < 0 || buf_x >= buf.width || buf_y >= buf.height)
        continue;
      
      Cell cell = get_cell(struct_buf, struct_cell_x, struct_cell_y);
      if (cell.c == '\0')
        continue;
      
      // validating height
      size_t struct_idx = (size_t)struct_cell_y * (size_t)struct_buf.width + (size_t)struct_cell_x;
      size_t buf_idx = (size_t)buf_y * (size_t)buf.width + (size_t)buf_x;
      
      if (info_map.info[struct_idx].height <= heights[buf_idx])
        continue;
      heights[buf_idx] = info_map.info[struct_idx].height;
      
      // writing cell
      set_cell(buf, buf_x, buf_y, cell);
    }
  }
}
void draw_entity(Entity entity, ScreenBuffer buf, uint8_t* heights) {
  if (entity.sprite.c == '\0')
    return;
    
  if (entity.x < 0 || entity.y < 0 || entity.x > buf.width || entity.y > buf.height)
    return;
    
  size_t idx = (size_t)entity.y * (size_t)buf.width + (size_t)entity.x;
  if (entity.info.height <= heights[idx])
    return;
  
  set_cell(buf, entity.x, entity.y, entity.sprite);
}
void draw_scene(const Scene scn, ScreenBuffer buf) {
  // structures
  size_t screen_cell_count = (size_t)buf.width * (size_t)buf.height;
  uint8_t heights[screen_cell_count]; // TODO: move it to scene
  memset(heights, 0, sizeof(heights));
  
  nob_da_foreach(Structure, px, &(scn.structures)) {
    draw_structure(*px, buf, heights);
  }  
  
  // entities
  nob_da_foreach(Entity, px, &(scn.entities)) {
    draw_entity(*px, buf, heights);
  }
}

#endif // SCENE_H
