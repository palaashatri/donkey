// requested: save_database
// resolved: save_database @ 100201820


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void save_database(undefined8 param_1,uint param_2,longlong param_3,longlong param_4)

{
  int iVar1;
  int iVar2;
  code *pcVar3;
  longlong lVar4;
  longlong lVar5;
  char cVar6;
  longlong *plVar7;
  undefined8 uVar8;
  longlong lVar9;
  longlong lVar10;
  uint uVar11;
  uint uVar12;
  longlong lVar13;
  longlong lVar14;
  uint uVar15;
  undefined1 auStack_138 [32];
  undefined4 uStack_118;
  char cStack_108;
  uint auStack_100 [2];
  uint uStack_f8;
  undefined4 uStack_f4;
  undefined8 uStack_f0;
  longlong lStack_e8;
  longlong lStack_e0;
  longlong lStack_d8;
  undefined1 auStack_c8 [128];
  ulonglong uStack_48;
  
                    /* 0x201820  1583  save_database */
  uStack_48 = _DAT_101f9c240 ^ (ulonglong)auStack_138;
  auStack_100[0] = param_2;
  uStack_f0 = param_1;
  plVar7 = (longlong *)get_license_manager();
  pcVar3 = *(code **)(*plVar7 + 0x58);
  uVar8 = _time64(0);
  cVar6 = (*pcVar3)(plVar7,uVar8,&uStack_f8);
  if (((cVar6 == '\0') || (uStack_f8 - 1 < 5)) || (cVar6 = func_0x00010005d750(), cVar6 != '\0')) {
    lVar13 = lRam0000000101fc2c48;
    lVar4 = *(longlong *)(lRam0000000101fc2c48 + 0x528);
    uStack_f4 = *(undefined4 *)(lVar4 + 0x104);
    lVar9 = 0;
    lStack_e8 = 0;
    lVar14 = 0;
    lStack_e0 = 0;
    lStack_d8 = 0;
    if ((param_4 == 0) || (param_3 == 0)) {
      cStack_108 = '\0';
    }
    else {
      cStack_108 = '\x01';
      lVar5 = *(longlong *)(lVar4 + 0xe0);
      if (lVar5 != 0) {
        lVar9 = qalloc_or_throw(lVar5 * 8);
        func_0x0001015e16b4(lVar9,*(undefined8 *)(lVar4 + 0xd8),lVar5 * 8);
        lVar14 = lVar5;
      }
      lStack_e8 = lVar9;
      lStack_e0 = lVar14;
      lStack_d8 = lVar14;
      qstrncpy(auStack_c8,lVar4 + 0x58,0x80);
    }
    cVar6 = update_snapshot_attributes(0,param_3,param_4,7);
    if (cVar6 != '\0') {
      uVar15 = *(uint *)(lVar13 + 0x48);
      uVar12 = uVar15;
      if (auStack_100[0] != 0) {
        uVar11 = uVar15 | 4;
        if ((auStack_100[0] & 4) == 0) {
          uVar11 = uVar15 & 0xfffffffb;
        }
        uVar12 = uVar11 | 8;
        if ((auStack_100[0] & 8) == 0) {
          uVar12 = uVar11 & 0xfffffff7;
        }
        if ((auStack_100[0] & 1) == 0) {
          uVar12 = uVar12 & 0xfffffffe;
        }
        else {
          uVar12 = uVar12 | 1;
        }
        *(uint *)(lVar13 + 0x48) = uVar12;
      }
      uStack_f8 = uVar12 & 4;
      plVar7 = (longlong *)get_license_manager();
      pcVar3 = *(code **)(*plVar7 + 0x58);
      uVar8 = _time64(0);
      cVar6 = (*pcVar3)(plVar7,uVar8,auStack_100);
      if ((((cVar6 == '\0') || (auStack_100[0] - 1 < 5)) ||
          (cVar6 = func_0x00010005d750(), cVar6 != '\0')) &&
         (lVar5 = lRam0000000101fc2c48, cVar6 = func_0x000100357540(lRam0000000101fc2c48),
         cVar6 != '\0')) {
        FUN_10004b3f0(&UNK_101994110);
        FUN_10006a630(lVar5);
        FUN_1002a5070(lVar5);
        FUN_1001cc270(lVar5);
        if (_errorexit == 0) {
          (*_callui)(0xc);
        }
        FUN_1001d14f0(lVar5);
        auStack_100[0] = *(uint *)(*(longlong *)(lVar5 + 0x5a8) + 0x748);
        uStack_118 = 0x41;
        netnode_supset(*(undefined4 *)(*(longlong *)(lVar5 + 0x5a8) + 0x744),0xffffffff,auStack_100,
                       4);
        iVar1 = *(int *)(lVar5 + 0x50);
        iVar2 = *(int *)(lVar5 + 0x4c);
        lVar10 = func_0x000100056440();
        FUN_1001d5b60(lVar5,0x5a,((longlong)iVar1 - (longlong)iVar2) + lVar10);
        FUN_1001d5b60(lVar5,0x5b,(longlong)(*(int *)(lVar5 + 0x54) + 1));
        FUN_10035bd40(lVar5);
        FUN_10004b3f0(&UNK_101994134);
      }
      func_0x00010035bd10(lVar13,0);
      uVar8 = uStack_f0;
      cVar6 = cStack_108;
      cStack_108 = FUN_1001fe470(*(undefined8 *)(lVar13 + 0x528),uStack_f0,(byte)uVar12 & 1,
                                 cStack_108);
      func_0x00010035bd10(lVar13,1);
      if (cVar6 == '\0') {
        (*_callui)(0xd,uVar8);
      }
      if (uStack_f8 != 0) {
        if ((*(byte *)(lVar13 + 0x48) & 4) == 0) {
          uVar15 = uVar15 & 0xfffffffb;
        }
        else {
          uVar15 = uVar15 | 4;
        }
      }
      *(uint *)(lVar13 + 0x48) = uVar15;
      if (cVar6 != '\0') {
        *(undefined4 *)(lVar4 + 0x104) = uStack_f4;
        uVar8 = 0;
        lVar13 = 0;
        if (lVar14 != 0) {
          uVar8 = qalloc_or_throw(lVar14 * 8);
          func_0x0001015e16b4(uVar8,lVar9,lVar14 * 8);
          lVar13 = lVar14;
        }
        if (*(longlong *)(lVar4 + 0xd8) != 0) {
          *(undefined8 *)(lVar4 + 0xe0) = 0;
          func_0x0001003a0e10();
        }
        *(undefined8 *)(lVar4 + 0xd8) = uVar8;
        *(longlong *)(lVar4 + 0xe0) = lVar13;
        *(longlong *)(lVar4 + 0xe8) = lVar13;
        qstrncpy(lVar4 + 0x58,auStack_c8,0x80);
      }
    }
    if (lVar9 != 0) {
      func_0x0001003a0e10(lVar9);
    }
  }
  FUN_1015e03c0(uStack_48 ^ (ulonglong)auStack_138);
  return;
}

