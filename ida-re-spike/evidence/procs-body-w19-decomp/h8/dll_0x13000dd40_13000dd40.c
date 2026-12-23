// requested: 0x13000dd40
// resolved: FUN_13000dd40 @ 13000dd40


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_13000dd40(longlong param_1,undefined8 param_2,longlong *param_3)

{
  undefined8 *puVar1;
  undefined4 *puVar2;
  code *pcVar3;
  char cVar4;
  int iVar5;
  undefined4 uVar6;
  longlong lVar7;
  longlong lVar8;
  undefined *puVar9;
  char *pcVar10;
  longlong lVar11;
  ulonglong uVar12;
  undefined *puVar13;
  longlong unaff_GS_OFFSET;
  undefined1 auStack_98 [32];
  undefined8 uStack_78;
  undefined *puStack_68;
  longlong lStack_60;
  undefined8 uStack_58;
  undefined1 auStack_48 [16];
  ulonglong uStack_38;
  
  uStack_38 = _DAT_1300170c0 ^ (ulonglong)auStack_98;
  switch(param_2) {
  case 0:
    func_0x00013000f1c4(param_1 + 0x78,&UNK_1300147d8,0,1);
    func_0x00013000f1be(3,0x20,1);
    goto code_r0x00013000e02f;
  case 1:
    FUN_13000db90(param_1 + 0xa0);
    func_0x00013000f212(uRam0000000130017140);
    goto code_r0x00013000e02f;
  case 2:
    func_0x00013000eab0(param_1,(int)*param_3);
    goto code_r0x00013000e02f;
  case 3:
    puVar9 = &UNK_130013dd0;
    if ((*(ushort *)(param_1 + 0xe0) & 0xf000) == 0) {
      puVar9 = &UNK_130013c40;
    }
    if ((int)*param_3 == 1) {
      puVar9 = &UNK_1300139e0;
    }
    *(undefined **)(*(longlong *)(param_1 + 0x10) + 0x38) = puVar9;
    goto code_r0x00013000e02f;
  case 4:
    cVar4 = func_0x00013000f224(param_1 + 0x88,&UNK_130014420,0);
    if (cVar4 != '\0') {
      puVar9 = &UNK_1300139d9;
      if (*(longlong *)(param_1 + 0x90) == 0) {
        puVar13 = &UNK_1300139d9;
      }
      else {
        puVar13 = *(undefined **)(param_1 + 0x88);
        if (puVar13 == (undefined *)0x0) goto code_r0x00013000deb1;
      }
      lVar11 = func_0x0001300102c6(puVar13);
      if (lVar11 == 0) {
        *(undefined8 *)(param_1 + 0x90) = 0;
      }
      else {
        FUN_13000dad0(param_1 + 0x88,puVar13,lVar11);
      }
      if (*(longlong *)(param_1 + 0x90) != 0) {
        puVar9 = *(undefined **)(param_1 + 0x88);
      }
      uStack_78 = CONCAT44(uStack_78._4_4_,0x53);
      func_0x00013000f1d0(**(undefined8 **)(param_1 + 0xd8),0xffffffffffffffff,puVar9,0);
      FUN_13000d920(param_1 + 0x80,0);
    }
code_r0x00013000deb1:
    if ((*(byte *)(param_1 + 0xe0) & 8) != 0) {
      func_0x00013000f236(0,0x2f,0);
      func_0x00013000f236(0,0x30,0xffffff00);
    }
    goto code_r0x00013000e02f;
  case 5:
    goto code_r0x00013000dfdd;
  default:
    goto code_r0x00013000e02f;
  case 8:
    if (*param_3 == 0) {
      cVar4 = func_0x00013000f224(param_1 + 0x88,&UNK_130014420,0);
      if (cVar4 != '\0') {
        puVar9 = &UNK_1300139d9;
        if (*(longlong *)(param_1 + 0x90) == 0) {
          puVar13 = &UNK_1300139d9;
        }
        else {
          puVar13 = *(undefined **)(param_1 + 0x88);
          if (puVar13 == (undefined *)0x0) break;
        }
        lVar11 = func_0x0001300102c6(puVar13);
        if (lVar11 == 0) {
          *(undefined8 *)(param_1 + 0x90) = 0;
        }
        else {
          FUN_13000dad0(param_1 + 0x88,puVar13,lVar11);
        }
        if (*(longlong *)(param_1 + 0x90) != 0) {
          puVar9 = *(undefined **)(param_1 + 0x88);
        }
        uStack_78 = CONCAT44(uStack_78._4_4_,0x53);
        func_0x00013000f1d0(**(undefined8 **)(param_1 + 0xd8),0xffffffffffffffff,puVar9,0);
        FUN_13000d920(param_1 + 0x80,0);
      }
    }
    else if ((undefined8 *)param_3[3] != (undefined8 *)0x0) {
      *(undefined8 *)param_3[3] = 1;
    }
    break;
  case 10:
    FUN_130001010(param_1,*param_3);
    break;
  case 0xb:
    FUN_130009fd0(param_1,*param_3);
    break;
  case 0xc:
    FUN_13000cc20(param_1,*param_3);
    break;
  case 0xd:
    FUN_13000ca00(param_1,*param_3);
    break;
  case 0xe:
    FUN_13000cd10(param_1,*param_3,param_3[1]);
    break;
  case 0xf:
    _guard_check_icall(*param_3,param_3[1]);
    break;
  case 0x10:
    FUN_13000c860(param_1,*param_3);
    break;
  case 0x11:
    FUN_13000cf00(*param_3);
    break;
  case 0x12:
    func_0x00013000cfc0(*param_3);
    break;
  case 0x13:
    func_0x00013000d4f0(*param_3,param_3[1]);
    break;
  case 0x17:
    if ((*(byte *)(*(longlong *)(param_1 + 0x18) + 4) & 1) != 0) {
      uStack_78 = *(undefined8 *)(param_3[1] + 0x10);
      FUN_13000c7e0(*param_3,0,&UNK_1300147e0,*(undefined8 *)(param_3[1] + 0x18));
    }
    goto code_r0x00013000e02f;
  case 0x20:
    FUN_13000b6d0(*param_3,(int)param_3[1]);
    goto code_r0x00013000e02f;
  case 0x23:
    func_0x00013000b6a0(*param_3);
    goto code_r0x00013000e02f;
  case 0x24:
    func_0x00013000bf30(*param_3);
    goto code_r0x00013000e02f;
  case 0x28:
    FUN_13000a810(*param_3,param_3[1]);
    break;
  case 0x2b:
    FUN_13000a780(*param_3);
    break;
  case 0x2e:
    puVar2 = (undefined4 *)*param_3;
    uVar6 = func_0x00013000b730(param_3[1],param_3[2]);
    *puVar2 = uVar6;
    break;
  case 0x37:
    func_0x00013000b130(*param_3,param_3[1]);
    goto code_r0x00013000e02f;
  case 0x3b:
    FUN_130009e60(*param_3);
    break;
  case 0x3c:
    puVar2 = (undefined4 *)*param_3;
    uVar6 = func_0x00013000a760(param_1,param_3[1]);
    *puVar2 = uVar6;
    break;
  case 0x56:
    lVar11 = *(longlong *)(param_1 + 0x10);
    lVar7 = func_0x00013000f1b8(1,auStack_48,0x10);
    if (lVar7 == 0) {
      auStack_48[0] = 0;
    }
    puStack_68 = (undefined *)0x0;
    lStack_60 = 0;
    uStack_58 = 0;
    lVar8 = func_0x0001300102c6(auStack_48);
    lVar7 = lVar8 + 1;
    puVar9 = (undefined *)0x0;
    if (lVar7 != 0) {
      puVar9 = (undefined *)func_0x00013000f032(&puStack_68,0,lVar7,1);
      puStack_68 = puVar9;
    }
    lStack_60 = lVar7;
    func_0x0001300102a8(puVar9,auStack_48,lVar8);
    lVar7 = lStack_60;
    puVar9 = puStack_68;
    puStack_68[lVar8] = 0;
    uVar12 = 0;
    puVar1 = *(undefined8 **)(lVar11 + 0x18);
    pcVar10 = (char *)*puVar1;
    while( true ) {
      if (pcVar10 == (char *)0x0) {
        if (*under_debugger_exref == (code)0x0) {
          func_0x00013000f008(0x2860);
          pcVar3 = (code *)swi(3);
          (*pcVar3)();
          return;
        }
        pcVar3 = (code *)swi(3);
        (*pcVar3)();
        return;
      }
      if (*pcVar10 == '-') {
        pcVar10 = pcVar10 + 1;
      }
      puVar13 = &UNK_1300139d9;
      if (lVar7 != 0) {
        puVar13 = puVar9;
      }
      iVar5 = func_0x0001300102c0(puVar13,pcVar10);
      if (iVar5 == 0) break;
      uVar12 = uVar12 + 1;
      pcVar10 = (char *)puVar1[uVar12];
    }
    if (puVar9 != (undefined *)0x0) {
      lStack_60 = 0;
      func_0x00013000f02c(puVar9);
    }
    func_0x00013000eab0(param_1,uVar12 & 0xffffffff);
    goto code_r0x00013000dfdd;
  case 0x5e:
    FUN_13000ee70(*param_3);
    goto code_r0x00013000e02f;
  case 0x5f:
    func_0x00013000f1c4(param_1 + 0x78,&UNK_1300147d8,0,1);
code_r0x00013000e02f:
    break;
  case 0x60:
    if ((*(int *)(*(longlong *)(*(longlong *)(unaff_GS_OFFSET + 0x58) + (ulonglong)__tls_index * 8)
                 + 4) < iRam0000000130017160) &&
       (FUN_13000f428(0x130017160), iRam0000000130017160 == -1)) {
      uRam0000000130017148 = *(undefined8 *)(param_1 + 0x78);
      uRam0000000130017150 = 0x53;
      uRam0000000130017158 = 0xffffffffffffffff;
      FUN_13000f3bc(0x130017160);
    }
    func_0x00013000f23c(param_3,0x130017148,1);
    break;
  case 99:
    FUN_13000cae0(param_1,*param_3,param_3[1],param_3[2]);
  }
  FUN_13000f360(uStack_38 ^ (ulonglong)auStack_98);
  return;
code_r0x00013000dfdd:
  lVar11 = func_0x00013000f1ca(**(undefined8 **)(param_1 + 0xd8),param_1 + 0x88,0xffffffffffffffff,
                               0x53);
  if (0 < lVar11) {
    FUN_13000d920(param_1 + 0x80,0);
  }
  goto code_r0x00013000e02f;
}

