#ifndef _UTIL_H
#define _UTIL_H

#include <stdio.h>

// A random number from 0 up to 1. Comes from Math.random() in clay.js, so it differs on every load.
__attribute__((import_module("env"), import_name("randomFloat"))) float RandomFloat(void);

#endif