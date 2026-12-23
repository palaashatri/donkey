// requested: add_func_ex
// resolved: add_func_ex @ 1002182b0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void add_func_ex(int *param_1)

{
  int iVar1;
  longlong *plVar2;
  char cVar3;
  byte bVar4;
  uint uVar5;
  uint uVar6;
  int iVar7;
  undefined4 uVar8;
  longlong lVar9;
  ulonglong uVar10;
  longlong lVar11;
  undefined4 *puVar12;
  undefined4 *puVar13;
  undefined *puVar14;
  undefined1 auStack_198 [32];
  undefined1 auStack_178 [8];
  undefined *puStack_170;
  ulonglong uStack_168;
  undefined8 uStack_160;
  undefined4 *puStack_158;
  ulonglong uStack_150;
  ulonglong uStack_148;
  ulonglong uStack_140;
  undefined *puStack_138;
  ulonglong uStack_130;
  undefined8 uStack_128;
  undefined4 uStack_120;
  undefined8 uStack_11c;
  undefined8 uStack_114;
  undefined8 uStack_10c;
  undefined8 uStack_104;
  undefined8 uStack_fc;
  undefined8 uStack_f4;
  undefined8 uStack_ec;
  undefined8 uStack_e4;
  undefined8 uStack_dc;
  undefined8 uStack_d4;
  undefined8 uStack_cc;
  undefined8 uStack_c4;
  undefined8 uStack_bc;
  undefined8 uStack_b4;
  undefined8 uStack_ac;
  undefined8 uStack_a4;
  undefined8 uStack_9c;
  undefined8 uStack_94;
  undefined8 uStack_8c;
  undefined8 uStack_84;
  undefined8 uStack_7c;
  undefined8 uStack_74;
  undefined8 uStack_6c;
  undefined8 uStack_64;
  undefined8 uStack_5c;
  undefined4 uStack_54;
  ulonglong uStack_48;
  
                    /* 0x2182b0  15  add_func_ex */
  plVar2 = *(longlong **)(lRam0000000101fc2c48 + 0x5a8);
  uStack_48 = _DAT_101f9c240 ^ (ulonglong)auStack_198;
  if (param_1 != (int *)0x0) {
    iVar1 = *param_1;
    lVar9 = FUN_10012d770(plVar2 + 0xa7,iVar1);
    if ((lVar9 == 0) ||
       (((*(uint *)(lVar9 + 8) >> 0xf & 1) != 0 &&
        (lVar9 = FUN_10012d770(plVar2 + 0xa7,*(undefined4 *)(lVar9 + 0x10)), lVar9 == 0)))) {
      uVar5 = FUN_10006bbf0(plVar2,iVar1,4);
      uVar10 = func_0x00010012b2c0();
      if ((uVar10 & 2) == 0) {
        cVar3 = FUN_1001d11d0(*plVar2,9);
        if ((cVar3 != '\0') && (cVar3 = is_spec_ea(iVar1), cVar3 != '\0')) {
          bVar4 = FUN_1001d11d0(*plVar2,9);
          param_1[1] = (uint)bVar4 + iVar1;
          if ((uVar5 & 0x600) != 0x600) {
            FUN_1000b3220(plVar2,iVar1,0);
            uVar5 = FUN_10006bbf0(plVar2,iVar1,4);
          }
        }
        if (((*(byte *)(param_1 + 2) & 4) != 0) ||
           (uVar6 = func_0x000100079bd0(*param_1), (uVar6 >> 10 & 1) != 0)) {
          *(ulonglong *)(param_1 + 2) = *(ulonglong *)(param_1 + 2) | 4;
          uVar6 = FUN_1001d11d0(*plVar2,10);
          if ((uVar6 >> 0x1a & 1) != 0) {
            *(ulonglong *)(param_1 + 2) = *(ulonglong *)(param_1 + 2) | 0x40;
          }
        }
        if (param_1[1] == -1) {
          if ((uVar5 & 0x600) == 0x600) {
            iVar7 = FUN_10006c030(plVar2,iVar1);
          }
          else {
            uStack_128 = 0xffffffffffffffff;
            uStack_120 = 0xffffffff;
            uStack_11c = 0;
            uStack_114 = 0;
            uStack_10c = 0;
            uStack_104 = 0;
            uStack_fc = 0;
            uStack_f4 = 0;
            uStack_ec = 0;
            uStack_e4 = 0;
            uStack_dc = 0;
            uStack_d4 = 0;
            uStack_cc = 0;
            uStack_c4 = 0;
            uStack_bc = 0;
            uStack_b4 = 0;
            uStack_ac = 0;
            uStack_a4 = 0;
            uStack_9c = 0;
            uStack_94 = 0;
            uStack_8c = 0;
            uStack_84 = 0;
            uStack_7c = 0;
            uStack_74 = 0;
            uStack_6c = 0;
            uStack_64 = 0;
            uStack_5c = 0;
            uStack_54 = 0;
            iVar7 = FUN_1000b3220(plVar2,iVar1,&uStack_128);
            if (iVar7 == 0) goto code_r0x00010020b31b;
            uVar5 = FUN_10006bbf0(plVar2,iVar1,4);
            iVar7 = iVar7 + iVar1;
          }
          param_1[1] = iVar7;
          iVar7 = FUN_10020c780(plVar2,param_1,0);
          if ((iVar7 == -1) && (iVar7 = FUN_10020e910(plVar2,param_1,1), iVar7 != 1))
          goto code_r0x00010020b31b;
        }
        else if (((uVar5 & 0x600) == 0x600) &&
                (iVar7 = FUN_10020c780(plVar2,param_1,0), iVar7 == -1)) {
          FUN_10020e910(plVar2,param_1,4);
        }
      }
      if ((param_1[1] != -1) &&
         (uVar6 = FUN_10006bbf0(plVar2,param_1[1],4), (uVar6 & 0x600) == 0x200)) {
        iVar7 = FUN_10006c030(plVar2,param_1[1]);
        param_1[1] = iVar7;
      }
      lVar9 = FUN_10012d770(plVar2 + 0x9e,iVar1);
      lVar11 = FUN_10012d770(plVar2 + 0x9e,param_1[1] + -1);
      if ((((lVar9 != 0) && (lVar9 == lVar11)) && ((uVar5 & 0x600) == 0x600)) &&
         (cVar3 = FUN_10012d2e0(plVar2 + 0xa7,param_1), cVar3 != '\0')) {
        FUN_100074c50(*plVar2,iVar1,0x10000000);
        FUN_10020b020(*(undefined8 *)(*plVar2 + 0x570),iVar1);
        puVar12 = (undefined4 *)FUN_1002108e0(plVar2,iVar1);
        uVar10 = func_0x00010012b2c0();
        if ((uVar10 & 2) == 0) {
          puStack_158 = puVar12;
          FUN_10012db80(*(longlong *)(lRam0000000101fc2c48 + 0x5a8) + 0x538,puVar12);
          iVar7 = FUN_100215dc0(plVar2,puVar12,0);
          if (iVar7 == 0) {
            FUN_100091a80(plVar2,0xffffffff,iVar1);
          }
          FUN_10020d440(*plVar2,puVar12,0xffffffff,0);
          puStack_170 = (undefined *)0x0;
          uStack_168 = 0;
          uStack_160 = 0;
          lVar9 = FUN_10006b150(plVar2,&puStack_170,iVar1,1);
          if (0 < lVar9) {
            puVar14 = &UNK_101974243;
            if (uStack_168 != 0) {
              puVar14 = puStack_170;
            }
            FUN_100130a80(plVar2 + 0xa7,puVar12,puVar14,1);
            FUN_1000748b0(plVar2,iVar1,&UNK_1019773c2,1);
          }
          FUN_100090150(plVar2,puVar12);
          FUN_10020db30(puVar12);
          if (puStack_170 != (undefined *)0x0) {
            uStack_168 = 0;
            func_0x0001003a0e10();
            puStack_170 = (undefined *)0x0;
            uStack_160 = 0;
          }
          FUN_10012e840(*(longlong *)(lRam0000000101fc2c48 + 0x5a8) + 0x538,puVar12);
          puVar12 = (undefined4 *)FUN_1002108e0(plVar2,iVar1);
        }
        if (puVar12 != (undefined4 *)0x0) {
          uVar10 = func_0x00010012b2c0();
          if ((uVar10 & 2) == 0) {
            puStack_158 = puVar12;
            FUN_10012db80(*(longlong *)(lRam0000000101fc2c48 + 0x5a8) + 0x538,puVar12);
            FUN_100213490(iVar1,puVar12[1]);
            puStack_170 = (undefined *)0x0;
            uStack_168 = 0;
            uStack_160 = 0;
            puVar13 = (undefined4 *)FUN_10012d770(plVar2 + 0xa7,iVar1);
            if ((((puVar13 != (undefined4 *)0x0) &&
                 ((((uint)puVar13[2] >> 0xf & 1) == 0 ||
                  (puVar13 = (undefined4 *)FUN_10012d770(plVar2 + 0xa7,puVar13[4]),
                  puVar13 != (undefined4 *)0x0)))) &&
                (lVar9 = get_ea_name(&puStack_170,*puVar13,0,0), 0 < lVar9)) &&
               (lVar9 = FUN_100148730(plVar2,1), lVar9 != 0)) {
              uVar8 = FUN_1000690b0(plVar2,*puVar12);
              uStack_130 = uStack_168 - 1;
              if (uStack_168 == 0) {
                uStack_130 = 0;
                puStack_138 = &UNK_101974243;
              }
              else {
                puStack_138 = puStack_170;
              }
              FUN_10014eb50(lVar9,&puStack_138,uVar8,auStack_178);
            }
            FUN_10006a710(0x20,puVar12);
            if ((puVar12[7] != 0) || (((uint)puVar12[2] >> 0xe & 1) != 0)) {
              cVar3 = func_0x0001000b2060(&puStack_138,*puVar12,1);
              while (cVar3 != '\0') {
                lVar9 = FUN_10012d770(plVar2 + 0xa7,(ulonglong)puStack_138 & 0xffffffff);
                if ((lVar9 != 0) &&
                   (((*(uint *)(lVar9 + 8) >> 0xf & 1) == 0 ||
                    (lVar9 = FUN_10012d770(plVar2 + 0xa7,*(undefined4 *)(lVar9 + 0x10)), lVar9 != 0)
                    ))) {
                  FUN_100215dc0(plVar2,lVar9,0);
                }
                cVar3 = func_0x0001000b20a0(&puStack_138);
              }
            }
            if (puStack_170 != (undefined *)0x0) {
              uStack_168 = 0;
              func_0x0001003a0e10();
              puStack_170 = (undefined *)0x0;
              uStack_160 = 0;
            }
            FUN_10012e840(*(longlong *)(lRam0000000101fc2c48 + 0x5a8) + 0x538,puVar12);
          }
          func_0x000100133db0(*plVar2,*puVar12);
          FUN_10010b520(1,1,*puVar12);
          puStack_138 = (undefined *)0x1;
          uStack_130 = 0;
          FUN_10039fbb0(&puStack_158,&puStack_138,0x3e);
          puStack_138 = (undefined *)0x1;
          uStack_130 = 0;
          FUN_10039fbb0(&uStack_148,&puStack_138,3);
          puStack_138 = (undefined *)0x1;
          uStack_130 = 0;
          FUN_10039fbb0(&puStack_170,&puStack_138,0x1b);
          puStack_138 = (undefined *)((ulonglong)puStack_158 | uStack_148 | (ulonglong)puStack_170);
          uStack_130 = uStack_150 | uStack_140 | uStack_168;
          func_0x000100273ad0(plVar2,&puStack_138,1);
        }
      }
    }
  }
code_r0x00010020b31b:
  FUN_1015e03c0(uStack_48 ^ (ulonglong)auStack_198);
  return;
}

