// requested: find_data
// resolved: find_data @ 1001ed8e0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void find_data(longlong param_1,uint param_2)

{
  undefined8 uVar1;
  char cVar2;
  longlong lStackX_18;
  longlong lStackX_20;
  
                    /* 0x1ed8e0  442  find_data */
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
    FUN_100075390(uVar1,param_1,lStackX_20,&UNK_1001ea0d0,0);
    return;
  }
  FUN_100073da0();
  return;
}

