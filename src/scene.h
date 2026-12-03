#ifndef SCENE_H
#define SCENE_H

#include "nob.h"
#include "terminal.h"

/*

int* items;
size_t count;
size_t capacity;
    
Nob_File_Paths source_paths = {0};
nob_da_append(&source_paths, source_path);
*/

typedef struct {
  uint16_t width;
  uint16_t height;
  uint8_t* info;
} InfoMatrix;

typedef enum {
  EntityType_NONE = 0,
  EntityType_PLAYER,
  EntityType_ORC,
} EntityType;

typedef struct {
  ScreenBuffer cells;
  InfoMatrix info_map;
} Structure;

typedef struct {
  EntityType type;
  Cell sprite;
  int x;
  int y;
} Entity;

typedef struct {
  Structure* items;
  size_t count;
  size_t capacity;
} StructureDA;
typedef struct {
  Structure* items;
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
void free_scene(Scene);

InfoMatrix alloc_info_matrix(uint16_t width, uint16_t height) {
  InfoMatrix imat = {
    width, height, NULL
  };
  
  size_t count = (size_t)width * (size_t)height;
  imat.info = malloc(count * sizeof(uint8_t));
  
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
  
  structure.cells = alloc_screenbuffer_wh(width, height);
  structure.info_map = alloc_info_matrix(width, height);
  
  return structure;
}
void free_structure(Structure structure) {
  free_screenbuffer(structure.cells);
  free_info_matrix(structure.info_map);
}

Scene alloc_scene() {
  Scene scn = {0};
  
  return scn;
}
void free_scene(Scene scn) {
  nob_da_free(scn.structures);
  nob_da_free(scn.entities);
}

#endif // SCENE_H
