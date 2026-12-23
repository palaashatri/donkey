// requested: find_suspop
// resolved: find_suspop @ 1001edc70


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

ulonglong find_suspop(ulonglong param_1,uint param_2,int *param_3)

{
  undefined8 uVar1;
  bool bVar2;
  char cVar3;
  byte bVar4;
  undefined8 uVar5;
  ulonglong uVar6;
  bool bVar7;
  ulonglong uStackX_8;
  ulonglong uStackX_20;
  
                    /* 0x1edc70  468  find_suspop */
  uVar1 = *(undefined8 *)(lRam0000000101fddb40 + 0x668);
  if (((param_2 >> 0xb & 1) == 0) || (cVar3 = (*_callui)(9,0,&uStackX_20,&uStackX_8), cVar3 == '\0')
     ) {
    bVar2 = false;
    uVar6 = 0xffffffffffffffff;
  }
  else {
    bVar2 = true;
    param_1 = uStackX_8;
    uVar6 = uStackX_20;
    if ((param_2 & 1) != 0) {
      param_1 = uStackX_20;
      uVar6 = uStackX_8;
    }
  }
  do {
    if ((param_2 & 1) == 0) {
      param_1 = FUN_100075170(uVar1,param_1);
    }
    else {
      param_1 = FUN_100073bc0();
    }
    if (param_1 == 0xffffffffffffffff) {
      return 0xffffffffffffffff;
    }
    if (bVar2) {
      if ((param_2 & 1) == 0) {
        bVar7 = param_1 < uVar6;
      }
      else {
        bVar7 = uVar6 <= param_1;
      }
      if (bVar7) {
        return 0xffffffffffffffff;
      }
    }
    uVar5 = FUN_10006d8f0(uVar1,param_1,0);
    cVar3 = FUN_100070ce0(uVar1,param_1,uVar5,0xffffffff,0);
    if (cVar3 != '\0') {
      if (param_3 != (int *)0x0) {
        bVar4 = FUN_100070ce0(uVar1,param_1,uVar5,0,0);
        *param_3 = 1 - (uint)bVar4;
      }
      return param_1;
    }
  } while( true );
}

