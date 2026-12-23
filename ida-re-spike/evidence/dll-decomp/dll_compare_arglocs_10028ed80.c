// requested: compare_arglocs
// resolved: compare_arglocs @ 10028ed80


ulonglong compare_arglocs(int *param_1,int *param_2)

{
  ushort uVar1;
  ushort uVar2;
  int iVar3;
  longlong *plVar4;
  longlong *plVar5;
  code *pcVar6;
  int iVar7;
  ulonglong uVar8;
  longlong lVar9;
  longlong lVar10;
  bool bVar11;
  bool bVar12;
  bool bVar13;
  
                    /* 0x28ed80  195  compare_arglocs */
  iVar7 = *param_1;
  if (iVar7 != *param_2) {
    uVar8 = 0xffffffff;
    if (*param_2 < iVar7) {
      uVar8 = 1;
    }
    return uVar8;
  }
  plVar4 = *(longlong **)(param_1 + 2);
  plVar5 = *(longlong **)(param_2 + 2);
  if (plVar4 == plVar5) goto code_r0x0001002881c7;
  switch(iVar7) {
  case 1:
    uVar8 = 0xffffffff;
    if ((longlong)plVar5 < (longlong)plVar4) {
      uVar8 = 1;
    }
    break;
  case 2:
    iVar7 = (int)plVar4[1];
    if ((ulonglong)plVar5[1] <= (ulonglong)plVar4[1]) {
      iVar7 = (int)plVar5[1];
    }
    if (0 < iVar7) {
      lVar9 = 0;
      lVar10 = 0;
      do {
        uVar1 = *(ushort *)(*plVar4 + lVar10 + 0x10);
        uVar2 = *(ushort *)(*plVar5 + lVar10 + 0x10);
        bVar12 = uVar1 < uVar2;
        bVar13 = uVar1 == uVar2;
        if (!bVar13) {
DAT_100288190:
          if (bVar12 || bVar13) {
            return 0xffffffff;
          }
          return 1;
        }
        uVar1 = *(ushort *)(*plVar4 + lVar10 + 0x12);
        uVar2 = *(ushort *)(*plVar5 + lVar10 + 0x12);
        bVar12 = uVar1 < uVar2;
        bVar13 = uVar1 == uVar2;
        if (!bVar13) goto DAT_100288190;
        uVar8 = FUN_100288020(*(undefined8 *)(lRam0000000101fddb40 + 0x668));
        if ((int)uVar8 != 0) {
          return uVar8;
        }
        lVar9 = lVar9 + 1;
        lVar10 = lVar10 + 0x18;
      } while (lVar9 < iVar7);
    }
    if ((ulonglong)plVar5[1] < (ulonglong)plVar4[1]) {
      uVar8 = 1;
    }
    else {
      uVar8 = (ulonglong)-(uint)((ulonglong)plVar4[1] < (ulonglong)plVar5[1]);
    }
    break;
  case 3:
  case 4:
    if (*(int *)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 900) == 0) {
      lVar9 = get_ph();
      if ((*(uint *)(lVar9 + 8) & 0x1000) == 0) {
        iVar7 = FUN_100288020(*(undefined8 *)(lRam0000000101fddb40 + 0x668),param_1,param_2);
        lVar9 = (longlong)iVar7;
      }
      else {
        lVar9 = FUN_10004bce0(0x7dd);
      }
      if (lVar9 != -1) goto code_r0x0001002881c7;
    }
    iVar3 = param_1[2];
    iVar7 = param_2[2];
    bVar13 = SBORROW4(iVar3,iVar7);
    bVar12 = iVar3 - iVar7 < 0;
    bVar11 = iVar3 == iVar7;
code_r0x0001002880ed:
    if (!bVar11) goto code_r0x0001002880f3;
  case 0:
code_r0x0001002881c7:
    uVar8 = 0;
    break;
  case 5:
    iVar7 = (int)plVar5[1];
    iVar3 = (int)plVar4[1];
    bVar13 = SBORROW4(iVar3,iVar7);
    bVar12 = iVar3 - iVar7 < 0;
    if (iVar3 == iVar7) {
      lVar9 = *plVar5;
      lVar10 = *plVar4;
      bVar13 = SBORROW8(lVar10,lVar9);
      bVar12 = lVar10 - lVar9 < 0;
      bVar11 = lVar10 == lVar9;
      goto code_r0x0001002880ed;
    }
code_r0x0001002880f3:
    uVar8 = 0xffffffff;
    if (bVar13 == bVar12) {
      uVar8 = 1;
    }
    break;
  case 6:
    uVar8 = 0xffffffff;
    if (plVar5 < plVar4) {
      uVar8 = 1;
    }
    break;
  default:
    if ((iVar7 < 7) ||
       (lVar9 = func_0x0001002606e0(*(longlong **)(lRam0000000101fddb40 + 0x668)), lVar9 == 0)) {
      if (under_debugger == '\0') {
        interr(0x449);
        pcVar6 = (code *)swi(3);
        uVar8 = (*pcVar6)();
        return uVar8;
      }
      pcVar6 = (code *)swi(3);
      uVar8 = (*pcVar6)();
      return uVar8;
    }
    uVar8 = (**(code **)(lVar9 + 0x28))(param_1,param_2);
  }
  return uVar8;
}

