// requested: xrefblk_t_first_to
// resolved: xrefblk_t_first_to @ 1000b5540


ulonglong xrefblk_t_first_to(ulonglong *param_1,ulonglong param_2,uint param_3)

{
  undefined8 uVar1;
  byte bVar2;
  undefined1 uVar3;
  ulonglong uVar4;
  uint uVar5;
  ulonglong uStack_28;
  byte bStack_20;
  ulonglong uStack_18;
  ulonglong uStack_10;
  
                    /* 0xb5540  1890  xrefblk_t_first_to */
  bVar2 = 0;
  uStack_28 = 0xffffffffffffffff;
  bStack_20 = 0;
  uVar1 = *(undefined8 *)(lRam0000000101fddb40 + 0x668);
  if ((param_3 & 2) == 0) {
    if ((param_3 & 1) == 0) {
      bVar2 = FUN_1000b2aa0(uVar1,&uStack_28,param_2);
    }
    else {
      bVar2 = FUN_1000b2c10();
    }
    if (bVar2 == 0) goto code_r0x0001000b55ae;
    uVar3 = 1;
  }
  else {
code_r0x0001000b55ae:
    if (((param_3 & 4) != 0) || (bVar2 = FUN_1000ad020(uVar1,&uStack_28,param_2), bVar2 == 0)) {
      *param_1 = 0xffffffffffffffff;
      goto code_r0x0001000b5663;
    }
    uVar3 = 0;
  }
  *(undefined1 *)(param_1 + 2) = uVar3;
  *param_1 = uStack_28;
  param_1[1] = param_2;
  *(byte *)((longlong)param_1 + 0x11) = bStack_20 & 0x1f;
  *(char *)((longlong)param_1 + 0x13) = (char)param_3;
  *(byte *)((longlong)param_1 + 0x12) = (byte)((uint)(int)(char)bStack_20 >> 5) & 1;
  if ((param_3 & 0x18) != 0) {
    uVar5 = 0;
    uStack_18 = 0;
    uStack_10 = 0;
    getinf_buf(0x1a,&uStack_18,0x10);
    if ((uStack_18 <= uStack_28) && (uStack_28 < uStack_10)) {
      uVar5 = 1;
    }
    if (uVar5 != ((param_3 & 0xff) >> 4 & 1)) {
      uVar4 = FUN_1000b46a0(uVar1,param_1);
      return uVar4;
    }
  }
code_r0x0001000b5663:
  return (ulonglong)bVar2;
}

