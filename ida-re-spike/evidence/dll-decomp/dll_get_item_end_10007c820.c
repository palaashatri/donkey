// requested: get_item_end
// resolved: get_item_end @ 10007c820


longlong get_item_end(longlong param_1)

{
  undefined8 *puVar1;
  char cVar2;
  longlong *plVar3;
  code *pcVar4;
  longlong *plVar5;
  longlong lVar6;
  ulonglong uVar7;
  longlong *plVar8;
  longlong lVar9;
  ulonglong uVar10;
  
                    /* 0x7c820  669  get_item_end */
  lVar9 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  if (param_1 != -1) {
    lVar6 = 0x100000000;
    if (*(int *)(*(longlong *)(lVar9 + 0x18) + 0x18) == 8) {
      lVar6 = -1;
    }
    if (param_1 != lVar6) {
      if (*(longlong *)(lVar9 + 1000) != param_1) {
        uVar10 = param_1 + 1;
        *(longlong *)(lVar9 + 1000) = param_1;
        uVar7 = 0x100000000;
        if (*(int *)(*(longlong *)(lVar9 + 0x18) + 0x18) == 8) {
          uVar7 = 0xffffffffffffffff;
        }
        if (uVar10 != uVar7) {
          do {
            uVar7 = FUN_10006d8f0(lVar9,uVar10,4);
            if (((uint)uVar7 & 0x600) != 0x200) break;
            if (0xfffffffffffffffd < *(ulonglong *)(lVar9 + 0x328)) {
              lVar6 = 0x2f8;
              if (*(ulonglong *)(lVar9 + 0x328) != 0xffffffffffffffff) {
                lVar6 = 0x2e8;
              }
              puVar1 = (undefined8 *)(lVar6 + lVar9);
              if (puVar1 != (undefined8 *)0x0) {
                plVar8 = *(longlong **)(lVar9 + 0x308);
                if (*(ulonglong *)(lVar9 + 800) == uVar10) goto code_r0x00010006df3d;
                goto code_r0x00010006deda;
              }
            }
            if ((uVar10 & 1) == 0) {
              if ((uVar7 >> 0x14 & 0xfff) == 0) break;
              uVar7 = (ulonglong)((uint)(uVar7 >> 0x14) & 0xfff);
              lVar6 = 0x100000000;
              if (*(int *)(*(longlong *)(lVar9 + 0x18) + 0x18) == 8) {
                lVar6 = -1;
              }
              if (lVar6 - uVar10 < uVar7) break;
              uVar10 = (uVar10 - 1) + uVar7;
            }
            uVar10 = uVar10 + 1;
            uVar7 = 0x100000000;
            if (*(int *)(*(longlong *)(lVar9 + 0x18) + 0x18) == 8) {
              uVar7 = 0xffffffffffffffff;
            }
          } while (uVar10 != uVar7);
        }
code_r0x00010006dea2:
        *(ulonglong *)(lVar9 + 0x3f0) = uVar10;
      }
      return *(longlong *)(lVar9 + 0x3f0);
    }
  }
  return param_1;
  while( true ) {
    if (*(char *)((longlong)plVar8 + 0x19) == '\0') {
      plVar3 = (longlong *)*plVar8;
      if (*(char *)((longlong)plVar3 + 0x19) == '\0') {
        cVar2 = *(char *)(plVar3[2] + 0x19);
        plVar8 = plVar3;
        plVar3 = (longlong *)plVar3[2];
        while (cVar2 == '\0') {
          cVar2 = *(char *)(plVar3[2] + 0x19);
          plVar8 = plVar3;
          plVar3 = (longlong *)plVar3[2];
        }
      }
      else {
        cVar2 = *(char *)(plVar8[1] + 0x19);
        plVar3 = (longlong *)plVar8[1];
        while ((plVar5 = plVar3, cVar2 == '\0' && (plVar8 == (longlong *)*plVar5))) {
          cVar2 = *(char *)(plVar5[1] + 0x19);
          plVar3 = (longlong *)plVar5[1];
          plVar8 = plVar5;
        }
        if (*(char *)((longlong)plVar8 + 0x19) == '\0') {
          plVar8 = plVar5;
        }
      }
    }
    else {
      plVar8 = (longlong *)plVar8[2];
    }
code_r0x00010006df3d:
    if (plVar8[5] != 0) {
      if (plVar8 != (longlong *)*puVar1) {
        if (plVar8[4] != uVar10) {
          uVar10 = plVar8[5] + plVar8[4];
        }
        goto code_r0x00010006dea2;
      }
      break;
    }
    if ((*(uint *)(plVar8 + 6) & 0x600) != 0x200) break;
code_r0x00010006deda:
    if (plVar8 == *(longlong **)*puVar1) break;
  }
  if (under_debugger == '\0') {
    interr(0x47);
    pcVar4 = (code *)swi(3);
    lVar9 = (*pcVar4)();
    return lVar9;
  }
  pcVar4 = (code *)swi(3);
  lVar9 = (*pcVar4)();
  return lVar9;
}

