// requested: 0x180227e60
// resolved: FUN_180227e60 @ 180227e60


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_180227e60(void)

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
  
  uStack_38 = _DAT_18034aec0 ^ (ulonglong)auStack_488;
  plStack_440 = (longlong *)func_0x0001802bcb49(0x5a8);
  if (plStack_440 == (longlong *)0x0) {
    plVar9 = (longlong *)0x0;
  }
  else {
    plVar9 = (longlong *)FUN_180226760(plStack_440);
  }
  lVar12 = plVar9[0xe];
  lVar1 = plVar9[0x69];
  lVar2 = plVar9[1];
  plStack_440 = plVar9;
  if (*(int *)(lVar2 + 4) == *(int *)(lVar12 + 0x10)) {
    FUN_18022a9a0(lVar1);
    lVar10 = _time64(0);
    if (((longlong)*(int *)(lVar1 + 0x50) != 0) && (*(int *)(lVar1 + 0x4c) == 0)) {
      lVar13 = *(int *)(lVar1 + 0x50) - lVar10;
      if (lVar13 < 1) {
        puStack_468 = (undefined *)0x18034934f;
        func_0x0001802bcd89(auStack_438,0x400,&UNK_1802e90b0,&UNK_1802e91f0);
        iVar6 = _time64(0);
        iVar7 = func_0x0001802bd38f(auStack_438,0,0,0);
        if (0x93a80 < iVar6 - iVar7) {
          puStack_460 = &UNK_1802e47a0;
          puStack_468 = &UNK_1802e9210;
          iVar6 = FUN_180227d90(&UNK_1802e47a0,&UNK_1802e9484,&UNK_1802d3af9,1);
          puVar16 = &UNK_1802e91f0;
code_r0x000180229198:
          puStack_468 = (undefined *)0x18034934f;
          func_0x0001802bcd89(auStack_438,0x400,&UNK_1802e90b0,puVar16);
          uVar11 = _time64(0);
          func_0x0001802bd38f(auStack_438,1,uVar11,0);
          if (0 < iVar6) {
            (**(code **)callui_exref)(0x30,&UNK_1802e47a0);
          }
        }
      }
      else if (lVar13 < 0x278d00) {
        puStack_468 = (undefined *)0x18034934f;
        func_0x0001802bcd89(auStack_438,0x400,&UNK_1802e90b0,&UNK_1802e9308);
        iVar6 = _time64(0);
        iVar7 = func_0x0001802bd38f(auStack_438,0,0,0);
        if (0x93a80 < iVar6 - iVar7) {
          puStack_460 = &UNK_1802e47a0;
          puStack_468 = &UNK_1802e9330;
          iVar6 = FUN_180227d90(&UNK_1802e47a0,&UNK_1802e9484,&UNK_1802d3af9,1);
          puVar16 = &UNK_1802e9308;
          goto code_r0x000180229198;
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
            FUN_18024dda0(0xc7fb);
            pcVar3 = (code *)swi(3);
            (*pcVar3)();
            return;
          }
          pcVar3 = (code *)swi(3);
          (*pcVar3)();
          return;
        }
        cVar5 = func_0x0001802bcc81(3,4);
        if (cVar5 == '\0') {
          bVar4 = func_0x0001802bcc81(3,2);
          uVar8 = (bVar4 + 1) * 0x40;
        }
        else {
          uVar8 = 0x100;
        }
        if ((*(uint *)(lVar12 + 0x30) & uVar8) != 0) {
          plStack_440 = (longlong *)0x0;
          func_0x0001802bd365(0x18034b6f4,plVar9);
          cVar5 = FUN_1802294f0(plVar9);
          if (cVar5 == '\0') {
            (**(code **)(*plVar9 + 8))(plVar9,1);
            func_0x0001802bd36b(uRam000000018034b6f4);
            FUN_18000eef0(&UNK_1802e94f0);
            if (alStack_458[0] != 0) {
              alStack_458[1] = 0;
              func_0x0001802bcb25();
            }
          }
          else {
            func_0x0001802bd35f(FUN_18022da10);
            if (alStack_458[0] != 0) {
              alStack_458[1] = 0;
              func_0x0001802bcb25();
            }
          }
          goto code_r0x00018022945b;
        }
        puVar16 = *(undefined **)(lVar12 + 0x18);
        uVar8 = func_0x0001802bcc7b(3);
        if ((uVar8 & 6) == 0) {
          uVar14 = 0x10;
        }
        else {
          uVar14 = 0x40;
          if ((uVar8 & 6) == 2) {
            uVar14 = 0x20;
          }
        }
        uVar11 = func_0x0001802bd37d(1);
        uVar11 = func_0x0001802bd2f3(uVar11);
        puStack_468 = puVar16;
        FUN_180007e90(alStack_458,&UNK_1802e94c0,uVar11,uVar14);
      }
      else {
        puVar16 = *(undefined **)(lVar12 + 0x18);
        if (iVar6 == 0) {
          puVar15 = &UNK_1802e91d8;
        }
        else if (iVar6 == 0xc) {
          puVar15 = &UNK_1802e91c0;
        }
        else if (iVar6 == 0xd) {
          puVar15 = &UNK_1802e91d0;
        }
        else if (iVar6 == 0xf) {
          puVar15 = &UNK_1802e91c8;
        }
        else if (iVar6 == 0x3f) {
          puVar15 = &UNK_1802e91dc;
        }
        else {
          puVar15 = &UNK_1802d9ba8;
        }
        uVar11 = func_0x0001802bd37d(1);
        uVar11 = func_0x0001802bd2f3(uVar11);
        puStack_468 = puVar16;
        FUN_180007e90(alStack_458,&UNK_1802e9488,uVar11,puVar15);
      }
      lVar12 = FUN_180228540(lVar12,0);
      if (lVar12 != 0) {
        cVar5 = func_0x00018001ca50(alStack_458);
        if (cVar5 == '\0') {
          uVar11 = func_0x000180016a00(alStack_458);
          FUN_18000eef0(&UNK_1802dc6a4,uVar11);
        }
        func_0x0001802bd377(1,1);
        func_0x0001802bd305(1);
        pcVar3 = (code *)swi(3);
        (*pcVar3)();
        return;
      }
      if (alStack_458[0] != 0) {
        alStack_458[1] = 0;
        func_0x0001802bcb25();
        alStack_458[0] = 0;
        alStack_458[2] = 0;
      }
    }
    else {
      puStack_460 = &UNK_1802e47a0;
      puStack_468 = &UNK_1802e9410;
      iVar6 = FUN_180227d90(&UNK_1802e47a0,&UNK_1802e9484,&UNK_1802d3af9,1);
      if (0 < iVar6) {
        (**(code **)callui_exref)(0x30,&UNK_1802e47a0);
      }
    }
  }
  (**(code **)(*plVar9 + 8))(plVar9,1);
code_r0x00018022945b:
  FUN_1802be720(uStack_38 ^ (ulonglong)auStack_488);
  return;
}

