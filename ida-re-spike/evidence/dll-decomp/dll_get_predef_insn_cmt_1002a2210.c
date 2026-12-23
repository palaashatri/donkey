// requested: get_predef_insn_cmt
// resolved: get_predef_insn_cmt @ 1002a2210


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void get_predef_insn_cmt(longlong *param_1,longlong param_2)

{
  int *piVar1;
  longlong *plVar2;
  code *pcVar3;
  char cVar4;
  int iVar5;
  longlong lVar6;
  longlong lVar7;
  undefined8 uVar8;
  int iVar9;
  ulonglong uVar10;
  ulonglong uVar11;
  undefined1 auStack_4c8 [32];
  undefined8 uStack_4a8;
  undefined4 uStack_4a0;
  ulonglong uStack_498;
  undefined4 uStack_490;
  int iStack_48c;
  ulonglong uStack_488;
  longlong lStack_480;
  longlong lStack_470;
  int iStack_468;
  longlong lStack_460;
  int iStack_458;
  undefined1 auStack_448 [1024];
  ulonglong uStack_48;
  
                    /* 0x2a2210  745  get_predef_insn_cmt */
  plVar2 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  uStack_48 = _DAT_101fb7140 ^ (ulonglong)auStack_4c8;
  piVar1 = *(int **)(*plVar2 + 0x660);
  if (*piVar1 != 0) {
    uStack_490 = func_0x00010036aa50();
    iVar9 = *piVar1;
    lVar6 = *plVar2;
    lStack_480 = lVar6;
    lStack_470 = lVar6;
    iVar5 = func_0x00010036aa50(lVar6);
    cVar4 = func_0x00010036ad20(lVar6,iVar9);
    if (cVar4 == '\0') {
      iVar5 = -1;
    }
    iStack_48c = iVar5;
    iStack_468 = iVar5;
    if (iVar5 != -1) {
      uStack_498 = *(ulonglong *)(*plVar2 + 0x5d0);
      if (*param_1 != 0) {
        param_1[1] = 0;
        func_0x0001003afc60();
        *param_1 = 0;
        param_1[2] = 0;
      }
      lVar6 = func_0x000100363820(&uStack_498,*plVar2,0xf0000000,0x41);
      while (lVar6 != 0) {
        iVar9 = (int)(short)lVar6;
        switch(iVar9) {
        case 0x65:
          uVar11 = (ulonglong)*(ushort *)(param_2 + 0x18);
          break;
        case 0x66:
          uVar11 = *(ulonglong *)(param_2 + 0x30);
          break;
        case 0x67:
          uVar11 = *(ulonglong *)(param_2 + 0x58);
          break;
        case 0x68:
          uVar11 = (ulonglong)*(int *)(plVar2[2] + 4);
          break;
        case 0x69:
          iVar9 = FUN_1001da070(*plVar2,5);
          uVar11 = (ulonglong)iVar9;
          break;
        case 0x6a:
          uVar11 = (ulonglong)*(uint *)(param_2 + 0x1c);
          break;
        case 0x6b:
          uVar11 = *(ulonglong *)(param_2 + 0x80);
          break;
        case 0x6c:
          uVar11 = *(ulonglong *)(param_2 + 0xa8);
          break;
        case 0x6d:
          uVar11 = *(ulonglong *)(param_2 + 0xd0);
          break;
        case 0x6e:
          uVar11 = *(ulonglong *)(param_2 + 0xf8);
          break;
        case 0x6f:
          uVar11 = *(ulonglong *)(param_2 + 0x120);
          break;
        case 0x70:
          uVar11 = *(ulonglong *)(param_2 + 0x148);
          break;
        default:
          lVar6 = *plVar2;
          lStack_460 = lVar6;
          iVar5 = func_0x00010036aa50(lVar6);
          cVar4 = func_0x00010036ad20(lVar6,uStack_490);
          if (cVar4 == '\0') {
            iVar5 = -1;
          }
          iStack_458 = iVar5;
          if (iVar5 == -1) {
            if (under_debugger == '\0') {
              interr(0xc34);
              pcVar3 = (code *)swi(3);
              (*pcVar3)();
              return;
            }
            pcVar3 = (code *)swi(3);
            (*pcVar3)();
            return;
          }
          lVar7 = FUN_10004bce0(0x53,&uStack_488,param_2,iVar9 + -1);
          if ((lVar7 == 1) ||
             (lVar7 = FUN_10004bce0(0x4f,&uStack_488,iVar9 + -1), uVar11 = 0xffffffffffffffff,
             lVar7 == 1)) {
            uVar11 = uStack_488;
          }
          func_0x00010036ad20(lVar6,iVar5);
        }
        lVar6 = func_0x000100363820(&uStack_498,*plVar2,uVar11,0x41);
        while (uVar10 = lVar6 - 1, uVar10 < 0x10000001) {
          lVar6 = func_0x000100363820(&uStack_498,*plVar2,uVar10,0x41);
          uVar11 = uVar10;
        }
        uStack_4a0 = 0x53;
        uStack_4a8 = 0x400;
        lVar6 = func_0x000100363a10(&uStack_498,*plVar2,uVar11,auStack_448);
        if (lVar6 < 1) {
          if (uVar10 == 0xffffffffffffffff) {
            lVar6 = func_0x000100363820(&uStack_498,*plVar2,0xffffffffffffffff,0x41);
            uVar10 = lVar6 - 1;
            uStack_4a0 = 0x53;
            uStack_4a8 = 0x400;
            lVar6 = func_0x000100363a10(&uStack_498,*plVar2,0xffffffffffffffff,auStack_448);
            if (0 < lVar6) goto code_r0x0001002a2032;
          }
        }
        else {
code_r0x0001002a2032:
          uVar8 = func_0x0001015f0e20(auStack_448);
          FUN_10002b430(param_1,auStack_448,uVar8);
        }
        uStack_498 = uVar10;
        if (uVar10 == 0xffffffffffffffff) goto code_r0x0001002a20a6;
        lVar6 = func_0x000100363820(&uStack_498,*plVar2,0xf0000000,0x41);
      }
      FUN_100052510(0x4de);
      piVar1 = *(int **)(*plVar2 + 0x660);
      if (*piVar1 != 0) {
        FUN_10036ad60();
        *piVar1 = 0;
      }
code_r0x0001002a20a6:
      func_0x00010036ad20(lStack_480,iStack_48c);
    }
  }
  FUN_1015efaf0(uStack_48 ^ (ulonglong)auStack_4c8);
  return;
}

