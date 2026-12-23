// requested: 0x180001310
// resolved: FUN_180001310 @ 180001310


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_180001310(void)

{
  longlong lVar1;
  ulonglong uVar2;
  bool bVar3;
  undefined4 uVar4;
  char cVar5;
  int iVar6;
  undefined8 *puVar7;
  undefined8 uVar8;
  longlong *plVar9;
  longlong lVar10;
  undefined *puVar11;
  undefined *puVar12;
  undefined1 auStack_1f8 [32];
  longlong lStack_1d8;
  longlong lStack_1d0;
  undefined4 uStack_1c8;
  undefined8 *puStack_1b8;
  undefined *puStack_1b0;
  longlong lStack_1a8;
  undefined8 uStack_1a0;
  undefined4 uStack_198;
  undefined4 uStack_194;
  undefined *puStack_190;
  undefined4 uStack_188;
  uint uStack_184;
  undefined *puStack_180;
  undefined8 uStack_178;
  undefined8 uStack_170;
  undefined4 uStack_168;
  undefined4 uStack_164;
  undefined8 uStack_160;
  undefined4 uStack_158;
  undefined4 uStack_154;
  undefined8 uStack_150;
  undefined4 uStack_148;
  undefined4 uStack_144;
  undefined1 auStack_138 [92];
  ushort uStack_dc;
  ulonglong uStack_38;
  
  uStack_38 = _DAT_18002db80 ^ (ulonglong)auStack_1f8;
  puStack_1b8 = (undefined8 *)((ulonglong)puStack_1b8 & 0xffffffff00000000);
  puVar7 = (undefined8 *)func_0x000180020550(0x630);
  puStack_1b8 = puVar7;
  if (puVar7 == (undefined8 *)0x0) {
    puVar7 = (undefined8 *)0x0;
  }
  else {
    uVar8 = func_0x0001800205c2();
    puVar7[1] = uVar8;
    uVar8 = func_0x0001800205c8();
    puVar7[2] = uVar8;
    uVar8 = func_0x0001800205ce();
    puVar7[3] = uVar8;
    puVar7[4] = 0;
    puVar7[5] = 0;
    puVar7[6] = 0;
    puVar7[7] = 0;
    puVar7[8] = 0;
    puVar7[9] = 0;
    puVar7[10] = 0;
    puVar7[0xb] = 0;
    puVar7[0xc] = 0;
    puVar7[0xe] = 0;
    *(undefined1 *)(puVar7 + 0x1a) = 0;
    *(undefined4 *)(puVar7 + 0x1b) = 0;
    uStack_198 = 0x1f;
    puStack_190 = &UNK_180023ff4;
    uStack_188 = 0;
    puStack_180 = &UNK_180023ffc;
    uStack_178 = 0x23fa184d0000;
    uStack_170 = 0x18002cb30;
    uStack_168 = 1;
    uStack_160 = 0x18002cb70;
    uStack_158 = 0x4c;
    uStack_154 = 0x1000;
    uStack_150 = 0;
    uStack_148 = 0x10000;
    puVar7[0xf] = CONCAT44(uStack_194,0x1f);
    puVar7[0x10] = &UNK_180023ff4;
    puVar7[0x11] = (ulonglong)uStack_184 << 0x20;
    puVar7[0x12] = &UNK_180023ffc;
    puVar7[0x13] = 0x23fa184d0000;
    puVar7[0x14] = 0x18002cb30;
    puVar7[0x15] = CONCAT44(uStack_164,1);
    puVar7[0x16] = 0x18002cb70;
    *(undefined4 *)(puVar7 + 0x17) = 0x4c;
    *(undefined4 *)((longlong)puVar7 + 0xbc) = 0x1000;
    *(undefined4 *)(puVar7 + 0x18) = 0;
    *(undefined4 *)((longlong)puVar7 + 0xc4) = 0;
    puVar7[0x19] = CONCAT44(uStack_144,0x10000);
    *(undefined1 *)((longlong)puVar7 + 0xd1) = 0xcc;
    puVar7[0x18] = (undefined1 *)((longlong)puVar7 + 0xd1);
    *(undefined1 *)(puVar7 + 0x19) = 1;
    *puVar7 = &UNK_180023ee8;
    puVar7[0xd] = &UNK_180023f20;
    FUN_180007090(puVar7 + 0x1c);
    puVar7[0xc4] = 0;
    *(undefined2 *)(puVar7 + 0xc5) = 0;
  }
  plVar9 = (longlong *)func_0x0001800205d4(0x18002dca0,puVar7);
  uVar4 = uRam000000018002dca0;
  puVar12 = &UNK_1800236a7;
  if ((*(uint *)debug_exref & 0x10000) != 0) {
    puStack_1b0 = (undefined *)0x0;
    lStack_1a8 = 0;
    uStack_1a0 = 0;
    puStack_1b8 = (undefined8 *)CONCAT44(puStack_1b8._4_4_,1);
    lVar10 = plVar9[0x12];
    lVar1 = plVar9[0x10];
    puVar11 = &UNK_1800236a7;
    if ((*(byte *)(plVar9 + 0x13) & 1) != 0) {
      puVar11 = &UNK_180023708;
    }
    uVar8 = func_0x000180020574();
    uStack_1c8 = uVar4;
    lStack_1d8 = lVar1;
    lStack_1d0 = lVar10;
    FUN_180004e70(&puStack_1b0,&UNK_180023710,uVar8,puVar11);
    puVar11 = &UNK_180024145;
    if (lStack_1a8 != 0) {
      puVar11 = puStack_1b0;
    }
    FUN_180003730(&UNK_180023fb0,puVar11);
    if (puStack_1b0 != (undefined *)0x0) {
      lStack_1a8 = 0;
      func_0x000180020544();
    }
  }
  cVar5 = FUN_1800135e0();
  if (cVar5 == '\0') {
code_r0x000180001716:
    if (plVar9 != (longlong *)0x0) {
      (**(code **)(*plVar9 + 8))(plVar9,1);
    }
  }
  else {
    cVar5 = func_0x00018002058c();
    if (((cVar5 != '\0') && (cVar5 = func_0x0001800205b0(), cVar5 == '\0')) &&
       (cVar5 = func_0x00018002056e(3,0x100), cVar5 == '\0')) {
      lVar10 = func_0x0001800205c2();
      iVar6 = func_0x000180020568(5);
      if ((iVar6 == 0xb) && ((*(int *)(lVar10 + 4) == 0 || (*(int *)(lVar10 + 4) == -1)))) {
        func_0x00018002057a(&puStack_1b8,&UNK_180023d70,0,0);
        lVar10 = func_0x000180020580(puStack_1b8,auStack_138,0xf8);
        if ((lVar10 < 1) || (((uStack_dc & 0xfffc) != 0 || (uStack_dc == 1))))
        goto code_r0x00018000161a;
        bVar3 = true;
      }
      else {
code_r0x00018000161a:
        bVar3 = false;
      }
      if (!bVar3) goto code_r0x000180001716;
    }
    plVar9[0x13] = plVar9[0x13] | 0x100000000000;
    uVar2 = plVar9[0x13];
    *(undefined1 *)((longlong)plVar9 + 0xc9) = 0xb;
    uVar4 = uRam000000018002dca0;
    if ((*(uint *)debug_exref & 0x10000) != 0) {
      puStack_1b0 = (undefined *)0x0;
      lStack_1a8 = 0;
      uStack_1a0 = 0;
      puStack_1b8 = (undefined8 *)CONCAT44(puStack_1b8._4_4_,2);
      lVar10 = plVar9[0x12];
      lVar1 = plVar9[0x10];
      uVar8 = func_0x000180020574();
      if ((uVar2 & 1) != 0) {
        puVar12 = &UNK_180023708;
      }
      uStack_1c8 = uVar4;
      lStack_1d8 = lVar1;
      lStack_1d0 = lVar10;
      FUN_180004e70(&puStack_1b0,&UNK_180023710,uVar8,puVar12);
      puVar12 = &UNK_180024145;
      if (lStack_1a8 != 0) {
        puVar12 = puStack_1b0;
      }
      FUN_180003730(&UNK_180023fd0,puVar12);
      if (puStack_1b0 != (undefined *)0x0) {
        lStack_1a8 = 0;
        func_0x000180020544();
      }
    }
    func_0x0001800205b6(8,plVar9 + 0xd,plVar9,0);
    *(longlong **)dbg_exref = plVar9 + 0xf;
  }
  FUN_180020850(uStack_38 ^ (ulonglong)auStack_1f8);
  return;
}

