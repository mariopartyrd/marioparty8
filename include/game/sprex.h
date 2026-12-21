#ifndef _GAME_SPREX_H
#define _GAME_SPREX_H

#include "game/sprite.h"

void HuSprExFinish(HUSPRITE *sp);
void HuSprExDisp(HUSPRITE *sp);

void HuSprExBankSet(HUSPRITE *sp, int bank);
void HuSprExBankStart(HUSPRITE *sp, int bank);
void HuSprExBankNoSet(HUSPRITE *sp, int bank);
s32 HuSprExMaxTimeGet(HUSPRITE *sp, int bank);
void HuSprExBmpReplace(HUSPRITE *sp, char *bmpName, ANIMDATA *anim, s32 animBmpNo);


ANIMEX_DATA *HuSprExRead(void *data);
BOOL HuSprExKill(ANIMEX_DATA *data);

#endif