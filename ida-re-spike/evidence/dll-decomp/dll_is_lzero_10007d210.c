// requested: is_lzero
// resolved: is_lzero @ 10007d210


ulonglong is_lzero(ulonglong param_1,uint param_2)

{
  char cVar1;
  longlong *plVar2;
  byte bVar3;
  byte bVar4;
  uint uVar5;
  ulonglong uVar6;
  undefined8 uVar7;
  longlong *plVar8;
  longlong *plVar9;
  byte bVar10;
  uint uVar11;
  int iVar12;
  
                    /* 0x7d210  1006  is_lzero */
  uVar11 = 0;
  uVar5 = *(uint *)(lRam0000000101fddb40 + 0x410);
  if ((uVar5 & 0x1c000) == 0x4000) {
    iVar12 = 10;
    if ((uVar5 & 0x3000) != 0) {
      iVar12 = 0;
    }
    if ((uVar5 & 0xe00) == 0x400) {
      iVar12 = 0x10;
    }
    else if ((uVar5 & 0x3000) != 0) goto code_r0x00010007d2fc;
    uVar5 = FUN_10006d8f0(*(undefined8 *)(lRam0000000101fddb40 + 0x668),param_1,4);
    uVar6 = param_1;
    if ((uVar5 & 0x600) == 0x200) {
      uVar6 = FUN_100075170(*(undefined8 *)(lRam0000000101fddb40 + 0x668),param_1);
    }
    uVar7 = FUN_10006d8f0(*(undefined8 *)(lRam0000000101fddb40 + 0x668),uVar6,0);
    uVar6 = FUN_10006e570(*(undefined8 *)(lRam0000000101fddb40 + 0x668),uVar7,param_2);
    if ((int)uVar6 == iVar12) {
      return uVar6 & 0xffffffffffffff00;
    }
  }
code_r0x00010007d2fc:
  bVar3 = getinf_flag(0x2c,0x80);
  plVar2 = *(longlong **)(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x4e8);
  plVar8 = (longlong *)plVar2[1];
  cVar1 = *(char *)((longlong)plVar8 + 0x19);
  plVar9 = plVar2;
  while (cVar1 == '\0') {
    if ((ulonglong)plVar8[4] < param_1) {
      plVar8 = plVar8 + 2;
    }
    else {
      plVar9 = plVar8;
    }
    plVar8 = (longlong *)*plVar8;
    cVar1 = *(char *)((longlong)plVar8 + 0x19);
  }
  if (((*(char *)((longlong)plVar9 + 0x19) == '\0') && ((ulonglong)plVar9[4] <= param_1)) &&
     (plVar9 != plVar2)) {
    uVar11 = *(uint *)(plVar9 + 5);
  }
  param_2 = param_2 & 0xf;
  if (param_2 == 0) {
    bVar10 = (byte)(uVar11 >> 0x10);
  }
  else {
    if ((param_2 != 1) && (param_2 == 0xf)) {
      if (((uVar11 >> 0x10 & 1) == 0) && ((uVar11 >> 0x11 & 1) == 0)) {
        bVar10 = 0;
      }
      else {
        bVar10 = 1;
      }
      goto code_r0x00010007d388;
    }
    bVar10 = (byte)(uVar11 >> 0x11);
  }
  bVar10 = bVar10 & 1;
code_r0x00010007d388:
  bVar4 = bVar3 ^ 1;
  if (bVar10 == 0) {
    bVar4 = bVar3;
  }
  return (ulonglong)bVar4;
}

