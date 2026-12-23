// requested: find_not_func
// resolved: find_not_func @ 1001edab0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

ulonglong find_not_func(ulonglong param_1,uint param_2)

{
  longlong lVar1;
  bool bVar2;
  char cVar3;
  uint uVar4;
  ulonglong uVar5;
  longlong lVar6;
  ulonglong uVar7;
  bool bVar8;
  ulonglong uStackX_8;
  ulonglong uStackX_18;
  
                    /* 0x1edab0  458  find_not_func */
  lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  if (((param_2 >> 0xb & 1) == 0) || (cVar3 = (*_callui)(9,0,&uStackX_18,&uStackX_8), cVar3 == '\0')
     ) {
    bVar2 = false;
    uVar7 = 0xffffffffffffffff;
  }
  else {
    bVar2 = true;
    param_1 = uStackX_8;
    uVar7 = uStackX_18;
    if ((param_2 & 1) != 0) {
      param_1 = uStackX_18;
      uVar7 = uStackX_8;
    }
  }
  while( true ) {
    if ((param_2 & 1) == 0) {
      uVar5 = FUN_10013cf40(lVar1 + 0x588,param_1);
    }
    else {
      uVar5 = FUN_10013cea0();
    }
    if (bVar2) {
      if ((param_2 & 1) == 0) {
        bVar8 = uVar5 < uVar7;
      }
      else {
        bVar8 = uVar7 <= uVar5;
      }
      if (bVar8) {
        return 0xffffffffffffffff;
      }
    }
    if (uVar5 == 0xffffffffffffffff) {
      return 0xffffffffffffffff;
    }
    uVar4 = FUN_10006d8f0(lVar1,uVar5,4);
    if ((uVar4 & 0x600) == 0x600) break;
    param_1 = FUN_1001e8c90(lVar1,uVar5,param_2 & 0xfffff7ff);
    if (param_1 == 0xffffffffffffffff) {
      return 0xffffffffffffffff;
    }
    if (bVar2) {
      if ((param_2 & 1) == 0) {
        bVar8 = param_1 < uVar7;
      }
      else {
        bVar8 = uVar7 <= param_1;
      }
      if (bVar8) {
        return 0xffffffffffffffff;
      }
    }
    lVar6 = FUN_10013ab00(lVar1 + 0x588,param_1);
    if (lVar6 == 0) {
      return param_1;
    }
  }
  return uVar5;
}

