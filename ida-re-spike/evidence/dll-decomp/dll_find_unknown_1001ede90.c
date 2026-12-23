// requested: find_unknown
// resolved: find_unknown @ 1001ede90


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void find_unknown(longlong param_1,uint param_2)

{
  char cVar1;
  longlong lVar2;
  longlong lStackX_18;
  longlong lStackX_20;
  
                    /* 0x1ede90  472  find_unknown */
  if (((param_2 >> 0xb & 1) == 0) || (cVar1 = (*_callui)(9,0,&lStackX_20), cVar1 == '\0')) {
    lVar2 = ((ulonglong)(param_2 & 1) ^ 1) - 1;
  }
  else {
    lVar2 = lStackX_20;
    param_1 = lStackX_18;
    if ((param_2 & 1) != 0) {
      lVar2 = lStackX_18;
      param_1 = lStackX_20;
    }
  }
  if ((param_2 & 1) == 0) {
    FUN_100075390(*(undefined8 *)(lRam0000000101fddb40 + 0x668),param_1,lVar2,0,0);
    return;
  }
  FUN_100073da0(*(undefined8 *)(lRam0000000101fddb40 + 0x668),param_1,lVar2,0,0);
  return;
}

