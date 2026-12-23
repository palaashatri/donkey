// requested: rangeset_t_contains
// resolved: rangeset_t_contains @ 1003c4a20


undefined8 rangeset_t_contains(longlong *param_1,longlong *param_2)

{
  ulonglong uVar1;
  ulonglong uVar2;
  ulonglong uVar3;
  ulonglong *puVar4;
  ulonglong *puVar5;
  
                    /* 0x3c4a20  1476  rangeset_t_contains */
  puVar5 = (ulonglong *)*param_2;
  puVar4 = puVar5 + param_2[1] * 2;
  do {
    if (puVar5 == puVar4) {
      return 1;
    }
    uVar1 = *puVar5;
    if (uVar1 < puVar5[1]) {
      uVar3 = 0;
      if (param_1[1] == 0) {
        return 0;
      }
      while( true ) {
        uVar2 = *(ulonglong *)(*param_1 + 8 + (longlong)(int)uVar3 * 0x10);
        if (uVar1 <= uVar2) break;
        uVar3 = uVar3 + 1;
        if ((ulonglong)param_1[1] <= uVar3) {
          return 0;
        }
      }
      uVar3 = *(ulonglong *)(*param_1 + (longlong)(int)uVar3 * 0x10);
      if (uVar2 == uVar3) {
        return 0;
      }
      if (uVar1 < uVar3) {
        return 0;
      }
      if (uVar2 - 1 < puVar5[1] - 1) {
        return 0;
      }
    }
    puVar5 = puVar5 + 2;
  } while( true );
}

