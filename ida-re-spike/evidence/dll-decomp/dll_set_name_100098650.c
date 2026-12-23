// requested: set_name
// resolved: set_name @ 100098650


undefined8 set_name(undefined8 param_1,char *param_2,uint param_3)

{
  ulonglong *puVar1;
  undefined1 *puVar2;
  char cVar3;
  int iVar4;
  uint uVar5;
  undefined8 uVar6;
  longlong lVar7;
  undefined *puVar8;
  ulonglong uVar9;
  longlong lVar10;
  undefined *puVar11;
  code *pcVar12;
  undefined *puVar13;
  uint uVar14;
  undefined8 *puVar15;
  ulonglong uVar16;
  bool bVar17;
  ulonglong *in_stack_ffffffffffffff18;
  undefined *in_stack_ffffffffffffff20;
  undefined1 *puStack_d8;
  ulonglong uStack_d0;
  ulonglong uStack_c8;
  ulonglong uStack_b8;
  ulonglong uStack_b0;
  undefined *puStack_a8;
  longlong lStack_a0;
  ulonglong uStack_98;
  ulonglong uStack_90;
  uint uStack_88;
  int iStack_84;
  undefined *puStack_80;
  undefined8 uStack_78;
  undefined8 uStack_58;
  ulonglong uStack_50;
  ulonglong uStack_48;
  ulonglong uStack_40;
  ulonglong uStack_38;
  
                    /* 0x98650  1658  set_name */
  puVar1 = *(ulonglong **)(lRam0000000101fddb40 + 0x668);
  uVar14 = param_3 | 0x1000;
  if ((param_3 >> 10 & 1) == 0) {
    uVar14 = param_3;
  }
  cVar3 = FUN_100072450();
  if (cVar3 == '\0') {
    return 0;
  }
  if ((uVar14 >> 0xe & 1) != 0) {
    uVar6 = FUN_10008b6d0(puVar1,param_1,param_2,uVar14 & 0xffffbfff);
    return uVar6;
  }
  if ((uVar14 >> 0xb & 1) != 0) {
    uVar6 = FUN_10008c190(puVar1,param_1,param_2,uVar14 & 0xfffff7ff);
    return uVar6;
  }
  iVar4 = FUN_10004bce0(0x1e,param_1,param_2,uVar14);
  if (*param_2 != '\0') {
    if (iVar4 < 0) {
      return 0;
    }
    if (iVar4 == 2) {
      return 1;
    }
  }
  puStack_d8 = (undefined *)0x0;
  uStack_d0 = 0;
  uStack_c8 = 0;
  lVar7 = func_0x0001015f0e20(param_2);
  uVar9 = lVar7 + 1;
  puVar8 = (undefined *)0x0;
  if (uVar9 != 0) {
    puVar8 = (undefined *)qvector_reserve(&puStack_d8,0,uVar9,1);
    puStack_d8 = puVar8;
  }
  uStack_d0 = uVar9;
  func_0x0001015f0dc6(puVar8,param_2,lVar7);
  uVar9 = uStack_d0;
  puVar2 = puStack_d8;
  puStack_d8[lVar7] = 0;
  uVar16 = *puVar1;
  if (1 < uStack_d0) {
    if (((uVar14 >> 0xc & 1) != 0) && (lVar7 = FUN_100095910(puStack_d8), lVar7 != 0)) {
      lVar7 = uVar9 - 1;
      if (uVar9 == 0) {
        lVar7 = 0;
      }
      uVar9 = lVar7 + 2;
      if (uStack_c8 < uVar9) {
        puStack_d8 = (undefined1 *)qvector_reserve(&puStack_d8,puVar2,uVar9,1);
      }
      puStack_d8[lVar7 + 1] = 0;
      uStack_d0 = uVar9;
      if (lVar7 == 0) {
        *puStack_d8 = 0x5f;
      }
      else {
        func_0x0001015f0dc6(puStack_d8 + 1,puStack_d8,lVar7);
        *puStack_d8 = 0x5f;
        uVar9 = uStack_d0;
      }
    }
    puVar2 = puStack_d8;
    if ((*(byte *)(uVar16 + 0x388) & 8) == 0) {
      iVar4 = str2reg(puStack_d8);
      if (iVar4 == -1) {
        uVar9 = uStack_d0;
        goto code_r0x000100094ca9;
      }
      if ((uVar14 >> 8 & 1) == 0) {
        FUN_100052510(0x4ed,param_1,puVar2,puVar2);
        FUN_1000524d0(0x4ed,param_1,puVar2,puVar2);
        uVar6 = 0;
        goto code_r0x000100095670;
      }
    }
    else {
code_r0x000100094ca9:
      iStack_84 = 6;
      puStack_80 = puVar2;
      uStack_90 = uVar16;
      uStack_88 = uVar14;
      uStack_78 = param_1;
      if (1 < uVar9) {
        if ((((uVar14 >> 0x13 & 1) != 0) || (iVar4 = getinf(99), iVar4 == 0xb0)) || (iVar4 == 0x100)
           ) {
          FUN_10002c530(&puStack_d8,&UNK_101993e08,&UNK_101993e00);
          FUN_10002c530(&puStack_d8,&UNK_10198f64c,&UNK_101993e10);
          FUN_10002c530(&puStack_d8,&UNK_101993e24,&UNK_101993e18);
          FUN_10002c530(&puStack_d8,&UNK_101990814,&UNK_101993e28);
          FUN_10002c530(&puStack_d8,&UNK_101993e34,&UNK_101993e30);
          FUN_10002c530(&puStack_d8,&UNK_10198fc08,&UNK_101993e30);
          FUN_10002c530(&puStack_d8,&UNK_101993e38,&UNK_101993e30);
          FUN_10002c530(&puStack_d8,&UNK_101993e3c,&UNK_101993e30);
          FUN_10002c530(&puStack_d8,&UNK_101993e40,&UNK_101993e30);
          FUN_10002c530(&puStack_d8,&UNK_101993e44,&UNK_10198f588);
          FUN_10002c530(&puStack_d8,&UNK_101993e48,&UNK_101993e30);
          puVar15 = (undefined8 *)&UNK_101993da8;
          do {
            FUN_10002c530(&puStack_d8,*puVar15,&UNK_10198f3cf);
            puVar15 = puVar15 + 1;
          } while (puVar15 != (undefined8 *)&UNK_101993de0);
          if (uStack_d0 < 2) goto code_r0x000100094f03;
        }
        pcVar12 = FUN_100095e60;
        if (iStack_84 == 8) {
          pcVar12 = FUN_100096880;
        }
        iVar4 = FUN_100096030(&puStack_d8,pcVar12,&uStack_90,uStack_88 >> 10 & 1);
        bVar17 = iVar4 == 0;
        if (iVar4 == 0) {
          if (iStack_84 == 6) {
            if (((*(byte *)(uVar16 + 0x388) & 8) == 0) &&
               (uVar5 = str2reg(puStack_d8), uVar5 < 0x80000000)) {
              bVar17 = false;
            }
          }
          else if (iStack_84 == 8) {
            bVar17 = (int)puStack_80 == 0;
            if ((uStack_78._4_4_ != 0) && ((int)uStack_78 != 2)) {
              bVar17 = false;
            }
          }
        }
        if (bVar17) goto code_r0x000100094eac;
      }
    }
code_r0x000100094f03:
    uVar6 = 0;
    goto code_r0x000100095670;
  }
code_r0x000100094eac:
  puVar8 = &UNK_10198c24b;
  if (uStack_d0 != 0) {
    puVar8 = puStack_d8;
  }
  uVar9 = FUN_10006d8f0(puVar1,param_1,0);
  if ((((uint)uVar9 & 0x600) == 0x200) && (1 < uStack_d0)) {
    if ((uVar14 >> 0xd & 1) == 0) {
      if ((uVar14 >> 8 & 1) == 0) {
        FUN_1000524d0(0x4f0,param_1,puVar8);
      }
      goto code_r0x000100094f03;
    }
    uStack_58 = 0;
    in_stack_ffffffffffffff18 = &uStack_90;
    FUN_100069bf0(puVar1,param_1,0,1,in_stack_ffffffffffffff18);
    uVar9 = FUN_10006d8f0(puVar1,param_1,0);
  }
  lVar7 = FUN_10021b5c0(puVar1,param_1);
  puStack_a8 = (undefined *)0x0;
  lStack_a0 = 0;
  uStack_98 = 0;
  uVar5 = (uint)uVar9;
  uVar16 = uVar9;
  if ((uVar14 >> 9 & 1) == 0) {
    if ((uVar9 & 0x4000) != 0) {
      in_stack_ffffffffffffff18 = (ulonglong *)0x0;
      FUN_10008e150(*(undefined8 *)(lRam0000000101fddb40 + 0x668),&puStack_a8,param_1,0,0);
    }
    if (uStack_d0 < 2) {
      if ((uVar9 & 0x4000) != 0) {
        uVar6 = FUN_10006ac40(puVar1,param_1);
        netnode_rename(uVar6,&UNK_10198f3cf,0);
        if ((uVar5 & 0xc000) == 0x8000) {
          FUN_10008b660(puVar1,param_1);
        }
        lVar10 = FUN_1002b48d0(puVar1,lVar7,param_1);
        uVar16 = uVar9 & 0xffffffffffff3fff | 0x4000;
        if (lVar10 == 0) {
          uVar16 = uVar9 & 0xffffffffffff3fff;
        }
        FUN_100077270(puVar1,param_1,uVar16);
        FUN_100090900(puVar1,param_1);
        FUN_100092220(puVar1,param_1);
        FUN_100092270(puVar1,param_1);
      }
      if (((uint)uVar16 & 0xc000) == 0x8000) {
        uVar16 = uVar16 & 0xffffffffffff7fff;
        FUN_10008b660(puVar1,param_1);
      }
    }
    else {
      lVar10 = FUN_100095910(puVar8);
      if (lVar10 == 0) {
        if ((lVar7 != 0) && (puVar8 != (undefined *)0x0)) {
          cVar3 = FUN_1002534a0(puVar1,0,lVar7,puVar8);
          if ((cVar3 == '\0') && (lVar10 = FUN_1002b4950(puVar1,lVar7,puVar8), lVar10 == -1)) {
            in_stack_ffffffffffffff18 = (ulonglong *)0x0;
            in_stack_ffffffffffffff20 = puVar8;
            lVar10 = FUN_100257b20(puVar1,lVar7,0xffffffffffffffff,0xffffffffffffffff,0,puVar8);
            if (lVar10 == 0) goto code_r0x000100095330;
          }
          if ((uVar14 >> 8 & 1) == 0) {
            FUN_10004c210(&UNK_101993eb0,param_1,puVar8);
            FUN_10004bc80(&UNK_101993eb0,param_1,puVar8);
            uVar6 = 0;
            goto code_r0x000100095654;
          }
code_r0x00010009539b:
          uVar6 = 0;
          goto code_r0x000100095654;
        }
code_r0x000100095330:
        uVar6 = FUN_10006ac40(puVar1,param_1);
        cVar3 = netnode_rename(uVar6,puVar8,0);
        if (cVar3 == '\0') {
          puVar13 = &UNK_10198c24b;
          if (uStack_d0 != 0) {
            puVar13 = puStack_d8;
          }
          puVar11 = &UNK_10198c24b;
          if (lStack_a0 != 0) {
            puVar11 = puStack_a8;
          }
          iVar4 = func_0x0001015f0e32(puVar11,puVar13);
          if (iVar4 != 0) {
            if ((uVar14 >> 8 & 1) == 0) {
              FUN_100052510(0x4ef,param_1,puVar8);
              FUN_1000524d0(0x4ef,param_1,puVar8);
            }
            goto code_r0x00010009539b;
          }
        }
        if ((uVar5 & 0xc000) == 0x8000) {
          FUN_10008b660(puVar1,param_1);
        }
        uVar16 = uVar9 & 0xffffffffffff7fff | 0x4000;
      }
      else {
        if ((uVar14 >> 8 & 1) == 0) {
          FUN_100052510(0x4f1,param_1,puVar8);
          FUN_1000524d0(0x4f1,param_1,puVar8);
        }
        if ((uVar9 & 0x4000) != 0) {
          uVar6 = FUN_10006ac40(puVar1,param_1);
          netnode_rename(uVar6,&UNK_10198f3cf,0);
          FUN_100090900(puVar1,param_1);
          lVar10 = FUN_1002b48d0(puVar1,lVar7,param_1);
          if (lVar10 == 0) {
            uVar16 = uVar9 & 0xffffffffffffbfff;
          }
        }
        if (((uint)uVar16 & 0xc000) != 0x8000) {
          uVar16 = uVar16 | 0x8000;
          FUN_10008a540(puVar1,param_1);
        }
        in_stack_ffffffffffffff18 =
             (ulonglong *)((ulonglong)in_stack_ffffffffffffff18 & 0xffffffff00000000);
        FUN_10008ddb0(puVar1,&puStack_d8,param_1,uVar16,in_stack_ffffffffffffff18);
        puVar8 = puStack_d8;
      }
    }
code_r0x0001000953c7:
    uVar5 = (uint)uVar16 & 0x600;
    if (uVar5 != 0x200) {
      if (((uVar16 >> 0xc & 1) == 0) && ((uVar5 != 0x600 || ((uVar16 >> 0x1c & 1) == 0)))) {
      }
      else if ((uVar16 & 0xc000) == 0) {
        uVar16 = uVar16 | 0x8000;
        FUN_10008a540(puVar1,param_1);
        FUN_10008ddb0(puVar1,&puStack_d8,param_1,uVar16,
                      (ulonglong)in_stack_ffffffffffffff18 & 0xffffffff00000000);
        uVar14 = uVar14 & 0xfffffdff;
        puVar8 = puStack_d8;
      }
    }
    FUN_100077220(puVar1,param_1,uVar16);
    if ((uVar14 >> 9 & 1) == 0) {
      if ((-1 < (char)uVar14) && (cVar3 = FUN_1003190e0(puVar8), cVar3 != '\0')) {
        uVar14 = uVar14 | 0x80;
      }
      if ((uVar14 & 0x80) == 0) {
        FUN_100095820(puVar1,param_1);
      }
      if ((uVar14 & 4) != 0) {
        FUN_100092220(puVar1,param_1);
      }
      if ((uVar14 & 0x10) != 0) {
        FUN_100092270(puVar1,param_1);
      }
      if ((uVar14 & 0x40) != 0) {
        FUN_100092330(puVar1,param_1);
      }
      if ((uVar14 & 2) != 0) {
        FUN_1000922c0(puVar1,param_1);
      }
      if (((uVar14 & 8) != 0) && (uVar9 = FUN_10006d8f0(puVar1,param_1,4), (uVar9 & 0xc000) != 0)) {
        func_0x00010007e680(param_1,8);
        cVar3 = FUN_1000956b0(puVar1,param_1);
        if (cVar3 == '\0') {
          FUN_100090900(puVar1,param_1);
        }
        else {
          FUN_100095820();
        }
      }
      if ((uVar14 & 0x20) != 0) {
        FUN_100092190(puVar1,param_1);
      }
      if ((uVar14 & 0x80) != 0) {
        FUN_100090900(puVar1,param_1);
      }
      uStack_b8 = 1;
      uStack_b0 = 0;
      FUN_1003aea00(&uStack_50,&uStack_b8,0x3e);
      uStack_b8 = 1;
      uStack_b0 = 0;
      FUN_1003aea00(&uStack_40,&uStack_b8,0x12);
      uStack_b8 = 1;
      uStack_b0 = 0;
      FUN_1003aea00(&uStack_90,&uStack_b8,2);
      uStack_b8 = uStack_50 | uStack_40 | uStack_90;
      uStack_b0 = uStack_48 | uStack_38 | CONCAT44(iStack_84,uStack_88);
      func_0x00010027f690(puVar1,&uStack_b8,1);
    }
    uVar9 = func_0x000100131b40();
    if ((uVar9 & 2) == 0) {
      if ((((uVar16 >> 0xe & 1) != 0) && ((uVar14 >> 9 & 1) == 0)) &&
         ((uVar5 = func_0x00010006c820(puVar1,param_1), (uVar5 >> 0xb & 1) == 0 ||
          (((uVar5 & 0xc2000000) == 0x40000000 ||
           (((uVar5 & 0xc2000000) + 0x80000000 & 0xbfffffff) == 0)))))) {
        FUN_100263ac0(puVar1,param_1,puVar8);
      }
      puVar13 = &UNK_10198c24b;
      if (lStack_a0 != 0) {
        puVar13 = puStack_a8;
      }
      FUN_10008d170(puVar1,param_1,puVar13,puVar8,(uVar14 >> 9 & 1) != 0,
                    (ulonglong)in_stack_ffffffffffffff20 & 0xffffffffffffff00);
    }
    if ((lVar7 != 0) && (lVar7 = FUN_10014fab0(puVar1,1), lVar7 != 0)) {
      FUN_10015e5c0(lVar7,param_1,puVar8);
    }
    uVar6 = 1;
  }
  else {
    if (lVar7 != 0) {
      uStack_b8 = FUN_1002b48d0(puVar1,lVar7,param_1);
      if ((uStack_b8 == 0) || (lVar10 = func_0x0001015f0e20(uStack_b8), lVar10 == 0)) {
        lStack_a0 = 0;
      }
      else {
        if (uStack_98 < lVar10 + 1U) {
          puStack_a8 = (undefined *)qvector_reserve(&puStack_a8,puStack_a8,lVar10 + 1U,1);
        }
        lStack_a0 = lVar10 + 1;
        func_0x0001015f0dc6(puStack_a8,uStack_b8,lVar10);
        puStack_a8[lVar10] = 0;
      }
      if (uStack_d0 < 2) {
        FUN_1002b4b80(puVar1,lVar7,param_1,0);
        func_0x00010007b9a0(param_1,0x4000);
        uVar6 = ea2node(param_1);
        lVar10 = netnode_get_name(uVar6,0);
        uVar16 = uVar9 & 0xffffffffffffbfff;
        if (0 < lVar10) {
          uVar16 = uVar9;
        }
      }
      else {
        cVar3 = FUN_1002b4b80(puVar1,lVar7,param_1,puVar8);
        if (cVar3 == '\0') {
          if ((uVar14 >> 8 & 1) != 0) goto code_r0x00010009539b;
          FUN_10004c210(&UNK_101993e88,param_1,puVar8);
          FUN_10004bc80(&UNK_101993e88,param_1,puVar8);
          uVar6 = 0;
          goto code_r0x000100095654;
        }
        if (((uVar5 & 0xc000) == 0x8000) &&
           (cVar3 = has_external_refs(lVar7,param_1), cVar3 == '\0')) {
          uVar9 = uVar9 & 0xffffffffffff7fff;
          FUN_10008b660(puVar1,param_1);
        }
        uVar16 = uVar9 | 0x4000;
        func_0x00010007e680(param_1,0x4000);
      }
      goto code_r0x0001000953c7;
    }
    if ((uVar14 >> 8 & 1) != 0) goto code_r0x00010009539b;
    FUN_10004c210(&UNK_101993e50,param_1);
    FUN_10004bc80(&UNK_101993e50,param_1);
    uVar6 = 0;
  }
code_r0x000100095654:
  if (puStack_a8 != (undefined *)0x0) {
    lStack_a0 = 0;
    func_0x0001003afc60();
    puStack_a8 = (undefined *)0x0;
    uStack_98 = 0;
  }
code_r0x000100095670:
  if (puStack_d8 != (undefined *)0x0) {
    uStack_d0 = 0;
    func_0x0001003afc60(puStack_d8);
  }
  return uVar6;
}

