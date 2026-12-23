// requested: auto_unmark
// resolved: auto_unmark @ 1000f1a20


void auto_unmark(longlong *param_1,longlong *param_2,int param_3)

{
  longlong lVar1;
  longlong lVar2;
  char cVar3;
  longlong lVar4;
  undefined *puVar5;
  code *pcVar6;
  int *piVar7;
  longlong *plVar8;
  int iVar9;
  longlong *plVar10;
  longlong *plVar11;
  longlong *plVar12;
  longlong *plStackX_8;
  longlong *plStack_38;
  undefined *puStack_30;
  longlong *aplStack_28 [2];
  
                    /* 0xf1a20  77  auto_unmark */
  plVar10 = param_1;
  if (param_1 <= param_2) {
    plVar10 = param_2;
    param_2 = param_1;
  }
  lVar4 = *(longlong *)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x5e0);
  plVar12 = (longlong *)0xfffffffffffffffe;
  if (plVar10 != (longlong *)0xffffffffffffffff) {
    plVar12 = plVar10;
  }
  if (param_2 == plVar12) {
    return;
  }
  iVar9 = 0;
  piVar7 = (int *)&UNK_1019972e0;
  while (*piVar7 != param_3) {
    iVar9 = iVar9 + 1;
    piVar7 = piVar7 + 1;
    if (0x101997317 < (longlong)piVar7) {
      if (under_debugger == '\0') {
        puStack_30 = &UNK_1000ee36d;
        interr(0x2c);
        pcVar6 = (code *)swi(3);
        (*pcVar6)();
        return;
      }
      pcVar6 = (code *)swi(3);
      (*pcVar6)();
      return;
    }
  }
  lVar2 = (longlong)iVar9 * 9 + 0x11;
  lVar1 = lVar4 + lVar2 * 8;
  if (*(longlong *)(lVar4 + 0x10 + lVar2 * 8) != 0) {
    plVar10 = *(longlong **)(lVar1 + 8);
    plVar8 = (longlong *)plVar10[1];
    cVar3 = *(char *)((longlong)plVar8 + 0x19);
    plVar11 = plVar10;
    while (cVar3 == '\0') {
      if ((longlong *)plVar8[4] < plVar12) {
        plVar8 = plVar8 + 2;
      }
      else {
        plVar11 = plVar8;
      }
      plVar8 = (longlong *)*plVar8;
      cVar3 = *(char *)((longlong)plVar8 + 0x19);
    }
    if (plVar11 != plVar10) {
      puVar5 = (undefined *)plVar11[5];
      plVar10 = (longlong *)(puVar5 + -1);
      if (plVar10 < plVar12) {
        if ((longlong *)plVar11[4] == plVar12) {
          FUN_1000e9f00(&plStackX_8,lVar1 + 8,plVar11,*(undefined4 *)(lVar1 + 0x20));
          plVar11 = plStackX_8;
        }
        else {
          FUN_1000f1340(lVar1,plVar11,(longlong)plVar12 + 1);
        }
        if (plVar10 < param_2) {
          plStack_38 = param_2;
          puStack_30 = puVar5;
          FUN_1000ea0f0(aplStack_28,lVar1 + 8,&plStack_38,&puStack_30,*(undefined4 *)(lVar1 + 0x18))
          ;
          plVar11 = aplStack_28[0];
        }
      }
    }
    if (plVar11 != (longlong *)**(undefined8 **)(lVar1 + 8)) {
      if (*(char *)((longlong)plVar11 + 0x19) == '\0') {
        plVar10 = (longlong *)*plVar11;
        if (*(char *)((longlong)plVar10 + 0x19) == '\0') {
          cVar3 = *(char *)(plVar10[2] + 0x19);
          plVar12 = (longlong *)plVar10[2];
          while (cVar3 == '\0') {
            cVar3 = *(char *)(plVar12[2] + 0x19);
            plVar10 = plVar12;
            plVar12 = (longlong *)plVar12[2];
          }
        }
        else {
          cVar3 = *(char *)(plVar11[1] + 0x19);
          plVar10 = (longlong *)plVar11[1];
          while ((plVar12 = plVar10, cVar3 == '\0' && (plVar11 == (longlong *)*plVar12))) {
            cVar3 = *(char *)(plVar12[1] + 0x19);
            plVar10 = (longlong *)plVar12[1];
            plVar11 = plVar12;
          }
          plVar10 = plVar11;
          if (*(char *)((longlong)plVar11 + 0x19) == '\0') {
            plVar10 = plVar12;
          }
        }
      }
      else {
        plVar10 = (longlong *)plVar11[2];
      }
      if (param_2 < (longlong *)plVar10[4]) {
        while( true ) {
          puVar5 = (undefined *)plVar10[5];
          plVar12 = (longlong *)**(undefined8 **)(lVar1 + 8);
          FUN_1000e9f00(&plStack_38,lVar1 + 8,plVar10,*(undefined4 *)(lVar1 + 0x20));
          plStackX_8 = plStack_38;
          if (puVar5 + -1 < param_2) break;
          if (plVar10 == plVar12) {
            return;
          }
          func_0x000100064ac0(&plStackX_8);
          plVar10 = plStackX_8;
          if ((longlong *)plStackX_8[4] <= param_2) {
            return;
          }
        }
        plStack_38 = param_2;
        puStack_30 = puVar5;
        FUN_1000ea0f0(aplStack_28,lVar1 + 8,&plStack_38,&puStack_30,*(undefined4 *)(lVar1 + 0x18));
      }
    }
  }
  return;
}

