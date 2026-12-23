// requested: find_srclang_parser
// resolved: find_srclang_parser @ 1002b3b20


longlong find_srclang_parser(ulonglong *param_1,int param_2)

{
  undefined8 uVar1;
  ulonglong uVar2;
  int iVar3;
  ulonglong uVar4;
  longlong lVar5;
  longlong lVar6;
  longlong *plVar7;
  bool bVar8;
  
                    /* 0x2b3b20  467  find_srclang_parser */
  lVar5 = 0;
  if (param_1 != (ulonglong *)0x0) {
    lVar6 = *(longlong *)(lRam0000000101fddb40 + 0x740);
    uVar1 = *(undefined8 *)(lVar6 + 8);
    qmutex_lock(uVar1);
    if (param_2 == 0) {
      if (*param_1 < *(ulonglong *)(lVar6 + 0x20)) {
        lVar6 = *(longlong *)(*(longlong *)(lVar6 + 0x18) + *param_1 * 8);
        lVar5 = lVar6;
        if (lVar6 != 0) {
code_r0x0001002b3bd7:
          *(int *)(lVar6 + 0xc) = *(int *)(lVar6 + 0xc) + 1;
          lVar5 = lVar6;
        }
      }
    }
    else {
      uVar4 = 0;
      uVar2 = *(ulonglong *)(lVar6 + 0x20);
      if (uVar2 != 0) {
        plVar7 = *(longlong **)(lVar6 + 0x18);
        do {
          lVar6 = *plVar7;
          if (lVar6 != 0) {
            if (param_2 == 1) {
              iVar3 = func_0x0001015f0e32(*(undefined8 *)(lVar6 + 0x10),param_1);
              bVar8 = iVar3 == 0;
            }
            else {
              if (param_2 != 2) goto code_r0x0001002b3bc6;
              bVar8 = (*(uint *)(lVar6 + 0x18) & (uint)*param_1) == (uint)*param_1;
            }
            if (bVar8) goto code_r0x0001002b3bd7;
          }
code_r0x0001002b3bc6:
          uVar4 = uVar4 + 1;
          plVar7 = plVar7 + 1;
        } while (uVar4 < uVar2);
      }
    }
    qmutex_unlock(uVar1);
  }
  return lVar5;
}

