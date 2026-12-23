// requested: xrefblk_t_next_to
// resolved: xrefblk_t_next_to @ 1000b56b0


ulonglong xrefblk_t_next_to(ulonglong *param_1)

{
  byte bVar1;
  undefined8 uVar2;
  byte bVar3;
  ulonglong uVar4;
  ulonglong uVar5;
  byte bVar6;
  ulonglong uStack_28;
  byte bStack_20;
  ulonglong uStack_18;
  ulonglong uStack_10;
  
                    /* 0xb56b0  1892  xrefblk_t_next_to */
  uVar2 = *(undefined8 *)(lRam0000000101fddb40 + 0x668);
  do {
    uStack_28 = *param_1;
    uVar5 = param_1[1];
    bStack_20 = *(byte *)((longlong)param_1 + 0x11);
    if ((char)param_1[2] == '\0') {
      bVar3 = FUN_1000ad320(uVar2,&uStack_28,uVar5);
code_r0x0001000b4794:
      if (bVar3 == 0) break;
    }
    else {
      uVar4 = FUN_10006d8f0(uVar2,uVar5,4);
      if ((uVar4 >> 0xc & 1) == 0) {
        uStack_28 = 0xffffffffffffffff;
        bVar3 = 0;
code_r0x0001000b475c:
        if ((*(byte *)((longlong)param_1 + 0x13) & 4) == 0) {
          uVar5 = FUN_1000ad020(uVar2,&uStack_28,param_1[1]);
          bVar3 = (byte)uVar5;
          if (bVar3 == 0) {
            return uVar5;
          }
          *(undefined1 *)(param_1 + 2) = 0;
        }
        goto code_r0x0001000b4794;
      }
      if ((((uVar4 >> 0x10 & 1) == 0) || (bStack_20 != 0x15)) ||
         (uVar4 = FUN_100075170(uVar2,uVar5), uStack_28 != uVar4)) {
        bVar3 = FUN_1000b2ef0(uVar2,&uStack_28,uVar5);
      }
      else {
        bVar3 = FUN_1000b2c10(uVar2,&uStack_28,uVar5);
      }
      if (bVar3 == 0) goto code_r0x0001000b475c;
    }
    bVar1 = *(byte *)((longlong)param_1 + 0x13);
    *param_1 = uStack_28;
    *(byte *)((longlong)param_1 + 0x11) = bStack_20 & 0x1f;
    *(byte *)((longlong)param_1 + 0x12) = (byte)((uint)(int)(char)bStack_20 >> 5) & 1;
    if ((bVar1 & 0x18) == 0) break;
    uStack_18 = 0;
    uStack_10 = 0;
    getinf_buf(0x1a,&uStack_18,0x10);
    if ((uStack_28 < uStack_18) || (bVar6 = 1, uStack_10 <= uStack_28)) {
      bVar6 = 0;
    }
  } while (bVar6 != (bVar1 >> 4 & 1));
  return (ulonglong)bVar3;
}

