// requested: find_jtable_size
// resolved: find_jtable_size @ 1001484b0


ulonglong find_jtable_size(uint *param_1)

{
  longlong lVar1;
  uint uVar2;
  ulonglong uVar3;
  ulonglong uVar4;
  uint uVar5;
  int iVar6;
  int iVar7;
  uint uVar8;
  int iVar9;
  ulonglong uStackX_10;
  ulonglong auStackX_18 [2];
  
                    /* 0x1484b0  456  find_jtable_size */
  lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  uVar2 = *param_1;
  uVar3 = (ulonglong)uVar2;
  uStackX_10 = 0x7fffffff;
  iVar7 = 0;
  uVar4 = 2;
  uVar5 = uVar2 & 0x802;
  if (uVar5 == 0) {
    uVar8 = 2;
  }
  else if (uVar5 == 2) {
    uVar8 = 4;
  }
  else {
    uVar8 = 8;
    if (uVar5 == 0x800) {
      uVar8 = 1;
    }
  }
  if (*(ulonglong *)(param_1 + 2) < *(ulonglong *)(param_1 + 4)) {
    uVar2 = uVar2 & 0x404;
    if (uVar2 != 0) {
      if (uVar2 == 4) {
        uVar4 = 4;
      }
      else {
        uVar4 = 8;
        if (uVar2 == 0x400) {
          uVar4 = 1;
        }
      }
    }
    uVar3 = (*(ulonglong *)(param_1 + 4) - *(ulonglong *)(param_1 + 2)) / uVar4;
    uStackX_10 = uVar3;
  }
  iVar6 = 0;
  if ((short)param_1[1] != 0) {
    iVar9 = 0;
    do {
      auStackX_18[0] = 0;
      uVar4 = (longlong)iVar9 + *(longlong *)(param_1 + 4) &
              *(ulonglong *)(*(longlong *)(lVar1 + 0x18) + 0x10);
      uVar2 = FUN_10006d8f0(lVar1,uVar4,4);
      uVar3 = uVar4;
      if ((uVar2 & 0x600) == 0x200) {
        uVar3 = FUN_100075170(lVar1,uVar4);
      }
      uVar2 = FUN_10006d8f0(lVar1,uVar3,4);
      uVar3 = (ulonglong)(uVar2 & 0x600);
      if (uVar3 == 0x600) break;
      uVar3 = FUN_10006cc30(lVar1,auStackX_18,uVar8,uVar4,0,0);
      if (uVar3 != uVar8) break;
      uVar3 = (ulonglong)(int)uStackX_10;
      if (uVar3 <= auStackX_18[0]) break;
      uVar3 = (ulonglong)(ushort)param_1[1];
      if ((ulonglong)(longlong)iVar7 < auStackX_18[0]) {
        iVar7 = (int)auStackX_18[0];
      }
      iVar6 = iVar6 + 1;
      iVar9 = iVar9 + uVar8;
    } while (iVar6 < (int)(uint)(ushort)param_1[1]);
    if ((iVar7 != 0) && (iVar6 != 0)) {
      *(short *)(param_1 + 1) = (short)iVar6;
      param_1[10] = iVar7 + 1U;
      return CONCAT71((uint7)(uint3)(iVar7 + 1U >> 8),1);
    }
  }
  return uVar3 & 0xffffffffffffff00;
}

