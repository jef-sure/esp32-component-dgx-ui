/* The stand-in of board_sensor.h: the board BOARD_SENSOR_STANDIN names, read at each call. */
#include "board_sensor.h"

#include <stdlib.h>
#include <string.h>

static const char *const kinds[]    = {"temperature", "humidity", "air.co2"};
static const float       readings[] = {21.4f, 46.0f, 640.0f};

int board_sensor_find(const char *kind)
{
    const char *board = getenv("BOARD_SENSOR_STANDIN");
    if (!board || strcmp(board, "scd40") != 0) return -1;
    for (int k = 0; k < 3; ++k)
        if (strcmp(kind, kinds[k]) == 0) return k;
    return -1;
}

bool board_sensor_read(int index, float *value)
{
    if (index < 0 || index >= 3) return false;
    *value = readings[index];
    return true;
}
