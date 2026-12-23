// requested: create_switch_table
// resolved: create_switch_table @ 1001481f0


undefined8 create_switch_table(ulonglong param_1,uint *param_2)

{
  ushort uVar1;
  longlong lVar2;
  longlong lVar3;
  bool bVar4;
  uint uVar5;
  uint uVar6;
  int iVar7;
  ulonglong uVar8;
  undefined8 uVar9;
  ulonglong uVar10;
  uint uVar11;
  undefined *puVar12;
  longlong lVar13;
  longlong lVar14;
  longlong lVar15;
  int iStackX_20;
  ulonglong in_stack_ffffffffffffff38;
  undefined *puStack_b8;
  ulonglong uStack_b0;
  ulonglong uStack_a8;
  uint uStack_a0;
  undefined *puStack_98;
  undefined8 uStack_90;
  longlong lStack_88;
  uint *puStack_80;
  undefined1 auStack_78 [56];
  undefined8 uStack_40;
  
                    /* 0x1481f0  244  create_switch_table */
  lVar2 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  uVar5 = *param_2;
  lVar15 = 2;
  iStackX_20 = 2;
  if (((uVar5 & 0x4000) == 0) || ((uVar5 & 0x80000) != 0)) {
    bVar4 = true;
    if ((uVar5 >> 0x16 & 1) == 0) {
      uVar8 = 0;
      uVar10 = 0;
      if (((uVar5 & 0x4000) == 0) || ((uVar5 & 0x80000) != 0)) {
        if ((uVar5 >> 0x10 & 1) == 0) {
          uVar6 = (uint)(ushort)param_2[1];
        }
        else {
          uVar6 = param_2[10];
        }
        uVar11 = uVar6 + 1;
        if ((uVar5 & 0x20) == 0) {
          uVar11 = uVar6;
        }
        uVar5 = uVar5 & 0x404;
        if (uVar5 == 0) {
          iVar7 = 2;
        }
        else if (uVar5 == 4) {
          iVar7 = 4;
        }
        else {
          iVar7 = 8;
          if (uVar5 == 0x400) {
            iVar7 = 1;
          }
        }
        uVar8 = *(ulonglong *)(param_2 + 2);
        uVar10 = (longlong)(int)(uVar11 * iVar7) + uVar8;
      }
      if (((uVar8 <= *(ulonglong *)(param_2 + 8)) && (*(ulonglong *)(param_2 + 8) < uVar10)) ||
         ((uVar8 <= param_1 && (param_1 < uVar10)))) {
        return 0;
      }
    }
  }
  else {
    bVar4 = false;
  }
  puStack_b8 = (undefined *)0x0;
  uStack_b0 = 0;
  uStack_a8 = 0;
  if ((short)param_2[1] == 0) {
    puStack_b8 = (undefined *)qvector_reserve(&puStack_b8,0,0x22,1);
    uStack_b0 = 0x22;
    func_0x0001015f0dc6(puStack_b8,&UNK_10199ce50,0x21);
    puStack_b8[0x21] = 0;
  }
  else {
    FUN_10002cc20(&puStack_b8,&UNK_10199ce78,(short)param_2[1]);
  }
  puVar12 = &UNK_10198c24b;
  if (uStack_b0 != 0) {
    puVar12 = puStack_b8;
  }
  uVar9 = *(undefined8 *)(param_2 + 8);
  uVar8 = func_0x00010007c630(uVar9,4);
  if ((uVar8 >> 0xb & 1) == 0) {
    func_0x00010007e8a0(uVar9,puVar12,0);
  }
  uVar8 = func_0x00010007c630(param_1,4);
  if ((uVar8 >> 0xb & 1) == 0) {
    func_0x00010007e8a0(param_1,&UNK_10199ce88,0);
  }
  if (puStack_b8 != (undefined *)0x0) {
    uStack_b0 = 0;
    func_0x0001003afc60();
  }
  if (*(longlong *)(param_2 + 6) != -1) {
    puStack_b8 = (undefined *)0x0;
    uStack_b0 = 0;
    uStack_a8 = 0;
    FUN_10002cc20(&puStack_b8,&UNK_10199cdc0,*(int *)(*(longlong *)(lVar2 + 0x18) + 0x18) * 2,
                  param_1);
    lVar13 = uStack_b0 + -1;
    if (uStack_b0 == 0) {
      lVar13 = 0;
    }
    uVar8 = lVar13 + 0xd;
    if (uStack_a8 < uVar8) {
      puStack_b8 = (undefined *)qvector_reserve(&puStack_b8,puStack_b8,uVar8,1);
    }
    puStack_b8[lVar13 + 0xc] = 0;
    uStack_b0 = uVar8;
    func_0x0001015f0dc6(puStack_b8 + lVar13,&UNK_10199cdd0,0xc);
    puVar12 = &UNK_10198c24b;
    if (uStack_b0 != 0) {
      puVar12 = puStack_b8;
    }
    in_stack_ffffffffffffff38 = 0;
    FUN_100146ae0(lVar2,*(undefined8 *)(param_2 + 6),puVar12,0,0);
    forget_problem(0xd,*(undefined8 *)(param_2 + 6));
    uVar5 = FUN_10006d8f0(lVar2,*(undefined8 *)(param_2 + 6),4);
    if ((uVar5 & 0xc000) != 0x4000) {
      FUN_10002cc20(&puStack_b8,&UNK_10199ce0c,param_1);
      puVar12 = &UNK_10198c24b;
      if (uStack_b0 != 0) {
        puVar12 = puStack_b8;
      }
      FUN_100094aa0(lVar2,*(undefined8 *)(param_2 + 6),puVar12,0x100);
    }
    if (puStack_b8 != (undefined *)0x0) {
      uStack_b0 = 0;
      func_0x0001003afc60();
    }
  }
  if (!bVar4) goto code_r0x000100143be2;
  if ((*param_2 & 1) != 0) {
    lVar13 = *(longlong *)(param_2 + 4);
    uVar1 = (ushort)param_2[1];
    uVar5 = (uint)uVar1;
    uStack_a0 = (uint)uVar1;
    uVar6 = *param_2 & 0x802;
    if (uVar6 == 0) {
      uVar6 = (uint)uVar1 * 2;
code_r0x0001001439ed:
      uVar8 = (ulonglong)uVar6;
code_r0x0001001439f2:
      FUN_100142a20(lVar2,lVar13,uVar8);
code_r0x0001001439fd:
      uVar9 = get_flags_by_size();
      uStack_40 = 0;
      in_stack_ffffffffffffff38 = 0xffffffffffffffff;
      FUN_100068080(lVar2,lVar13,uVar9,uVar8,0xffffffffffffffff,auStack_78);
      if ((*param_2 & 0x10000) == 0) {
        uVar8 = func_0x00010007c630(lVar13,4);
        if ((uVar8 >> 0xb & 1) == 0) {
          puVar12 = &UNK_10199cf00;
          goto code_r0x000100143a66;
        }
      }
      else {
        uVar8 = func_0x00010007c630(lVar13,4);
        if ((uVar8 >> 0xb & 1) == 0) {
          puVar12 = &UNK_10199ced8;
code_r0x000100143a66:
          func_0x00010007e8a0(lVar13,puVar12,0);
        }
      }
    }
    else {
      if (uVar6 != 2) {
        if (uVar6 != 0x800) {
          uVar6 = (uint)uVar1 * 8;
          goto code_r0x0001001439ed;
        }
        uVar8 = (ulonglong)uVar1;
        goto code_r0x0001001439f2;
      }
      uVar8 = (ulonglong)((uint)uVar1 * 4);
      FUN_100142a20(lVar2,lVar13,(uint)uVar1 * 4);
      if ((*param_2 & 8) == 0) goto code_r0x0001001439fd;
      lVar3 = (ulonglong)uVar1 * 2;
      lVar14 = lVar3 + lVar13;
      uStack_40 = 0;
      FUN_100068080(lVar2,lVar13,0x10000400,lVar3,0xffffffffffffffff,auStack_78);
      uStack_40 = 0;
      in_stack_ffffffffffffff38 = 0xffffffffffffffff;
      FUN_100068080(lVar2,lVar14,0x10000400,lVar3,0xffffffffffffffff,auStack_78);
      FUN_100147350(lVar13,&UNK_10199ce98,0);
      FUN_100147350(lVar14,&UNK_10199ceb8,0);
      uVar9 = 4;
      if (200 < uStack_a0) {
        uVar9 = 0;
      }
      FUN_1001461f0(lVar2,lVar14,uVar9);
      forget_problem(0xd,lVar14);
      uVar5 = uStack_a0;
    }
    uVar9 = 4;
    if (200 < uVar5) {
      uVar9 = 0;
    }
    FUN_1001461f0(lVar2,lVar13,uVar9);
    forget_problem(0xd,lVar13);
  }
  lVar13 = *(longlong *)(param_2 + 2);
  uVar5 = *param_2;
  if ((uVar5 >> 0x16 & 1) == 0) {
    FUN_100143270(lVar2,param_1,param_2);
    uVar8 = func_0x00010007c630(lVar13,4);
    if ((uVar8 >> 0xb & 1) == 0) {
      func_0x00010007e8a0(lVar13,&UNK_10199cf28,0);
    }
    uVar5 = FUN_10006d8f0(lVar2,lVar13,4);
    if (((uVar5 & 0xc000) != 0x4000) || (iVar7 = FUN_100145a70(lVar13,param_1), iVar7 != 0)) {
      puStack_b8 = (undefined *)0x0;
      uStack_b0 = 0;
      uStack_a8 = 0;
      FUN_10002cc20(&puStack_b8,&UNK_10199ce14,param_1);
      puVar12 = &UNK_10198c24b;
      if (uStack_b0 != 0) {
        puVar12 = puStack_b8;
      }
      FUN_100094aa0(lVar2,lVar13,puVar12,0x100);
      if (puStack_b8 != (undefined *)0x0) {
        uStack_b0 = 0;
        func_0x0001003afc60();
      }
    }
  }
  else {
    uVar6 = uVar5 & 0x404;
    if (uVar6 != 0) {
      if (uVar6 == 4) {
        lVar15 = 4;
      }
      else {
        lVar15 = 8;
        if (uVar6 == 0x400) {
          lVar15 = 1;
        }
      }
      iStackX_20 = (int)lVar15;
    }
    uVar5 = (uint)((uVar5 & 0x20) != 0);
    iVar7 = -uVar5;
    if (iVar7 < (int)(uint)(ushort)param_2[1]) {
      lVar14 = iVar7 * iStackX_20 + lVar13;
      uVar8 = (ulonglong)((ushort)param_2[1] + uVar5);
      do {
        FUN_1000b05b0(lVar2,param_1,lVar14,0x13);
        lVar14 = lVar14 + lVar15;
        uVar8 = uVar8 - 1;
      } while (uVar8 != 0);
    }
  }
  forget_problem(0xd,lVar13);
code_r0x000100143be2:
  uStack_90 = 0xffffffffffffffff;
  puStack_98 = &UNK_10199ce48;
  lStack_88 = lVar2;
  puStack_80 = param_2;
  FUN_100144d50(lVar2,param_1,param_2,&puStack_98,in_stack_ffffffffffffff38 & 0xffffffffffffff00);
  if ((*param_2 & 0x20) != 0) {
    FUN_1000b05b0(lVar2,param_1,*(undefined8 *)(param_2 + 6),0x13);
  }
  FUN_1000771e0(lVar2,param_1,0x80000000);
  return 1;
}

