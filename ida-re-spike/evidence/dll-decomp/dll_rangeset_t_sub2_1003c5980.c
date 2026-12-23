// requested: rangeset_t_sub2
// resolved: rangeset_t_sub2 @ 1003c5980


undefined1 rangeset_t_sub2(undefined8 param_1,longlong *param_2)

{
  char cVar1;
  undefined1 uVar2;
  undefined1 uVar3;
  longlong lVar4;
  
                    /* 0x3c5980  1488  rangeset_t_sub2 */
  lVar4 = *param_2;
  uVar2 = 0;
  uVar3 = 0;
  if (lVar4 != param_2[1] * 0x10 + lVar4) {
    do {
      cVar1 = rangeset_t_sub(param_1,lVar4);
      uVar3 = uVar2;
      if (cVar1 != '\0') {
        uVar3 = 1;
      }
      lVar4 = lVar4 + 0x10;
      uVar2 = uVar3;
    } while (lVar4 != param_2[1] * 0x10 + *param_2);
  }
  return uVar3;
}

