// requested: install_srclang_parser
// resolved: install_srclang_parser @ 1002b4210


longlong install_srclang_parser(longlong param_1)

{
  longlong *plVar1;
  undefined8 uVar2;
  longlong lVar3;
  longlong lVar4;
  longlong *plVar5;
  longlong lVar6;
  longlong lVar7;
  ulonglong uVar8;
  
                    /* 0x2b4210  963  install_srclang_parser */
  lVar3 = *(longlong *)(lRam0000000101fddb40 + 0x740);
  if (((param_1 == 0) || (*(int *)(param_1 + 0xc) != 0)) || (*(longlong *)(param_1 + 0x20) == 0)) {
    lVar7 = -1;
  }
  else {
    uVar2 = *(undefined8 *)(lVar3 + 8);
    qmutex_lock(uVar2);
    lVar4 = (longlong)*(int *)(lVar3 + 0x20);
    lVar7 = 0;
    plVar1 = (longlong *)(lVar3 + 0x18);
    if (0 < *(int *)(lVar3 + 0x20)) {
      lVar6 = 0;
      plVar5 = (longlong *)*plVar1;
      do {
        if (*plVar5 == param_1) {
          lVar7 = -2;
          goto code_r0x0001002b34dd;
        }
        lVar6 = lVar6 + 1;
        plVar5 = plVar5 + 1;
      } while (lVar6 < lVar4);
    }
    if (0 < lVar4) {
      plVar5 = (longlong *)*plVar1;
      do {
        if (*plVar5 == 0) break;
        lVar7 = lVar7 + 1;
        plVar5 = plVar5 + 1;
      } while (lVar7 < lVar4);
    }
    if (lVar7 == lVar4) {
      uVar8 = *(longlong *)(lVar3 + 0x20) + 1;
      if (*(ulonglong *)(lVar3 + 0x28) < uVar8) {
        lVar4 = qvector_reserve(plVar1,*plVar1,uVar8,8);
        *plVar1 = lVar4;
      }
      lVar4 = *(longlong *)(lVar3 + 0x20);
      *(longlong *)(lVar3 + 0x20) = lVar4 + 1;
      *(longlong *)(*plVar1 + lVar4 * 8) = param_1;
    }
    else {
      *(longlong *)(*plVar1 + lVar7 * 8) = param_1;
    }
code_r0x0001002b34dd:
    qmutex_unlock(uVar2);
  }
  return lVar7;
}

