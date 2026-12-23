// requested: save_database
// resolved: save_database @ 10020b7f0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void save_database(undefined8 param_1,undefined4 param_2,longlong param_3,longlong param_4)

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
  uint uStack_104;
  ulonglong uStack_100;
  undefined4 uStack_f8;
  undefined8 uStack_f0;
  longlong lStack_e8;
  longlong lStack_e0;
  longlong lStack_d8;
  undefined1 auStack_c8 [128];
  ulonglong uStack_48;
  
                    /* 0x20b7f0  1584  save_database */
  uStack_48 = _DAT_101fb7140 ^ (ulonglong)auStack_138;
  uStack_100 = CONCAT44(uStack_100._4_4_,param_2);
  uStack_f0 = param_1;
  plVar7 = (longlong *)get_license_manager();
  pcVar3 = *(code **)(*plVar7 + 0x58);
  uVar8 = _time64(0);
  cVar6 = (*pcVar3)(plVar7,uVar8,&uStack_104);
  if (((cVar6 == '\0') || (uStack_104 - 1 < 5)) || (cVar6 = func_0x00010005ee00(), cVar6 != '\0')) {
    lVar13 = lRam0000000101fddb40;
    lVar4 = *(longlong *)(lRam0000000101fddb40 + 0x5e8);
    uStack_f8 = *(undefined4 *)(lVar4 + 0x104);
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
        func_0x0001015f0de4(lVar9,*(undefined8 *)(lVar4 + 0xd8),lVar5 * 8);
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
      if ((int)uStack_100 != 0) {
        uVar11 = uVar15 | 4;
        if ((uStack_100 & 4) == 0) {
          uVar11 = uVar15 & 0xfffffffb;
        }
        uVar12 = uVar11 | 8;
        if ((uStack_100 & 8) == 0) {
          uVar12 = uVar11 & 0xfffffff7;
        }
        if ((uStack_100 & 1) == 0) {
          uVar12 = uVar12 & 0xfffffffe;
        }
        else {
          uVar12 = uVar12 | 1;
        }
        *(uint *)(lVar13 + 0x48) = uVar12;
      }
      uStack_104 = uVar12 & 4;
      plVar7 = (longlong *)get_license_manager();
      pcVar3 = *(code **)(*plVar7 + 0x58);
      uVar8 = _time64(0);
      cVar6 = (*pcVar3)(plVar7,uVar8,&uStack_100);
      if ((((cVar6 == '\0') || ((int)uStack_100 - 1U < 5)) ||
          (cVar6 = func_0x00010005ee00(), cVar6 != '\0')) &&
         (lVar5 = lRam0000000101fddb40, cVar6 = func_0x000100365d50(lRam0000000101fddb40),
         cVar6 != '\0')) {
        FUN_10004bc80(&UNK_1019acb90);
        cVar6 = func_0x0001003b6bc0();
        if (cVar6 == '\0') {
          FUN_10006c290(lVar5);
          FUN_1002b2450(lVar5);
          FUN_1001d4e60(lVar5);
        }
        if (_errorexit == 0) {
          (*_callui)(0xc);
        }
        FUN_1001da390(lVar5);
        uStack_100 = *(ulonglong *)(*(longlong *)(lVar5 + 0x668) + 0x7a8);
        uStack_118 = 0x41;
        netnode_supset(*(undefined8 *)(*(longlong *)(lVar5 + 0x668) + 0x7a0),0xffffffffffffffff,
                       &uStack_100,8);
        iVar1 = *(int *)(lVar5 + 0x50);
        iVar2 = *(int *)(lVar5 + 0x4c);
        lVar10 = func_0x000100057a50();
        FUN_1001dea50(lVar5,0x5a,((longlong)iVar1 - (longlong)iVar2) + lVar10);
        FUN_1001dea50(lVar5,0x5b,(longlong)(*(int *)(lVar5 + 0x54) + 1));
        FUN_10036a9f0(lVar5);
        FUN_10004bc80(&UNK_1019acbb4);
      }
      func_0x00010036a9c0(lVar13,0);
      uVar8 = uStack_f0;
      cVar6 = cStack_108;
      cStack_108 = FUN_1002081e0(*(undefined8 *)(lVar13 + 0x5e8),uStack_f0,(byte)uVar12 & 1,
                                 cStack_108);
      func_0x00010036a9c0(lVar13,1);
      if (cVar6 == '\0') {
        (*_callui)(0xd,uVar8);
      }
      if (uStack_104 != 0) {
        if ((*(byte *)(lVar13 + 0x48) & 4) == 0) {
          uVar15 = uVar15 & 0xfffffffb;
        }
        else {
          uVar15 = uVar15 | 4;
        }
      }
      *(uint *)(lVar13 + 0x48) = uVar15;
      if (cVar6 != '\0') {
        *(undefined4 *)(lVar4 + 0x104) = uStack_f8;
        uVar8 = 0;
        lVar13 = 0;
        if (lVar14 != 0) {
          uVar8 = qalloc_or_throw(lVar14 * 8);
          func_0x0001015f0de4(uVar8,lVar9,lVar14 * 8);
          lVar13 = lVar14;
        }
        if (*(longlong *)(lVar4 + 0xd8) != 0) {
          *(undefined8 *)(lVar4 + 0xe0) = 0;
          func_0x0001003afc60();
        }
        *(undefined8 *)(lVar4 + 0xd8) = uVar8;
        *(longlong *)(lVar4 + 0xe0) = lVar13;
        *(longlong *)(lVar4 + 0xe8) = lVar13;
        qstrncpy(lVar4 + 0x58,auStack_c8,0x80);
      }
    }
    if (lVar9 != 0) {
      func_0x0001003afc60(lVar9);
    }
  }
  FUN_1015efaf0(uStack_48 ^ (ulonglong)auStack_138);
  return;
}

