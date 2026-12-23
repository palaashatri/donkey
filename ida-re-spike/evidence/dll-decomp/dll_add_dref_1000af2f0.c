// requested: add_dref
// resolved: add_dref @ 1000af2f0


undefined8 add_dref(ulonglong param_1,ulonglong param_2,uint param_3)

{
  longlong *plVar1;
  undefined8 *puVar2;
  code *pcVar3;
  char cVar4;
  undefined1 uVar5;
  int iVar6;
  uint uVar7;
  longlong *plVar8;
  ulonglong uVar9;
  longlong lVar10;
  ulonglong uVar11;
  undefined8 uVar12;
  uint uVar13;
  longlong *plVar14;
  byte bVar15;
  bool bVar16;
  byte abStackX_10 [8];
  ulonglong uStack_78;
  ulonglong uStack_70;
  undefined1 auStack_68 [56];
  undefined8 uStack_30;
  
                    /* 0xaf2f0  9  add_dref */
  puVar2 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  if ((debug & 1) != 0) {
    FUN_10004bc80(&UNK_1019959d0);
  }
  if ((param_1 != 0xffffffffffffffff) && (param_2 != 0xffffffffffffffff)) {
    bVar16 = false;
    bVar15 = (byte)param_3;
    if (param_1 == puVar2[0xe0]) {
      plVar1 = (longlong *)puVar2[0xe4];
      plVar8 = (longlong *)plVar1[1];
      cVar4 = *(char *)((longlong)plVar8 + 0x19);
      plVar14 = plVar1;
      while (cVar4 == '\0') {
        if ((ulonglong)plVar8[4] < param_2) {
          plVar8 = plVar8 + 2;
        }
        else {
          plVar14 = plVar8;
        }
        plVar8 = (longlong *)*plVar8;
        cVar4 = *(char *)((longlong)plVar8 + 0x19);
      }
      if (((*(char *)((longlong)plVar14 + 0x19) == '\0') && ((ulonglong)plVar14[4] <= param_2)) &&
         (plVar14 != plVar1)) {
        bVar16 = (*(byte *)(plVar14 + 5) & 0x1f) == (bVar15 & 0x1f);
        if (bVar16) {
          *(byte *)(plVar14 + 5) = bVar15 & 0x1f | 0x80;
        }
        else {
          FUN_10002abc0(puVar2 + 0xe4);
        }
      }
    }
    cVar4 = FUN_1000ad870(puVar2,param_1,param_3);
    if (cVar4 == '\0') {
      FUN_10004c210(&UNK_1019959f0,param_1,param_2);
      cVar4 = FUN_1001da1c0(*puVar2,0x2d,0x10);
      if (cVar4 != '\0') {
        if (under_debugger == '\0') {
          interr(0x54c);
          pcVar3 = (code *)swi(3);
          uVar12 = (*pcVar3)();
          return uVar12;
        }
        pcVar3 = (code *)swi(3);
        uVar12 = (*pcVar3)();
        return uVar12;
      }
    }
    else {
      if ((param_3 & 0x20) == 0) {
        uVar12 = FUN_10006ac40(puVar2,param_1);
        uVar9 = netnode_charval(uVar12,param_2,100);
        if ((uVar9 & 0x20) != 0) {
          return 0;
        }
      }
      uVar9 = func_0x000100131b40();
      if (((uVar9 & 3) != 0) && (uVar9 = func_0x000100131b40(), (uVar9 & 2) == 0)) {
        uStack_78 = 0;
        uStack_70 = 0;
        FUN_1001da150(*puVar2,0x1a,&uStack_78,0x10);
        if ((uStack_78 <= param_2) &&
           ((param_2 < uStack_70 && (iVar6 = FUN_100136960(puVar2,param_2), iVar6 == 7)))) {
          return 0;
        }
      }
      if ((bVar16) || (lVar10 = FUN_10004bce0(0x40,param_1,param_2,param_3), -1 < lVar10)) {
        abStackX_10[0] = bVar15;
        if (*(char *)((longlong)puVar2 + 0x731) != '\0') {
          uStack_78 = param_1;
          uStack_70 = param_2;
          FUN_1000ab0e0(puVar2 + 0xbc,&uStack_78,abStackX_10,0x19);
          uStack_78 = param_2;
          uStack_70 = param_1;
          FUN_1000ab0e0(puVar2 + 0xc5,&uStack_78,abStackX_10,0x1b);
          FUN_1000ac9c0(puVar2);
        }
        uVar9 = FUN_10006ac40(puVar2,param_1);
        uVar11 = FUN_10006ac40(puVar2,param_2);
        abStackX_10[0] = bVar15;
        uStack_78 = uVar9;
        func_0x0001003639d0(&uStack_78,*puVar2,uVar11,abStackX_10,1,100);
        abStackX_10[0] = bVar15;
        uStack_78 = uVar11;
        func_0x0001003639d0(&uStack_78,*puVar2,uVar9,abStackX_10,1,0x44);
        cVar4 = FUN_100070980(puVar2,param_2);
        if (cVar4 != '\0') {
          FUN_1000774d0(puVar2,param_2);
          uVar7 = FUN_10006d8f0(puVar2,param_2,4);
          uVar9 = param_2;
          if ((uVar7 & 0x600) == 0x200) {
            uVar9 = FUN_100075170(puVar2,param_2);
          }
          FUN_100094850(puVar2,param_1,uVar9);
        }
        cVar4 = FUN_100070980(puVar2,param_2);
        if (cVar4 != '\0') {
          if (pcRam0000000101fddab8 != (code *)0x0) {
            (*pcRam0000000101fddab8)(param_2,1);
          }
          uVar12 = FUN_100075170(puVar2,param_2);
          uVar9 = FUN_10006d8f0(puVar2,uVar12,4);
          if (((((uVar9 >> 0x1c & 1) != 0 && ((uint)uVar9 & 0x600) == 0x600) &&
               ((uVar9 >> 0xc & 1) == 0)) && (iVar6 = is_align_insn(uVar12), 0 < iVar6)) &&
             ((lVar10 = FUN_10013ab00(puVar2 + 0xb1,uVar12), lVar10 != 0 &&
              (iVar6 = FUN_10021b630(puVar2,lVar10,param_1), iVar6 < 0)))) {
            FUN_1002212c0(puVar2,uVar12,param_2);
          }
          if ((param_3 >> 8 & 1) == 0) {
            uVar7 = FUN_10006d8f0(puVar2,param_2,4);
            uVar13 = uVar7 & 0x600;
            uVar9 = param_2;
            if (uVar13 == 0x200) {
              uVar9 = FUN_100075170(puVar2,param_2);
              uVar7 = FUN_10006d8f0(puVar2,uVar9,4);
              uVar13 = uVar7 & 0x600;
            }
            if ((uVar13 == 0x400) && ((uVar7 & 0xf0000000) == 0xb0000000)) {
              uStack_30 = 0;
              FUN_100069bf0(puVar2,param_2,0,1,auStack_68);
              FUN_10011cef0(puVar2,uVar9,4);
            }
          }
          if ((bVar15 & 0x1f) == 1) {
            uVar9 = FUN_10006d8f0(puVar2,param_2,4);
            if (((uVar9 & 0x600) == 0) &&
               (uVar11 = FUN_1000ef5d0(puVar2,param_2,0x14), uVar11 != param_2)) {
              uVar5 = 1;
            }
            else {
              uVar5 = 0;
            }
            cVar4 = FUN_1000ac3e0(puVar2,param_1,param_2,uVar9,uVar5);
            if (cVar4 == '\0') {
              FUN_1000ae1e0(puVar2,param_2,uVar9,param_1);
            }
          }
        }
        return 1;
      }
    }
  }
  return 0;
}

