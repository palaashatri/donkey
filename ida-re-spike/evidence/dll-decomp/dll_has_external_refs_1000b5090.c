// requested: has_external_refs
// resolved: has_external_refs @ 1000b5090


undefined8 has_external_refs(longlong param_1,longlong param_2)

{
  undefined8 uVar1;
  char cVar2;
  int iVar3;
  undefined8 uStack_38;
  byte bStack_30;
  undefined8 uStack_28;
  longlong lStack_20;
  undefined1 uStack_18;
  byte bStack_17;
  byte bStack_16;
  undefined1 uStack_15;
  
                    /* 0xb5090  865  has_external_refs */
  if (param_2 == -1) {
    return 0;
  }
  if (param_1 != 0) {
    uStack_38 = 0xffffffffffffffff;
    bStack_30 = 0;
    uVar1 = *(undefined8 *)(lRam0000000101fddb40 + 0x668);
    cVar2 = FUN_1000b2c10(uVar1,&uStack_38,param_2);
    if (cVar2 == '\0') {
      cVar2 = FUN_1000ad020(uVar1,&uStack_38,param_2);
      if (cVar2 == '\0') {
        return 0;
      }
      uStack_18 = 0;
    }
    else {
      uStack_18 = 1;
    }
    bStack_17 = bStack_30 & 0x1f;
    uStack_28 = uStack_38;
    bStack_16 = (byte)((uint)(int)(char)bStack_30 >> 5) & 1;
    uStack_15 = 1;
    lStack_20 = param_2;
    while (iVar3 = get_func_chunknum(param_1,uStack_28), -1 < iVar3) {
      cVar2 = FUN_1000b46a0(*(undefined8 *)(lRam0000000101fddb40 + 0x668),&uStack_28);
      if (cVar2 == '\0') {
        return 0;
      }
    }
  }
  return 1;
}

