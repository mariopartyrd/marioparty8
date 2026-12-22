#ifndef GAME_HOME_H
#define GAME_HOME_H

#include <revolution.h>

#ifdef __cplusplus
extern "C" {
#endif

BOOL HuHomeStartFlagGet(void);
void HuHomePadRead(int padNo);

#ifdef __cplusplus
};
#endif

#endif