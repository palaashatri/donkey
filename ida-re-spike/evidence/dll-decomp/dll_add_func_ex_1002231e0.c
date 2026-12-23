// requested: add_func_ex
// resolved: add_func_ex @ 1002231e0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void add_func_ex(longlong *param_1)

{
  longlong *plVar1;
  char cVar2;
  byte bVar3;
  uint uVar4;
  uint uVar5;
  int iVar6;
  longlong lVar7;
  ulonglong uVar8;
  longlong lVar9;
  undefined8 *puVar10;
  undefined8 *puVar11;
  longlong lVar12;
  undefined8 uVar13;
  undefined *puVar14;
  undefined1 auStack_238 [32];
  undefined1 auStack_218 [8];
  undefined *puStack_210;
  ulonglong uStack_208;
  undefined8 uStack_200;
  undefined *puStack_1f8;
  ulonglong uStack_1f0;
  undefined8 *puStack_1e8;
  ulonglong uStack_1e0;
  ulonglong uStack_1d8;
  ulonglong uStack_1d0;
  undefined1 auStack_1b8 [368];
  ulonglong uStack_48;
  
                    /* 0x2231e0  15  add_func_ex */
  plVar1 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  uStack_48 = _DAT_101fb7140 ^ (ulonglong)auStack_238;
  if (param_1 != (longlong *)0x0) {
    lVar12 = *param_1;
    lVar7 = FUN_10013ab00(plVar1 + 0xb1,lVar12);
    if ((lVar7 == 0) ||
       (((*(uint *)(lVar7 + 0x10) >> 0xf & 1) != 0 &&
        (lVar7 = FUN_10013ab00(plVar1 + 0xb1,*(undefined8 *)(lVar7 + 0x18)), lVar7 == 0)))) {
      uVar4 = FUN_10006d8f0(plVar1,lVar12,4);
      uVar8 = func_0x000100131b40();
      if ((uVar8 & 2) == 0) {
        cVar2 = FUN_1001da070(*plVar1,9);
        if ((cVar2 != '\0') && (cVar2 = is_spec_ea(lVar12), cVar2 != '\0')) {
          bVar3 = FUN_1001da070(*plVar1,9);
          param_1[1] = (ulonglong)bVar3 + lVar12;
          if ((uVar4 & 0x600) != 0x600) {
            FUN_1000b6a80(plVar1,lVar12,0);
            uVar4 = FUN_10006d8f0(plVar1,lVar12,4);
          }
        }
        if (((*(byte *)(param_1 + 2) & 4) != 0) ||
           (uVar5 = func_0x00010007c440(*param_1), (uVar5 >> 10 & 1) != 0)) {
          param_1[2] = param_1[2] | 4;
          uVar5 = FUN_1001da070(*plVar1,10);
          if ((uVar5 >> 0x1a & 1) != 0) {
            param_1[2] = param_1[2] | 0x40;
          }
        }
        if (param_1[1] == -1) {
          if ((uVar4 & 0x600) == 0x600) {
            lVar7 = FUN_10006dd90(plVar1,lVar12);
          }
          else {
            func_0x000100048a90(auStack_1b8);
            iVar6 = FUN_1000b6a80(plVar1,lVar12,auStack_1b8);
            if (iVar6 == 0) goto code_r0x000100215b04;
            uVar4 = FUN_10006d8f0(plVar1,lVar12,4);
            lVar7 = lVar12 + iVar6;
          }
          param_1[1] = lVar7;
          lVar7 = FUN_100216f50(plVar1,param_1,0);
          if ((lVar7 == -1) && (iVar6 = FUN_100219590(plVar1,param_1,1), iVar6 != 1))
          goto code_r0x000100215b04;
        }
        else if (((uVar4 & 0x600) == 0x600) &&
                (lVar7 = FUN_100216f50(plVar1,param_1,0), lVar7 == -1)) {
          FUN_100219590(plVar1,param_1,4);
        }
      }
      uVar8 = 0x100000000;
      if (*(int *)(plVar1[3] + 0x18) == 8) {
        uVar8 = 0xffffffffffffffff;
      }
      if (((ulonglong)param_1[1] < uVar8) &&
         (uVar5 = FUN_10006d8f0(plVar1,param_1[1],4), (uVar5 & 0x600) == 0x200)) {
        lVar7 = FUN_10006dd90(plVar1,param_1[1]);
        param_1[1] = lVar7;
      }
      lVar7 = FUN_10013ab00(plVar1 + 0xa7,lVar12);
      lVar9 = FUN_10013ab00(plVar1 + 0xa7,param_1[1] + -1);
      if ((((lVar7 != 0) && (lVar7 == lVar9)) && ((uVar4 & 0x600) == 0x600)) &&
         (cVar2 = FUN_10013a660(plVar1 + 0xb1,param_1), cVar2 != '\0')) {
        FUN_100077190(*plVar1,lVar12,0x10000000);
        FUN_100215850(*(undefined8 *)(*plVar1 + 0x630),lVar12);
        puVar10 = (undefined8 *)FUN_10021b5c0(plVar1,lVar12);
        uVar8 = func_0x000100131b40();
        if ((uVar8 & 2) == 0) {
          puStack_1e8 = puVar10;
          FUN_10013af10(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x588,puVar10);
          iVar6 = FUN_100220d00(plVar1,puVar10,0);
          if (iVar6 == 0) {
            FUN_100094850(plVar1,0xffffffffffffffff,lVar12);
          }
          FUN_100217c40(*plVar1,puVar10,0xffffffffffffffff,0);
          puStack_210 = (undefined *)0x0;
          uStack_208 = 0;
          uStack_200 = 0;
          lVar7 = FUN_10006ce80(plVar1,&puStack_210,lVar12,1);
          if (0 < lVar7) {
            puVar14 = &UNK_10198c24b;
            if (uStack_208 != 0) {
              puVar14 = puStack_210;
            }
            FUN_10013dda0(plVar1 + 0xb1,puVar10,puVar14,1);
            FUN_100076dd0(plVar1,lVar12,&UNK_10198f3cf,1);
          }
          FUN_100092ef0(plVar1,puVar10);
          FUN_1002182e0(puVar10);
          if (puStack_210 != (undefined *)0x0) {
            uStack_208 = 0;
            func_0x0001003afc60();
            puStack_210 = (undefined *)0x0;
            uStack_200 = 0;
          }
          FUN_10013bc10(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x588,puVar10);
          puVar10 = (undefined8 *)FUN_10021b5c0(plVar1,lVar12);
        }
        if (puVar10 != (undefined8 *)0x0) {
          uVar8 = func_0x000100131b40();
          if ((uVar8 & 2) == 0) {
            puStack_1e8 = puVar10;
            FUN_10013af10(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x588,puVar10);
            FUN_10021e1d0(lVar12,puVar10[1]);
            puStack_210 = (undefined *)0x0;
            uStack_208 = 0;
            uStack_200 = 0;
            puVar11 = (undefined8 *)FUN_10013ab00(plVar1 + 0xb1,lVar12);
            if ((((puVar11 != (undefined8 *)0x0) &&
                 (((*(uint *)(puVar11 + 2) >> 0xf & 1) == 0 ||
                  (puVar11 = (undefined8 *)FUN_10013ab00(plVar1 + 0xb1,puVar11[3]),
                  puVar11 != (undefined8 *)0x0)))) &&
                (lVar12 = get_ea_name(&puStack_210,*puVar11,0,0), 0 < lVar12)) &&
               (lVar12 = FUN_10014fab0(plVar1,1), lVar12 != 0)) {
              uVar13 = FUN_10006ac40(plVar1,*puVar10);
              uStack_1f0 = uStack_208 - 1;
              if (uStack_208 == 0) {
                uStack_1f0 = 0;
                puStack_1f8 = &UNK_10198c24b;
              }
              else {
                puStack_1f8 = puStack_210;
              }
              FUN_100155e80(lVar12,&puStack_1f8,uVar13,auStack_218);
            }
            FUN_10006c370(0x20,puVar10);
            if ((puVar10[6] != 0) || ((*(uint *)(puVar10 + 2) >> 0xe & 1) != 0)) {
              cVar2 = xrefblk_t_first_to(&uStack_1d8,*puVar10,1);
              while (cVar2 != '\0') {
                lVar12 = FUN_10013ab00(plVar1 + 0xb1,uStack_1d8);
                if ((lVar12 != 0) &&
                   (((*(uint *)(lVar12 + 0x10) >> 0xf & 1) == 0 ||
                    (lVar12 = FUN_10013ab00(plVar1 + 0xb1,*(undefined8 *)(lVar12 + 0x18)),
                    lVar12 != 0)))) {
                  FUN_100220d00(plVar1,lVar12,0);
                }
                cVar2 = func_0x0001000b56b0(&uStack_1d8);
              }
            }
            if (puStack_210 != (undefined *)0x0) {
              uStack_208 = 0;
              func_0x0001003afc60();
              puStack_210 = (undefined *)0x0;
              uStack_200 = 0;
            }
            FUN_10013bc10(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x588,puVar10);
          }
          func_0x000100141080(*plVar1,*puVar10);
          FUN_100111790(1,1,*puVar10);
          puStack_1f8 = (undefined *)0x1;
          uStack_1f0 = 0;
          FUN_1003aea00(&puStack_1e8,&puStack_1f8,0x3e);
          puStack_1f8 = (undefined *)0x1;
          uStack_1f0 = 0;
          FUN_1003aea00(&uStack_1d8,&puStack_1f8,3);
          puStack_1f8 = (undefined *)0x1;
          uStack_1f0 = 0;
          FUN_1003aea00(&puStack_210,&puStack_1f8,0x1b);
          puStack_1f8 = (undefined *)((ulonglong)puStack_1e8 | uStack_1d8 | (ulonglong)puStack_210);
          uStack_1f0 = uStack_1e0 | uStack_1d0 | uStack_208;
          func_0x00010027f690(plVar1,&puStack_1f8,1);
        }
      }
    }
  }
code_r0x000100215b04:
  FUN_1015efaf0(uStack_48 ^ (ulonglong)auStack_238);
  return;
}

