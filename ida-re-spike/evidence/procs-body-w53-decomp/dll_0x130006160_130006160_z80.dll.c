// requested: 0x130006160
// resolved: FUN_130006160 @ 130006160


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_130006160(longlong param_1,longlong param_2,longlong *param_3)

{
  code *pcVar1;
  int iVar2;
  longlong lVar3;
  longlong lVar4;
  undefined *puVar5;
  char *pcVar6;
  longlong lVar7;
  undefined8 *puVar8;
  undefined8 uVar9;
  undefined *puVar10;
  ulonglong uVar11;
  longlong unaff_GS_OFFSET;
  undefined1 auStack_98 [32];
  longlong lStack_78;
  longlong lStack_70;
  undefined *puStack_68;
  longlong lStack_60;
  undefined8 uStack_58;
  undefined1 auStack_48 [16];
  ulonglong uStack_38;
  
  uStack_38 = _DAT_1300100c0 ^ (ulonglong)auStack_98;
  if (1000 < param_2) {
    if (param_2 != 0x3e9) {
      if (param_2 == 0x3ef) {
        lStack_70 = param_3[5];
        lStack_78 = param_3[4];
        FUN_130003f70(param_1,*param_3,param_3[1],(int)param_3[2]);
        goto code_r0x000130006564;
      }
      if (param_2 == 0x3f0) {
        FUN_130004160(param_1,*param_3,param_3[1],param_3[2]);
        goto code_r0x000130006564;
      }
      goto code_r0x000130006508;
    }
    puVar8 = (undefined8 *)*param_3;
    uVar9 = FUN_130003e20(param_1,param_3[1]);
code_r0x00013000655c:
    *puVar8 = uVar9;
    goto code_r0x000130006564;
  }
  if (param_2 == 1000) {
    puVar8 = (undefined8 *)*param_3;
    uVar9 = FUN_130004770(param_1,param_3[1],param_3[3],param_3[4]);
    goto code_r0x00013000655c;
  }
  switch(param_2) {
  case 0:
  case 0x5f:
    func_0x000130007326(param_1 + 0x78,&UNK_13000dcf8,0,1);
    break;
  case 1:
    func_0x000130007392(uRam0000000130010140);
    break;
  case 2:
    func_0x000130006cb0(param_1,(int)*param_3);
    break;
  default:
    goto code_r0x000130006508;
  case 4:
    puVar8 = (undefined8 *)FUN_130005f30(&puStack_68);
    puVar5 = &UNK_13000bdc4;
    if (puVar8[1] != 0) {
      puVar5 = (undefined *)*puVar8;
    }
    iVar2 = func_0x000130008450(puVar5,&UNK_13000da28);
    if (puStack_68 != (undefined *)0x0) {
      lStack_60 = 0;
      func_0x00013000729c();
    }
    if (iVar2 == 0) {
      FUN_130005d00(param_1,2);
      break;
    }
    goto code_r0x000130006508;
  case 5:
  case 0x56:
    lVar7 = *(longlong *)(param_1 + 0x10);
    lVar3 = func_0x00013000731a(1,auStack_48,0x10);
    if (lVar3 == 0) {
      auStack_48[0] = 0;
    }
    puStack_68 = (undefined *)0x0;
    lStack_60 = 0;
    uStack_58 = 0;
    lVar4 = func_0x000130008456(auStack_48);
    lVar3 = lVar4 + 1;
    puVar5 = (undefined *)0x0;
    if (lVar3 != 0) {
      puVar5 = (undefined *)func_0x000130007314(&puStack_68,0,lVar3,1);
      puStack_68 = puVar5;
    }
    lStack_60 = lVar3;
    func_0x000130008432(puVar5,auStack_48,lVar4);
    lVar3 = lStack_60;
    puVar5 = puStack_68;
    puStack_68[lVar4] = 0;
    uVar11 = 0;
    puVar8 = *(undefined8 **)(lVar7 + 0x18);
    pcVar6 = (char *)*puVar8;
    while( true ) {
      if (pcVar6 == (char *)0x0) {
        if (*under_debugger_exref == (code)0x0) {
          func_0x0001300072ea(0x2860);
          pcVar1 = (code *)swi(3);
          (*pcVar1)();
          return;
        }
        pcVar1 = (code *)swi(3);
        (*pcVar1)();
        return;
      }
      if (*pcVar6 == '-') {
        pcVar6 = pcVar6 + 1;
      }
      puVar10 = &UNK_13000bdc4;
      if (lVar3 != 0) {
        puVar10 = puVar5;
      }
      iVar2 = func_0x000130008450(puVar10,pcVar6);
      if (iVar2 == 0) break;
      uVar11 = uVar11 + 1;
      pcVar6 = (char *)puVar8[uVar11];
    }
    if (puVar5 != (undefined *)0x0) {
      lStack_60 = 0;
      func_0x00013000729c(puVar5);
    }
    func_0x000130006cb0(param_1,uVar11 & 0xffffffff);
    lVar7 = func_0x00013000732c(**(undefined8 **)(param_1 + 0xd8),param_1 + 0x88,0xffffffffffffffff,
                                0x53);
    if (0 < lVar7) {
      FUN_130005a80(param_1 + 0x80,0);
      break;
    }
code_r0x000130006508:
    break;
  case 8:
    if (*param_3 == 0) {
      FUN_130005d00(param_1,0);
    }
    else if ((undefined8 *)param_3[3] != (undefined8 *)0x0) {
      *(undefined8 *)param_3[3] = 1;
    }
    break;
  case 10:
    FUN_1300019e0(param_1,*param_3);
    break;
  case 0xb:
    FUN_130004280(param_1,*param_3);
    break;
  case 0xc:
    func_0x000130004dd0(param_1,*param_3);
    break;
  case 0xd:
    FUN_130004cc0(param_1,*param_3);
    break;
  case 0xe:
    FUN_130004e20(param_1,*param_3,param_3[1]);
    break;
  case 0x11:
    FUN_1300050f0(*param_3);
    break;
  case 0x13:
    func_0x000130005760(*param_3,param_3[1]);
    break;
  case 0x2f:
    break;
  case 0x5e:
    FUN_130007080(*param_3);
    break;
  case 0x60:
    if ((*(int *)(*(longlong *)(*(longlong *)(unaff_GS_OFFSET + 0x58) + (ulonglong)__tls_index * 8)
                 + 4) < iRam0000000130010160) &&
       (FUN_1300075b0(0x130010160), iRam0000000130010160 == -1)) {
      uRam0000000130010148 = *(undefined8 *)(param_1 + 0x78);
      uRam0000000130010150 = 0x53;
      uRam0000000130010158 = 0xffffffffffffffff;
      FUN_130007544(0x130010160);
    }
    func_0x0001300073c2(param_3,0x130010148,1);
  }
code_r0x000130006564:
  FUN_130007460(uStack_38 ^ (ulonglong)auStack_98);
  return;
}

