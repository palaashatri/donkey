// requested: find_code
// resolved: find_code @ 1001ed8c0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void find_code(longlong param_1,uint param_2)

{
  undefined8 uVar1;
  char cVar2;
  longlong lStackX_20;
  longlong alStack_18 [2];
  
                    /* 0x1ed8c0  436  find_code */
  uVar1 = *(undefined8 *)(lRam0000000101fddb40 + 0x668);
  if (((param_2 >> 0xb & 1) == 0) || (cVar2 = (*_callui)(9,0,alStack_18,&lStackX_20), cVar2 == '\0')
     ) {
    alStack_18[0] = ((ulonglong)(param_2 & 1) ^ 1) - 1;
  }
  else {
    param_1 = lStackX_20;
    if ((param_2 & 1) != 0) {
      param_1 = alStack_18[0];
      alStack_18[0] = lStackX_20;
    }
  }
  if ((param_2 & 1) == 0) {
    FUN_100075390(uVar1,param_1,alStack_18[0],&UNK_1000b27e0,0);
    return;
  }
  FUN_100073da0();
  return;
}

