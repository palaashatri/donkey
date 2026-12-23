// requested: 0x130003d00
// resolved: FUN_130003d00 @ 130003d00


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_130003d00(longlong param_1,undefined8 param_2,longlong *param_3)

{
  undefined8 *puVar1;
  undefined4 *puVar2;
  code *pcVar3;
  longlong lVar4;
  char cVar5;
  int iVar6;
  uint uVar7;
  undefined4 uVar8;
  longlong lVar9;
  longlong lVar10;
  undefined *puVar11;
  char *pcVar12;
  longlong lVar13;
  undefined *puVar14;
  longlong unaff_GS_OFFSET;
  bool bVar15;
  undefined1 auStack_b8 [32];
  undefined4 uStack_98;
  ushort auStack_88 [4];
  undefined *puStack_80;
  longlong lStack_78;
  undefined8 uStack_70;
  ulonglong uStack_68;
  ulonglong uStack_60;
  undefined1 auStack_58 [16];
  ulonglong uStack_48;
  
  uStack_48 = _DAT_13000c0c0 ^ (ulonglong)auStack_b8;
  switch(param_2) {
  case 0:
    func_0x000130004fde(param_1 + 0x78,&UNK_130009c48,0,1);
    func_0x000130004fd8(3,0x20,1);
    goto code_r0x000130003d79;
  case 1:
    FUN_130003b40(param_1 + 0xa0);
    func_0x00013000504a(uRam000000013000c140);
    goto code_r0x000130003d79;
  case 2:
    *(int *)(param_1 + 0xec) = (int)*param_3;
  default:
    goto code_r0x000130003d79;
  case 4:
    cVar5 = func_0x000130005068(param_1 + 0x88,&UNK_1300091f0,0);
    if (cVar5 != '\0') {
      puVar11 = &UNK_1300082c0;
      if (*(longlong *)(param_1 + 0x90) == 0) {
        puVar14 = &UNK_1300082c0;
      }
      else {
        puVar14 = *(undefined **)(param_1 + 0x88);
        if (puVar14 == (undefined *)0x0) goto code_r0x000130003e5b;
      }
      lVar13 = func_0x000130006116(puVar14);
      if (lVar13 == 0) {
        *(undefined8 *)(param_1 + 0x90) = 0;
      }
      else {
        FUN_130003980(param_1 + 0x88,puVar14,lVar13);
      }
      if (*(longlong *)(param_1 + 0x90) != 0) {
        puVar11 = *(undefined **)(param_1 + 0x88);
      }
      uStack_98 = 0x53;
      func_0x000130004ff0(**(undefined8 **)(param_1 + 0xd8),0xffffffffffffffff,puVar11,0);
      FUN_130003780(param_1 + 0x80,7);
    }
code_r0x000130003e5b:
    puVar11 = &UNK_1300090a0;
    if ((*(byte *)(param_1 + 0xe8) & 2) == 0) {
      puVar11 = &UNK_130008ec0;
    }
    *(undefined **)(*(longlong *)(param_1 + 0x10) + 0x38) = puVar11;
    uStack_68 = (ulonglong)*(uint *)(param_1 + 0xe8);
    uStack_98 = 0x41;
    func_0x000130004ff0(*(undefined8 *)(param_1 + 0x78),0xffffffffffffffff,&uStack_68,8);
    goto code_r0x000130003d79;
  case 5:
    goto code_r0x000130003fa9;
  case 8:
    lVar13 = param_3[4];
    auStack_88[0] = 0;
    if (*param_3 == 0) {
      bVar15 = (*(uint *)(param_1 + 0xe8) & 1) != 0;
      auStack_88[0] = (ushort)bVar15;
      if ((*(uint *)(param_1 + 0xe8) & 2) != 0) {
        auStack_88[0] = bVar15 | 2;
      }
      FUN_130003940(&UNK_1300096d0,param_1,auStack_88,FUN_130003a40);
      *(undefined4 *)(param_1 + 0xe8) = 0;
      bVar15 = (auStack_88[0] & 1) != 0;
      if (bVar15) {
        *(undefined4 *)(param_1 + 0xe8) = 1;
      }
      uVar7 = 0;
      if ((auStack_88[0] & 2) != 0) {
        uVar7 = bVar15 | 2;
        *(uint *)(param_1 + 0xe8) = uVar7;
      }
      puVar11 = &UNK_1300090a0;
      if ((uVar7 & 2) == 0) {
        puVar11 = &UNK_130008ec0;
      }
      *(undefined **)(*(longlong *)(param_1 + 0x10) + 0x38) = puVar11;
      if ((char)lVar13 != '\0') {
        uStack_60 = (ulonglong)*(uint *)(param_1 + 0xe8);
        uStack_98 = 0x41;
        func_0x000130004ff0(*(undefined8 *)(param_1 + 0x78),0xffffffffffffffff,&uStack_60,8);
      }
    }
    else if ((undefined8 *)param_3[3] != (undefined8 *)0x0) {
      *(undefined8 *)param_3[3] = 1;
    }
    break;
  case 10:
    FUN_1300011a0(param_1,*param_3);
    break;
  case 0xb:
    FUN_130002160(param_1,*param_3);
    break;
  case 0xc:
    FUN_130002d70(param_1,*param_3);
    break;
  case 0xd:
    func_0x000130002d60(*param_3);
    break;
  case 0xe:
    FUN_130002e30(*param_3,param_3[1]);
    break;
  case 0x11:
    func_0x000130002ec0(*param_3);
    break;
  case 0x12:
    FUN_130003080(*param_3);
    break;
  case 0x13:
    func_0x000130003410(*param_3,param_3[1]);
    break;
  case 0x29:
    FUN_130002910(*param_3,param_3[1],param_3[2],param_3[3]);
    break;
  case 0x2a:
    FUN_130002b60(*param_3,param_3[1]);
    break;
  case 0x2e:
    puVar2 = (undefined4 *)*param_3;
    uVar8 = func_0x000130002900(param_3[1],param_3[2]);
    *puVar2 = uVar8;
    break;
  case 0x2f:
    func_0x000130001e20(*param_3);
    break;
  case 0x3b:
    FUN_130001e50(*param_3);
    break;
  case 0x3c:
    puVar2 = (undefined4 *)*param_3;
    uVar8 = func_0x000130002c50(param_3[1]);
    *puVar2 = uVar8;
    break;
  case 0x56:
    lVar13 = *(longlong *)(param_1 + 0x10);
    lVar9 = func_0x000130004fd2(1,auStack_58,0x10);
    if (lVar9 == 0) {
      auStack_58[0] = 0;
    }
    puStack_80 = (undefined *)0x0;
    lStack_78 = 0;
    uStack_70 = 0;
    lVar10 = func_0x000130006116(auStack_58);
    lVar9 = lVar10 + 1;
    puVar11 = (undefined *)0x0;
    if (lVar9 != 0) {
      puVar11 = (undefined *)func_0x000130004f0c(&puStack_80,0,lVar9,1);
      puStack_80 = puVar11;
    }
    lStack_78 = lVar9;
    func_0x0001300060f2(puVar11,auStack_58,lVar10);
    lVar4 = lStack_78;
    puVar11 = puStack_80;
    puStack_80[lVar10] = 0;
    lVar9 = 0;
    puVar1 = *(undefined8 **)(lVar13 + 0x18);
    pcVar12 = (char *)*puVar1;
    while( true ) {
      if (pcVar12 == (char *)0x0) {
        if (*under_debugger_exref == (code)0x0) {
          func_0x000130004ee8(0x2860);
          pcVar3 = (code *)swi(3);
          (*pcVar3)();
          return;
        }
        pcVar3 = (code *)swi(3);
        (*pcVar3)();
        return;
      }
      if (*pcVar12 == '-') {
        pcVar12 = pcVar12 + 1;
      }
      puVar14 = &UNK_1300082c0;
      if (lVar4 != 0) {
        puVar14 = puVar11;
      }
      iVar6 = func_0x000130006110(puVar14,pcVar12);
      if (iVar6 == 0) break;
      lVar9 = lVar9 + 1;
      pcVar12 = (char *)puVar1[lVar9];
    }
    if (puVar11 != (undefined *)0x0) {
      lStack_78 = 0;
      func_0x000130004f00(puVar11);
    }
    *(int *)(param_1 + 0xec) = (int)lVar9;
    goto code_r0x000130003fa9;
  case 0x5e:
    FUN_130004d50(*param_3);
    goto code_r0x000130003d79;
  case 0x5f:
    func_0x000130004fde(param_1 + 0x78,&UNK_130009c48,0,1);
code_r0x000130003d79:
    break;
  case 0x60:
    if ((*(int *)(*(longlong *)(*(longlong *)(unaff_GS_OFFSET + 0x58) + (ulonglong)__tls_index * 8)
                 + 4) < iRam000000013000c178) &&
       (FUN_130005270(0x13000c178), iRam000000013000c178 == -1)) {
      uRam000000013000c148 = *(undefined8 *)(param_1 + 0x78);
      uRam000000013000c150 = 0x53;
      uRam000000013000c158 = 0xffffffffffffffff;
      uRam000000013000c160 = *(undefined8 *)(param_1 + 0x78);
      uRam000000013000c168 = 0x241;
      uRam000000013000c170 = 0xffffffffffffffff;
      FUN_130005204(0x13000c178);
    }
    func_0x00013000507a(param_3,0x13000c148,2);
  }
  FUN_130005120(uStack_48 ^ (ulonglong)auStack_b8);
  return;
code_r0x000130003fa9:
  uVar7 = func_0x000130004fe4(*(undefined8 *)(param_1 + 0x78),0xffffffffffffffff,0x41);
  *(uint *)(param_1 + 0xe8) = uVar7;
  puVar11 = &UNK_1300090a0;
  if ((uVar7 & 2) == 0) {
    puVar11 = &UNK_130008ec0;
  }
  *(undefined **)(*(longlong *)(param_1 + 0x10) + 0x38) = puVar11;
  lVar13 = func_0x000130004fea(**(undefined8 **)(param_1 + 0xd8),param_1 + 0x88,0xffffffffffffffff,
                               0x53);
  if (0 < lVar13) {
    FUN_130003780(param_1 + 0x80,0);
  }
  goto code_r0x000130003d79;
}

