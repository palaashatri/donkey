// requested: clear_tinfo_t
// resolved: clear_tinfo_t @ 1000e1610


void clear_tinfo_t(ulonglong *param_1)

{
  int *piVar1;
  ulonglong uVar2;
  undefined8 *puVar3;
  undefined8 uVar4;
  longlong lVar5;
  
                    /* 0xe1610  177  clear_tinfo_t */
  uVar2 = *param_1;
  if (uVar2 != 0) {
    puVar3 = *(undefined8 **)(lRam0000000101fddb40 + 0x700);
    *param_1 = 0;
    if ((0xff < uVar2) && (lVar5 = FUN_1000d2390(puVar3,uVar2), lVar5 != 0)) {
      uVar4 = *puVar3;
      piVar1 = (int *)(lVar5 + 0x40);
      *piVar1 = *piVar1 + -1;
      if (*piVar1 == 0) {
        FUN_1000dbc70(lVar5,uVar4,uVar2 >> 9);
      }
    }
  }
  return;
}

