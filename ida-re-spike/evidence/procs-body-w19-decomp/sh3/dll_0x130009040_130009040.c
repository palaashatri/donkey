// requested: 0x130009040
// resolved: FUN_130009040 @ 130009040


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_130009040(longlong param_1,undefined8 param_2,longlong *param_3)

{
  ushort uVar1;
  undefined8 *puVar2;
  undefined4 *puVar3;
  int *piVar4;
  code *pcVar5;
  longlong lVar6;
  undefined1 uVar7;
  char cVar8;
  undefined2 uVar9;
  int iVar10;
  undefined4 uVar11;
  longlong lVar12;
  longlong lVar13;
  undefined *puVar14;
  char *pcVar15;
  longlong lVar16;
  ushort uVar17;
  undefined *puVar18;
  longlong *plVar19;
  undefined8 uVar20;
  longlong unaff_GS_OFFSET;
  undefined1 auStack_218 [32];
  undefined4 uStack_1f8;
  ushort auStack_1e8 [4];
  undefined *puStack_1e0;
  longlong lStack_1d8;
  undefined8 uStack_1d0;
  undefined1 auStack_1c8 [16];
  longlong lStack_1b8;
  ushort uStack_1ae;
  ulonglong auStack_58 [2];
  ulonglong uStack_48;
  
  uStack_48 = _DAT_130011c40 ^ (ulonglong)auStack_218;
  switch(param_2) {
  case 0:
    func_0x00013000a66a(3,param_1 + 0xe0,&LPH,0);
  case 0x5f:
    func_0x00013000a62e(param_1 + 0xf8,&UNK_13000ddc0,0,1);
code_r0x000130009341:
    break;
  case 1:
    func_0x00013000a670(3,param_1 + 0xe0);
    FUN_130008d90(param_1 + 0x98);
    func_0x00013000a68e(uRam0000000130011d60);
    goto code_r0x000130009341;
  case 2:
    *(int *)(param_1 + 0x118) = (int)*param_3;
    FUN_13000a1e0(param_1,(char)param_3[1]);
    FUN_130009de0(param_1 + 0x78,0);
  default:
    goto code_r0x000130009341;
  case 4:
    cVar8 = FUN_130008c10();
    if (cVar8 != '\0') {
      FUN_130008c50(param_1);
    }
    FUN_130009e30(param_1);
    goto code_r0x000130009341;
  case 5:
    goto code_r0x00013000923b;
  case 8:
    lVar16 = *param_3;
    lVar12 = param_3[1];
    piVar4 = (int *)param_3[2];
    puVar2 = (undefined8 *)param_3[3];
    lVar13 = param_3[4];
    if (lVar16 == 0) {
      auStack_1e8[0] = *(ushort *)(param_1 + 0x100) ^ 1;
      iVar10 = FUN_130008b50(&UNK_13000dc00,param_1,auStack_1e8,FUN_130008d70);
      if (iVar10 != 0) {
        *(ushort *)(param_1 + 0x100) = auStack_1e8[0] ^ 1;
      }
code_r0x000130009596:
      if ((char)lVar13 != '\0') {
        auStack_58[0] = (ulonglong)*(ushort *)(param_1 + 0x100);
        uStack_1f8 = 0x41;
        func_0x00013000a478(*(undefined8 *)(param_1 + 0xf8),0xfffffffffffffffd,auStack_58,8);
      }
    }
    else {
      iVar10 = func_0x00013000b832(lVar16,&UNK_13000dd80);
      if (iVar10 == 0) {
        if ((int)lVar12 == 3) {
          uVar1 = *(ushort *)(param_1 + 0x100);
          uVar17 = uVar1 | 1;
          if (*piVar4 != 0) {
            uVar17 = uVar1 & 0xfffe;
          }
          *(ushort *)(param_1 + 0x100) = uVar17;
          goto code_r0x000130009596;
        }
        uVar20 = 2;
      }
      else {
        iVar10 = func_0x00013000b832(lVar16,&UNK_13000dd98);
        if (iVar10 == 0) {
          if ((int)lVar12 == 3) {
            uVar1 = *(ushort *)(param_1 + 0x100);
            uVar17 = uVar1 | 1;
            if (*piVar4 == 0) {
              uVar17 = uVar1 & 0xfffe;
            }
            *(ushort *)(param_1 + 0x100) = uVar17;
            goto code_r0x000130009596;
          }
          uVar20 = 2;
        }
        else {
          uVar20 = 1;
        }
      }
      if (puVar2 != (undefined8 *)0x0) {
        *puVar2 = uVar20;
      }
    }
    break;
  case 10:
    FUN_130001010(param_1,*param_3);
    break;
  case 0xb:
    FUN_130004c90(param_1,*param_3);
    break;
  case 0xc:
    func_0x000130008240(*param_3);
    break;
  case 0xd:
    FUN_130008180(param_1,*param_3);
    break;
  case 0xe:
    FUN_130008260(param_1,*param_3,param_3[1]);
    break;
  case 0xf:
    _guard_check_icall(*param_3,param_3[1]);
    break;
  case 0x11:
    func_0x0001300079f0(*param_3);
    break;
  case 0x13:
    func_0x000130008140(*param_3,param_3[1]);
    break;
  case 0x25:
    lVar16 = *param_3;
    cVar8 = FUN_130006020(lVar16,1);
    if (cVar8 == '\0') {
      FUN_130006020(lVar16,0);
    }
    goto code_r0x000130009341;
  case 0x28:
    FUN_130007490(*param_3,param_3[1]);
    break;
  case 0x2b:
    FUN_1300078c0(*param_3);
    break;
  case 0x2d:
    plVar19 = (longlong *)*param_3;
    func_0x000130003380(auStack_1c8);
    iVar10 = func_0x00013000a56e(auStack_1c8,*plVar19);
    if (iVar10 != 0) {
      cVar8 = FUN_130006020(auStack_1c8,0);
      if (cVar8 != '\0') {
        lStack_1b8 = (ulonglong)uStack_1ae + lStack_1b8;
        goto code_r0x000130009338;
      }
      FUN_130006020(auStack_1c8,1);
    }
    goto code_r0x000130009341;
  case 0x2f:
    func_0x000130007450(*param_3);
    break;
  case 0x37:
    FUN_130006210(*param_3,param_3[1]);
    goto code_r0x000130009341;
  case 0x3c:
    puVar3 = (undefined4 *)*param_3;
    uVar11 = func_0x000130007480(param_3[1]);
    *puVar3 = uVar11;
    break;
  case 0x51:
    plVar19 = (longlong *)*param_3;
    lStack_1b8 = FUN_130004880(param_1,param_3[1]);
code_r0x000130009338:
    *plVar19 = lStack_1b8;
    goto code_r0x000130009341;
  case 0x56:
    lVar16 = *(longlong *)(param_1 + 0x10);
    lVar12 = func_0x00013000a622(1,auStack_58,0x10);
    if (lVar12 == 0) {
      auStack_58[0] = auStack_58[0] & 0xffffffffffffff00;
    }
    puStack_1e0 = (undefined *)0x0;
    lStack_1d8 = 0;
    uStack_1d0 = 0;
    lVar13 = func_0x00013000b838(auStack_58);
    lVar12 = lVar13 + 1;
    puVar14 = (undefined *)0x0;
    if (lVar12 != 0) {
      puVar14 = (undefined *)func_0x00013000a4ae(&puStack_1e0,0,lVar12,1);
      puStack_1e0 = puVar14;
    }
    lStack_1d8 = lVar12;
    func_0x00013000b820(puVar14,auStack_58,lVar13);
    lVar6 = lStack_1d8;
    puVar14 = puStack_1e0;
    puStack_1e0[lVar13] = 0;
    lVar12 = 0;
    puVar2 = *(undefined8 **)(lVar16 + 0x18);
    pcVar15 = (char *)*puVar2;
    while( true ) {
      if (pcVar15 == (char *)0x0) {
        if (*under_debugger_exref == (code)0x0) {
          func_0x00013000a4a2(0x2860);
          pcVar5 = (code *)swi(3);
          (*pcVar5)();
          return;
        }
        pcVar5 = (code *)swi(3);
        (*pcVar5)();
        return;
      }
      if (*pcVar15 == '-') {
        pcVar15 = pcVar15 + 1;
      }
      puVar18 = &UNK_13000cee9;
      if (lVar6 != 0) {
        puVar18 = puVar14;
      }
      iVar10 = func_0x00013000b832(puVar18,pcVar15);
      if (iVar10 == 0) break;
      lVar12 = lVar12 + 1;
      pcVar15 = (char *)puVar2[lVar12];
    }
    if (puVar14 != (undefined *)0x0) {
      lStack_1d8 = 0;
      func_0x00013000a4a8(puVar14);
    }
    *(int *)(param_1 + 0x118) = (int)lVar12;
    FUN_13000a1e0(param_1,0);
    uVar7 = func_0x00013000a5c2(8);
    func_0x00013000a160(param_1,uVar7);
    goto code_r0x00013000923b;
  case 0x5a:
    func_0x00013000a160(param_1,(int)*param_3);
    goto code_r0x000130009341;
  case 0x5e:
    FUN_13000a2d0(*param_3);
    goto code_r0x000130009341;
  case 0x60:
    if ((*(int *)(*(longlong *)(*(longlong *)(unaff_GS_OFFSET + 0x58) + (ulonglong)__tls_index * 8)
                 + 4) < iRam0000000130011dd0) &&
       (FUN_13000a924(0x130011dd0), iRam0000000130011dd0 == -1)) {
      uRam0000000130011d70 = *(undefined8 *)(param_1 + 0xf8);
      uRam0000000130011d78 = 0x53;
      uRam0000000130011d80 = 0xffffffffffffffff;
      uRam0000000130011d88 = *(undefined8 *)(param_1 + 0xf8);
      uRam0000000130011d90 = 0x241;
      uRam0000000130011d98 = 0xfffffffffffffffd;
      uRam0000000130011da0 = *(undefined8 *)(param_1 + 0xf8);
      uRam0000000130011da8 = 0x2241;
      uRam0000000130011db0 = 0;
      uRam0000000130011db8 = *(undefined8 *)(param_1 + 0xf8);
      uRam0000000130011dc0 = 0x2243;
      uRam0000000130011dc8 = 0;
      FUN_13000a8b8(0x130011dd0);
    }
    func_0x00013000a6c4(param_3,0x130011d70,4);
  }
  FUN_13000a830(uStack_48 ^ (ulonglong)auStack_218);
  return;
code_r0x00013000923b:
  uVar9 = func_0x00013000a4ba(*(undefined8 *)(param_1 + 0xf8),0xfffffffffffffffd,0x41);
  *(undefined2 *)(param_1 + 0x100) = uVar9;
  lVar16 = func_0x00013000a634(**(undefined8 **)(param_1 + 0xd0),param_1 + 0x80,0xffffffffffffffff,
                               0x53);
  if (0 < lVar16) {
    FUN_1300089a0(param_1 + 0x78,0);
  }
  goto code_r0x000130009341;
}

