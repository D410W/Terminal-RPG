#define NOB_IMPLEMENTATION
#include "src/nob.h"

void make_folders(void) {
    Nob_Cmd cmd = {0};
    nob_cmd_append(&cmd, "mkdir", "build");
    nob_cmd_run(&cmd);
}

int main(int argc, char **argv){
    NOB_GO_REBUILD_URSELF(argc, argv);

    make_folders();

    Nob_Cmd cmd = {0};
    nob_cmd_append(&cmd, "gcc", "-Wall", "-Wextra");
    nob_cmd_append(&cmd, "-o", "build/main");
    nob_cmd_append(&cmd, "src/main.c");

    if (!nob_cmd_run(&cmd)) return 1;

    return 0;
}
