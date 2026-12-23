// requested: append_to_flowchart
// resolved: append_to_flowchart @ 10024b500


ulonglong append_to_flowchart(longlong *param_1,ulonglong param_2,ulonglong param_3)

{
  char cVar1;
  undefined8 uVar2;
  code *pcVar3;
  longlong *plVar4;
  longlong *plVar5;
  int iVar6;
  longlong *plVar7;
  undefined8 *puVar8;
  longlong *plVar9;
  ulonglong uVar10;
  longlong lVar11;
  int iVar12;
  byte bVar13;
  longlong *plStack_a8;
  longlong lStack_a0;
  longlong **pplStack_98;
  undefined8 uStack_90;
  longlong *plStack_88;
  uint uStack_80;
  longlong lStack_68;
  undefined4 uStack_60;
  ulonglong uStack_58;
  ulonglong uStack_50;
  ulonglong uStack_48;
  
                    /* 0x24b500  52  append_to_flowchart */
  uVar2 = *(undefined8 *)(lRam0000000101fddb40 + 0x668);
  *(uint *)(param_1 + 8) = *(uint *)(param_1 + 8) | 8;
  plStack_a8 = (longlong *)0x0;
  lStack_a0 = 0;
  plStack_a8 = (longlong *)FUN_1015ef998(0x30);
  *plStack_a8 = (longlong)plStack_a8;
  plStack_a8[1] = (longlong)plStack_a8;
  plStack_a8[2] = (longlong)plStack_a8;
  *(undefined2 *)(plStack_a8 + 3) = 0x101;
  iVar12 = 0;
  iVar6 = (**(code **)(*param_1 + 0x30))(param_1);
  if (0 < iVar6) {
    lVar11 = 0;
    do {
      plVar5 = plStack_a8;
      uVar10 = *(ulonglong *)(lVar11 + param_1[9]);
      if ((uVar10 < param_3) && (param_2 < *(ulonglong *)(lVar11 + 8 + param_1[9]))) {
        bVar13 = 0;
        goto code_r0x000100246582;
      }
      plVar7 = (longlong *)plStack_a8[1];
      uStack_80 = 0;
      cVar1 = *(char *)((longlong)plVar7 + 0x19);
      plStack_88 = plVar7;
      plVar9 = plStack_a8;
      while (plVar4 = plVar7, cVar1 == '\0') {
        if (uVar10 <= (ulonglong)plVar4[4]) {
          plVar7 = plVar4;
          plVar9 = plVar4;
        }
        else {
          plVar7 = plVar4 + 2;
        }
        uStack_80 = (uint)(uVar10 <= (ulonglong)plVar4[4]);
        cVar1 = *(char *)(*plVar7 + 0x19);
        plVar7 = (longlong *)*plVar7;
        plStack_88 = plVar4;
      }
      if ((*(char *)((longlong)plVar9 + 0x19) != '\0') || (uVar10 < (ulonglong)plVar9[4])) {
        if (lStack_a0 == 0x555555555555555) {
          FUN_10002b360();
          pcVar3 = (code *)swi(3);
          uVar10 = (*pcVar3)();
          return uVar10;
        }
        pplStack_98 = &plStack_a8;
        uStack_90 = 0;
        puVar8 = (undefined8 *)FUN_1015ef998(0x30);
        puVar8[4] = uVar10;
        *(undefined4 *)(puVar8 + 5) = 0;
        *puVar8 = plVar5;
        puVar8[1] = plVar5;
        puVar8[2] = plVar5;
        *(undefined2 *)(puVar8 + 3) = 0;
        uStack_90 = 0;
        plVar9 = (longlong *)func_0x00010002b020(&plStack_a8,&plStack_88,puVar8);
      }
      *(int *)(plVar9 + 5) = iVar12;
      iVar12 = iVar12 + 1;
      lVar11 = lVar11 + 0x40;
      iVar6 = (**(code **)(*param_1 + 0x30))(param_1);
    } while (iVar12 < iVar6);
  }
  lStack_68 = 0;
  uStack_60 = 0xffffffff;
  bVar13 = param_2 < param_3;
  uStack_58 = param_2;
  uStack_50 = param_3;
  uStack_48 = param_2;
  if (param_2 < param_3) {
    bVar13 = FUN_100246750(uVar2,param_1,&lStack_68,&plStack_a8,1);
  }
  if (lStack_68 != 0) {
    func_0x0001002242a0(lStack_68,0);
  }
code_r0x000100246582:
  cVar1 = *(char *)(plStack_a8[1] + 0x19);
  plVar5 = (longlong *)plStack_a8[1];
  while (cVar1 == '\0') {
    FUN_10002a4c0(&plStack_a8,&plStack_a8,plVar5[2]);
    plVar7 = (longlong *)*plVar5;
    func_0x0001015ef9d4(plVar5,0x30);
    plVar5 = plVar7;
    cVar1 = *(char *)((longlong)plVar7 + 0x19);
  }
  func_0x0001015ef9d4(plStack_a8,0x30);
  return (ulonglong)bVar13;
}

