/*
 * A stand-in for the two calls of boards that Weather is written against, while the boards given has them not:
 * test_built.py compiles board_sensor.c into its copy of the example and includes this header before each source of
 * main. The environment variable BOARD_SENSOR_STANDIN chooses the board: unset, one with no sensor; "scd40", one with
 * an SCD40, its three kinds reading 21.4 degrees Celsius, 46 %RH and 640 ppm of CO2.
 */
#pragma once
#include <stdbool.h>

/* the index of a sensor of the kind, "temperature", "humidity" or "air.co2"; -1: the board measures no such thing */
int board_sensor_find(const char *kind);
/* the value measured last; false: none yet */
bool board_sensor_read(int index, float *value);
