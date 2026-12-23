// requested: find_defined
// resolved: find_defined @ 1001ed9a0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void find_defined(longlong param_1,uint param_2)

{
  undefined8 uVar1;
  char cVar2;
  longlong lStackX_18;
  longlong lStackX_20;
  
                    /* 0x1ed9a0  443  find_defined */
  uVar1 = *(undefined8 *)(lRam0000000101fddb40 + 0x668);
  if (((param_2 >> 0xb & 1) == 0) ||
     (cVar2 = (*_callui)(9,0,&lStackX_20,&lStackX_18), cVar2 == '\0')) {
    lStackX_20 = ((ulonglong)(param_2 & 1) ^ 1) - 1;
  }
  else {
    param_1 = lStackX_18;
    if ((param_2 & 1) != 0) {
      param_1 = lStackX_20;
      lStackX_20 = lStackX_18;
    }
  }
  if ((param_2 & 1) == 0) {
    FUN_100075390(uVar1,param_1,lStackX_20,&UNK_10006b550,0);
    return;
  }
  FUN_100073da0();
  return;
}

