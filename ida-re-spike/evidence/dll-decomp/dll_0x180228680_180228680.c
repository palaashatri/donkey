// requested: 0x180228680
// resolved: FUN_180228680 @ 180228680


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_180228680(void)

{
  longlong lVar1;
  longlong lVar2;
  code *pcVar3;
  byte bVar4;
  char cVar5;
  int iVar6;
  int iVar7;
  uint uVar8;
  longlong *plVar9;
  longlong lVar10;
  undefined8 uVar11;
  longlong lVar12;
  longlong lVar13;
  undefined4 uVar14;
  undefined *puVar15;
  undefined *puVar16;
  undefined1 auStack_488 [32];
  undefined *puStack_468;
  undefined *puStack_460;
  longlong alStack_458 [3];
  longlong *plStack_440;
  undefined1 auStack_438 [1024];
  ulonglong uStack_38;
  
  uStack_38 = _DAT_18034b700 ^ (ulonglong)auStack_488;
  plStack_440 = (longlong *)func_0x0001802bbb59(0x5a8);
  if (plStack_440 == (longlong *)0x0) {
    plVar9 = (longlong *)0x0;
  }
  else {
    plVar9 = (longlong *)FUN_180226f80(plStack_440);
  }
  lVar12 = plVar9[0xe];
  lVar1 = plVar9[0x69];
  lVar2 = plVar9[1];
  plStack_440 = plVar9;
  if (*(int *)(lVar2 + 4) == *(int *)(lVar12 + 0x10)) {
    FUN_18022b230(lVar1);
    lVar10 = _time64(0);
    if (((longlong)*(int *)(lVar1 + 0x50) != 0) && (*(int *)(lVar1 + 0x4c) == 0)) {
      lVar13 = *(int *)(lVar1 + 0x50) - lVar10;
      if (lVar13 < 1) {
        puStack_468 = (undefined *)0x18034b34f;
        func_0x0001802bbd99(auStack_438,0x400,&UNK_1802e7ff0,&UNK_1802e8130);
        iVar6 = _time64(0);
        iVar7 = func_0x0001802bc3a5(auStack_438,0,0,0);
        if (0x93a80 < iVar6 - iVar7) {
          puStack_460 = &UNK_1802e36e0;
          puStack_468 = &UNK_1802e8150;
          iVar6 = FUN_1802285b0(&UNK_1802e36e0,&UNK_1802e83c4,&UNK_1802d2a39,1);
          puVar16 = &UNK_1802e8130;
code_r0x000180229a28:
          puStack_468 = (undefined *)0x18034b34f;
          func_0x0001802bbd99(auStack_438,0x400,&UNK_1802e7ff0,puVar16);
          uVar11 = _time64(0);
          func_0x0001802bc3a5(auStack_438,1,uVar11,0);
          if (0 < iVar6) {
            (**(code **)callui_exref)(0x30,&UNK_1802e36e0);
          }
        }
      }
      else if (lVar13 < 0x278d00) {
        puStack_468 = (undefined *)0x18034b34f;
        func_0x0001802bbd99(auStack_438,0x400,&UNK_1802e7ff0,&UNK_1802e8248);
        iVar6 = _time64(0);
        iVar7 = func_0x0001802bc3a5(auStack_438,0,0,0);
        if (0x93a80 < iVar6 - iVar7) {
          puStack_460 = &UNK_1802e36e0;
          puStack_468 = &UNK_1802e8270;
          iVar6 = FUN_1802285b0(&UNK_1802e36e0,&UNK_1802e83c4,&UNK_1802d2a39,1);
          puVar16 = &UNK_1802e8248;
          goto code_r0x000180229a28;
        }
      }
    }
    if ((*(int *)(lVar1 + 0x4c) == 0) || (lVar10 < *(int *)(lVar1 + 0x4c))) {
      alStack_458[0] = 0;
      alStack_458[1] = 0;
      alStack_458[2] = 0;
      iVar6 = *(int *)(lVar2 + 4);
      if (iVar6 == *(int *)(lVar12 + 0x10)) {
        if ((*(uint *)(lVar12 + 0x30) & 0x180) == 0) {
          if (*under_debugger_exref == (code)0x0) {
            FUN_18024e670(0xc7fb);
            pcVar3 = (code *)swi(3);
            (*pcVar3)();
            return;
          }
          pcVar3 = (code *)swi(3);
          (*pcVar3)();
          return;
        }
        cVar5 = func_0x0001802bbc91(3,4);
        if (cVar5 == '\0') {
          bVar4 = func_0x0001802bbc91(3,2);
          uVar8 = (bVar4 + 1) * 0x40;
        }
        else {
          uVar8 = 0x100;
        }
        if ((*(uint *)(lVar12 + 0x30) & uVar8) != 0) {
          plStack_440 = (longlong *)0x0;
          func_0x0001802bc37b(0x18034bf34,plVar9);
          cVar5 = FUN_180229d80(plVar9);
          if (cVar5 == '\0') {
            (**(code **)(*plVar9 + 8))(plVar9,1);
            func_0x0001802bc381(uRam000000018034bf34);
            FUN_18000ef20(&UNK_1802e8430);
            if (alStack_458[0] != 0) {
              alStack_458[1] = 0;
              func_0x0001802bbb35();
            }
          }
          else {
            func_0x0001802bc375(FUN_18022e2e0);
            if (alStack_458[0] != 0) {
              alStack_458[1] = 0;
              func_0x0001802bbb35();
            }
          }
          goto code_r0x000180229ceb;
        }
        puVar16 = *(undefined **)(lVar12 + 0x18);
        uVar8 = func_0x0001802bbc8b(3);
        if ((uVar8 & 6) == 0) {
          uVar14 = 0x10;
        }
        else {
          uVar14 = 0x40;
          if ((uVar8 & 6) == 2) {
            uVar14 = 0x20;
          }
        }
        uVar11 = func_0x0001802bc393(1);
        uVar11 = func_0x0001802bc309(uVar11);
        puStack_468 = puVar16;
        FUN_180007ec0(alStack_458,&UNK_1802e8400,uVar11,uVar14);
      }
      else {
        puVar16 = *(undefined **)(lVar12 + 0x18);
        if (iVar6 == 0) {
          puVar15 = &UNK_1802e8118;
        }
        else if (iVar6 == 0xc) {
          puVar15 = &UNK_1802e8100;
        }
        else if (iVar6 == 0xd) {
          puVar15 = &UNK_1802e8110;
        }
        else if (iVar6 == 0xf) {
          puVar15 = &UNK_1802e8108;
        }
        else if (iVar6 == 0x3f) {
          puVar15 = &UNK_1802e811c;
        }
        else {
          puVar15 = &UNK_1802d8ae8;
        }
        uVar11 = func_0x0001802bc393(1);
        uVar11 = func_0x0001802bc309(uVar11);
        puStack_468 = puVar16;
        FUN_180007ec0(alStack_458,&UNK_1802e83c8,uVar11,puVar15);
      }
      lVar12 = FUN_180228dd0(lVar12,0);
      if (lVar12 != 0) {
        cVar5 = func_0x00018001c9a0(alStack_458);
        if (cVar5 == '\0') {
          uVar11 = func_0x000180016950(alStack_458);
          FUN_18000ef20(&UNK_1802db5e4,uVar11);
        }
        func_0x0001802bc38d(1,1);
        func_0x0001802bc31b(1);
        pcVar3 = (code *)swi(3);
        (*pcVar3)();
        return;
      }
      if (alStack_458[0] != 0) {
        alStack_458[1] = 0;
        func_0x0001802bbb35();
        alStack_458[0] = 0;
        alStack_458[2] = 0;
      }
    }
    else {
      puStack_460 = &UNK_1802e36e0;
      puStack_468 = &UNK_1802e8350;
      iVar6 = FUN_1802285b0(&UNK_1802e36e0,&UNK_1802e83c4,&UNK_1802d2a39,1);
      if (0 < iVar6) {
        (**(code **)callui_exref)(0x30,&UNK_1802e36e0);
      }
    }
  }
  (**(code **)(*plVar9 + 8))(plVar9,1);
code_r0x000180229ceb:
  FUN_1802bd6c0(uStack_38 ^ (ulonglong)auStack_488);
  return;
}

