// requested: delete_switch_table
// resolved: delete_switch_table @ 100148380


void delete_switch_table(undefined8 param_1,uint *param_2)

{
  undefined8 *puVar1;
  char cVar2;
  int iVar3;
  uint uVar4;
  ulonglong uVar5;
  longlong lVar6;
  ulonglong uVar7;
  undefined *puVar8;
  ulonglong uVar9;
  undefined *puVar10;
  ulonglong uVar11;
  uint uVar12;
  uint uVar13;
  undefined *puVar14;
  ulonglong uVar15;
  undefined *puStack_d8;
  ulonglong uStack_d0;
  undefined8 uStack_c8;
  undefined *puStack_c0;
  longlong lStack_b8;
  undefined8 uStack_b0;
  undefined *puStack_a8;
  longlong lStack_a0;
  undefined8 uStack_98;
  undefined8 *puStack_90;
  undefined8 uStack_88;
  undefined8 uStack_80;
  undefined *puStack_78;
  undefined1 auStack_70 [56];
  undefined8 uStack_38;
  
                    /* 0x148380  318  delete_switch_table */
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  puStack_c0 = (undefined *)0x0;
  lStack_b8 = 0;
  uStack_b0 = 0;
  if (*(char *)(puVar1 + 0xd) != '\0') {
    FUN_10002cc20(&puStack_c0,&UNK_10199cdc0,*(int *)(puVar1[3] + 0x18) * 2,param_1);
    FUN_100076dd0(puVar1,*(undefined8 *)(param_2 + 8),&UNK_10198f3cf,0);
    FUN_100076dd0(puVar1,param_1,&UNK_10198f3cf,0);
    if (*(longlong *)(param_2 + 6) != -1) {
      puVar10 = &UNK_10198c24b;
      if (lStack_b8 != 0) {
        puVar10 = puStack_c0;
      }
      FUN_100146ae0(puVar1,*(longlong *)(param_2 + 6),puVar10,1,0);
    }
  }
  if (*(char *)(puVar1 + 0xd) == '\0') {
    puStack_78 = (undefined *)0x0;
  }
  else {
    puStack_78 = &UNK_10198c24b;
    if (lStack_b8 != 0) {
      puStack_78 = puStack_c0;
    }
  }
  uStack_88 = 0xffffffffffffffff;
  puStack_90 = (undefined8 *)&UNK_10199cf80;
  uStack_80 = *puVar1;
  cVar2 = FUN_100070980(puVar1,*(undefined8 *)(param_2 + 2));
  if (cVar2 == '\0') {
    puStack_d8 = (undefined *)0xffffffffffffffff;
    uStack_d0 = uStack_d0 & 0xffffffffffffff00;
    uStack_88 = param_1;
    FUN_1000b29f0(puVar1,&puStack_d8,param_1);
    while (puStack_d8 != (undefined *)0xffffffffffffffff) {
      if ((char)uStack_d0 == '\x13') {
        if ((code *)*puStack_90 == FUN_100147eb0) {
          iVar3 = FUN_100147eb0();
        }
        else {
          iVar3 = (*(code *)*puStack_90)(&puStack_90,puStack_d8,0);
        }
        if (iVar3 != 0) break;
      }
      FUN_1000b2ce0(puVar1,&puStack_d8);
    }
  }
  else {
    FUN_100144d50(puVar1,param_1,param_2,&puStack_90,1);
  }
  if ((*(char *)(puVar1 + 0xd) != '\0') && (uVar4 = *param_2, (uVar4 & 0x84000) != 0x4000)) {
    if ((uVar4 & 1) != 0) {
      uVar5 = *(ulonglong *)(param_2 + 4);
      uVar9 = uVar5;
      if ((((uVar4 & 0x802) != 0) && ((uVar4 & 0x802) == 2)) && ((uVar4 & 8) != 0)) {
        uVar9 = uVar5 + (ulonglong)(ushort)param_2[1] * 2 & *(ulonglong *)(puVar1[3] + 0x10);
        FUN_100076dd0(puVar1,uVar5,&UNK_10198f3cf,0);
      }
      FUN_100076dd0(puVar1,uVar9,&UNK_10198f3cf,0);
    }
    if ((*param_2 & 0x400000) == 0) {
      FUN_100076dd0(puVar1,*(undefined8 *)(param_2 + 2),&UNK_10198f3cf,0);
    }
  }
  if ((*(longlong *)(param_2 + 6) != -1) &&
     (uVar5 = FUN_10006d8f0(puVar1,*(longlong *)(param_2 + 6),4), (uVar5 >> 0xe & 1) != 0)) {
    puStack_a8 = (undefined *)0x0;
    lStack_a0 = 0;
    uStack_98 = 0;
    FUN_10002cc20(&puStack_a8,&UNK_10199ce0c,param_1);
    puStack_d8 = (undefined *)0x0;
    uStack_d0 = 0;
    uStack_c8 = 0;
    lVar6 = get_ea_name(&puStack_d8,*(undefined8 *)(param_2 + 6),0,0);
    puVar10 = puStack_d8;
    if (0 < lVar6) {
      puVar8 = &UNK_10198c24b;
      if (lStack_a0 != 0) {
        puVar8 = puStack_a8;
      }
      puVar14 = &UNK_10198c24b;
      if (uStack_d0 != 0) {
        puVar14 = puStack_d8;
      }
      iVar3 = func_0x0001015f0e32(puVar14,puVar8);
      if (iVar3 == 0) {
        FUN_100094aa0(puVar1,*(undefined8 *)(param_2 + 6),&UNK_10198f3cf,0x100);
        puVar10 = puStack_d8;
      }
    }
    if (puVar10 != (undefined *)0x0) {
      uStack_d0 = 0;
      func_0x0001003afc60(puVar10);
      puStack_d8 = (undefined *)0x0;
      uStack_c8 = 0;
    }
    if (puStack_a8 != (undefined *)0x0) {
      lStack_a0 = 0;
      func_0x0001003afc60();
    }
  }
  iVar3 = FUN_100145a70(*(undefined8 *)(param_2 + 2),param_1);
  if (iVar3 != 0) {
    FUN_100094aa0(puVar1,*(undefined8 *)(param_2 + 2),&UNK_10198f3cf,0x100);
  }
  uVar5 = 0;
  uVar15 = 0;
  uVar9 = 0;
  uVar11 = 0;
  uVar4 = *param_2;
  if ((uVar4 & 0x84000) != 0x4000) {
    if ((uVar4 >> 0x10 & 1) == 0) {
      uVar12 = (uint)(ushort)param_2[1];
    }
    else {
      uVar12 = param_2[10];
    }
    uVar13 = uVar12 + 1;
    if ((uVar4 & 0x20) == 0) {
      uVar13 = uVar12;
    }
    lVar6 = 2;
    uVar12 = uVar4 & 0x404;
    if (uVar12 == 0) {
      iVar3 = 2;
    }
    else if (uVar12 == 4) {
      iVar3 = 4;
    }
    else {
      iVar3 = 8;
      if (uVar12 == 0x400) {
        iVar3 = 1;
      }
    }
    uVar5 = *(ulonglong *)(param_2 + 2);
    uVar15 = (longlong)(int)(uVar13 * iVar3) + uVar5;
    if ((uVar4 & 1) != 0) {
      uVar12 = uVar4 & 0x802;
      if (uVar12 != 0) {
        if (uVar12 == 2) {
          lVar6 = 4;
        }
        else {
          lVar6 = 8;
          if (uVar12 == 0x800) {
            lVar6 = 1;
          }
        }
      }
      uVar9 = *(ulonglong *)(param_2 + 4);
      uVar11 = (ulonglong)(ushort)param_2[1] * lVar6 + uVar9;
    }
  }
  if (((uVar4 >> 0x16 & 1) == 0) && (uVar5 < uVar15)) {
    uVar4 = FUN_10006d8f0(puVar1,uVar5,4);
    if (((uVar4 & 0x600) == 0x400) || ((uVar4 & 0x600) == 0)) {
      uVar7 = FUN_100073da0(puVar1,uVar5,uVar15,&UNK_1000b27e0,0);
      uStack_38 = 0;
      if (uVar7 != 0xffffffffffffffff) {
        uVar15 = uVar7;
      }
      FUN_100069bf0(puVar1,uVar5,8,uVar15 - uVar5,auStack_70);
    }
  }
  if (uVar9 < uVar11) {
    uVar4 = FUN_10006d8f0(puVar1,uVar9,4);
    uVar5 = uVar9;
    if ((uVar4 & 0x600) == 0x200) {
      uVar5 = FUN_100075170(puVar1,uVar9);
    }
    uVar4 = FUN_10006d8f0(puVar1,uVar5,4);
    if (((uVar4 & 0x600) != 0x600) &&
       (lVar6 = FUN_100073da0(puVar1,uVar9,uVar11,&UNK_1000b27e0,0), lVar6 == -1)) {
      uStack_38 = 0;
      FUN_100069bf0(puVar1,uVar9,0,uVar11 - uVar9,auStack_70);
    }
  }
  if (puStack_c0 != (undefined *)0x0) {
    lStack_b8 = 0;
    func_0x0001003afc60();
  }
  return;
}

