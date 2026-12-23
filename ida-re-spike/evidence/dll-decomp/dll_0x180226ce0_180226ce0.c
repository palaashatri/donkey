// requested: 0x180226ce0
// resolved: FUN_180226ce0 @ 180226ce0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_180226ce0(void)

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
  
  uStack_38 = _DAT_180336700 ^ (ulonglong)auStack_488;
  plStack_440 = (longlong *)func_0x0001802aa5c9(0x5a8);
  if (plStack_440 == (longlong *)0x0) {
    plVar9 = (longlong *)0x0;
  }
  else {
    plVar9 = (longlong *)FUN_1802255e0(plStack_440);
  }
  lVar12 = plVar9[0xe];
  lVar1 = plVar9[0x69];
  lVar2 = plVar9[1];
  plStack_440 = plVar9;
  if (*(int *)(lVar2 + 4) == *(int *)(lVar12 + 0x10)) {
    FUN_180229820(lVar1);
    lVar10 = _time64(0);
    if (((longlong)*(int *)(lVar1 + 0x50) != 0) && (*(int *)(lVar1 + 0x4c) == 0)) {
      lVar13 = *(int *)(lVar1 + 0x50) - lVar10;
      if (lVar13 < 1) {
        puStack_468 = (undefined *)0x18033634f;
        func_0x0001802aa809(auStack_438,0x400,&UNK_1802d6ee0,&UNK_1802d7020);
        iVar6 = _time64(0);
        iVar7 = func_0x0001802aae15(auStack_438,0,0,0);
        if (0x93a80 < iVar6 - iVar7) {
          puStack_460 = &UNK_1802d25d0;
          puStack_468 = &UNK_1802d7040;
          iVar6 = FUN_180226c10(&UNK_1802d25d0,&UNK_1802d72b4,&UNK_1802c1a39,1);
          puVar16 = &UNK_1802d7020;
code_r0x000180228018:
          puStack_468 = (undefined *)0x18033634f;
          func_0x0001802aa809(auStack_438,0x400,&UNK_1802d6ee0,puVar16);
          uVar11 = _time64(0);
          func_0x0001802aae15(auStack_438,1,uVar11,0);
          if (0 < iVar6) {
            (**(code **)callui_exref)(0x30,&UNK_1802d25d0);
          }
        }
      }
      else if (lVar13 < 0x278d00) {
        puStack_468 = (undefined *)0x18033634f;
        func_0x0001802aa809(auStack_438,0x400,&UNK_1802d6ee0,&UNK_1802d7138);
        iVar6 = _time64(0);
        iVar7 = func_0x0001802aae15(auStack_438,0,0,0);
        if (0x93a80 < iVar6 - iVar7) {
          puStack_460 = &UNK_1802d25d0;
          puStack_468 = &UNK_1802d7160;
          iVar6 = FUN_180226c10(&UNK_1802d25d0,&UNK_1802d72b4,&UNK_1802c1a39,1);
          puVar16 = &UNK_1802d7138;
          goto code_r0x000180228018;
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
            FUN_18024cc20(0xc7fb);
            pcVar3 = (code *)swi(3);
            (*pcVar3)();
            return;
          }
          pcVar3 = (code *)swi(3);
          (*pcVar3)();
          return;
        }
        cVar5 = func_0x0001802aa701(3,4);
        if (cVar5 == '\0') {
          bVar4 = func_0x0001802aa701(3,2);
          uVar8 = (bVar4 + 1) * 0x40;
        }
        else {
          uVar8 = 0x100;
        }
        if ((*(uint *)(lVar12 + 0x30) & uVar8) != 0) {
          plStack_440 = (longlong *)0x0;
          func_0x0001802aadeb(0x180336f34,plVar9);
          cVar5 = FUN_180228370(plVar9);
          if (cVar5 == '\0') {
            (**(code **)(*plVar9 + 8))(plVar9,1);
            func_0x0001802aadf1(uRam0000000180336f34);
            FUN_18000ef10(&UNK_1802d7320);
            if (alStack_458[0] != 0) {
              alStack_458[1] = 0;
              func_0x0001802aa5a5();
            }
          }
          else {
            func_0x0001802aade5(FUN_18022c890);
            if (alStack_458[0] != 0) {
              alStack_458[1] = 0;
              func_0x0001802aa5a5();
            }
          }
          goto code_r0x0001802282db;
        }
        puVar16 = *(undefined **)(lVar12 + 0x18);
        uVar8 = func_0x0001802aa6fb(3);
        if ((uVar8 & 6) == 0) {
          uVar14 = 0x10;
        }
        else {
          uVar14 = 0x40;
          if ((uVar8 & 6) == 2) {
            uVar14 = 0x20;
          }
        }
        uVar11 = func_0x0001802aae03(1);
        uVar11 = func_0x0001802aad79(uVar11);
        puStack_468 = puVar16;
        FUN_180007eb0(alStack_458,&UNK_1802d72f0,uVar11,uVar14);
      }
      else {
        puVar16 = *(undefined **)(lVar12 + 0x18);
        if (iVar6 == 0) {
          puVar15 = &UNK_1802d7008;
        }
        else if (iVar6 == 0xc) {
          puVar15 = &UNK_1802d6ff0;
        }
        else if (iVar6 == 0xd) {
          puVar15 = &UNK_1802d7000;
        }
        else if (iVar6 == 0xf) {
          puVar15 = &UNK_1802d6ff8;
        }
        else if (iVar6 == 0x3f) {
          puVar15 = &UNK_1802d700c;
        }
        else {
          puVar15 = &UNK_1802c7ae8;
        }
        uVar11 = func_0x0001802aae03(1);
        uVar11 = func_0x0001802aad79(uVar11);
        puStack_468 = puVar16;
        FUN_180007eb0(alStack_458,&UNK_1802d72b8,uVar11,puVar15);
      }
      lVar12 = FUN_1802273c0(lVar12,0);
      if (lVar12 != 0) {
        cVar5 = func_0x00018001c990(alStack_458);
        if (cVar5 == '\0') {
          uVar11 = func_0x000180016940(alStack_458);
          FUN_18000ef10(&UNK_1802ca5ac,uVar11);
        }
        func_0x0001802aadfd(1,1);
        func_0x0001802aad8b(1);
        pcVar3 = (code *)swi(3);
        (*pcVar3)();
        return;
      }
      if (alStack_458[0] != 0) {
        alStack_458[1] = 0;
        func_0x0001802aa5a5();
        alStack_458[0] = 0;
        alStack_458[2] = 0;
      }
    }
    else {
      puStack_460 = &UNK_1802d25d0;
      puStack_468 = &UNK_1802d7240;
      iVar6 = FUN_180226c10(&UNK_1802d25d0,&UNK_1802d72b4,&UNK_1802c1a39,1);
      if (0 < iVar6) {
        (**(code **)callui_exref)(0x30,&UNK_1802d25d0);
      }
    }
  }
  (**(code **)(*plVar9 + 8))(plVar9,1);
code_r0x0001802282db:
  FUN_1802ac120(uStack_38 ^ (ulonglong)auStack_488);
  return;
}

