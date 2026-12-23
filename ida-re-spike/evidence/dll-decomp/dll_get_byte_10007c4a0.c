// requested: get_byte
// resolved: get_byte @ 10007c4a0


undefined1 get_byte(undefined8 param_1)

{
  undefined8 uVar1;
  char cVar2;
  int iVar3;
  ulonglong uVar4;
  undefined1 uVar5;
  undefined1 auStackX_18 [16];
  
                    /* 0x7c4a0  540  get_byte */
  uVar1 = *(undefined8 *)(lRam0000000101fddb40 + 0x668);
  cVar2 = func_0x0001000c07f0();
  if (cVar2 != '\0') {
    iVar3 = FUN_1000bfe40(uVar1,auStackX_18,param_1);
    if (0 < iVar3) {
      return auStackX_18[0];
    }
  }
  uVar4 = FUN_10006d8f0(uVar1,param_1,2);
  uVar5 = 0xff;
  if ((uVar4 >> 8 & 1) != 0) {
    uVar5 = (char)uVar4;
  }
  return uVar5;
}

