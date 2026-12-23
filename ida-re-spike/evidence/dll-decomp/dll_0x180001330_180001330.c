// requested: 0x180001330
// resolved: FUN_180001330 @ 180001330


longlong * FUN_180001330(void)

{
  longlong lVar1;
  longlong lVar2;
  undefined4 uVar3;
  char cVar4;
  undefined8 *puVar5;
  undefined8 uVar6;
  longlong *plVar7;
  longlong *plVar8;
  undefined *puVar9;
  undefined *puVar10;
  undefined *puStack_98;
  longlong lStack_90;
  undefined8 uStack_88;
  undefined4 uStack_80;
  undefined4 uStack_7c;
  undefined *puStack_78;
  undefined4 uStack_70;
  undefined4 uStack_6c;
  undefined *puStack_68;
  undefined8 uStack_60;
  undefined8 uStack_58;
  undefined4 uStack_50;
  undefined4 uStack_4c;
  undefined8 uStack_48;
  undefined4 uStack_40;
  undefined4 uStack_3c;
  undefined8 uStack_38;
  undefined4 uStack_30;
  undefined4 uStack_2c;
  
  puVar5 = (undefined8 *)func_0x000180020c60(0x1078);
  if (puVar5 == (undefined8 *)0x0) {
    puVar5 = (undefined8 *)0x0;
  }
  else {
    uVar6 = func_0x000180020d0e();
    puVar5[1] = uVar6;
    uVar6 = func_0x000180020d14();
    puVar5[2] = uVar6;
    uVar6 = func_0x000180020d1a();
    puVar5[3] = uVar6;
    puVar5[4] = 0;
    puVar5[5] = 0;
    puVar5[6] = 0;
    puVar5[7] = 0;
    puVar5[8] = 0;
    puVar5[9] = 0;
    puVar5[10] = 0;
    puVar5[0xb] = 0;
    puVar5[0xc] = 0;
    puVar5[0xe] = 0;
    *(undefined1 *)(puVar5 + 0x1a) = 0;
    *(undefined4 *)(puVar5 + 0x1b) = 0;
    uStack_80 = 0x1f;
    puStack_78 = &UNK_18002607c;
    uStack_70 = 9;
    puStack_68 = &UNK_180026304;
    uStack_60 = 0x23fa09417051;
    uStack_58 = 0x18002fbb0;
    uStack_50 = 1;
    uStack_48 = 0x18002fbf0;
    uStack_40 = 0x4c;
    uStack_3c = 0x1000;
    uStack_38 = 0;
    uStack_30 = 0x1030000;
    puVar5[0xf] = CONCAT44(uStack_7c,0x1f);
    puVar5[0x10] = &UNK_18002607c;
    puVar5[0x11] = CONCAT44(uStack_6c,9);
    puVar5[0x12] = &UNK_180026304;
    puVar5[0x13] = 0x23fa09417051;
    puVar5[0x14] = 0x18002fbb0;
    puVar5[0x15] = CONCAT44(uStack_4c,1);
    puVar5[0x16] = 0x18002fbf0;
    *(undefined4 *)(puVar5 + 0x17) = 0x4c;
    *(undefined4 *)((longlong)puVar5 + 0xbc) = 0x1000;
    *(undefined4 *)(puVar5 + 0x18) = 0;
    *(undefined4 *)((longlong)puVar5 + 0xc4) = 0;
    puVar5[0x19] = CONCAT44(uStack_2c,0x1030000);
    *(undefined1 *)((longlong)puVar5 + 0xd1) = 0xcc;
    puVar5[0x18] = (undefined1 *)((longlong)puVar5 + 0xd1);
    *(undefined1 *)(puVar5 + 0x19) = 1;
    *puVar5 = &UNK_180025cf8;
    puVar5[0xd] = &UNK_180025d30;
    FUN_180008550(puVar5 + 0x1c);
    puVar5[0x1e8] = 0;
    puVar5[0x1e7] = &UNK_1800257b0;
    puVar5[0x1e9] = puVar5;
    puVar5[0x1eb] = 0;
    puVar5[0x1ea] = &UNK_180025ce8;
    puVar5[0x1ec] = puVar5;
    func_0x000180023b06(puVar5 + 0x1ed,0,0x104);
    *(undefined4 *)((longlong)puVar5 + 0x106c) = 0;
    *(undefined4 *)(puVar5 + 0x20e) = 0x80;
    *(undefined2 *)((longlong)puVar5 + 0x1074) = 0;
  }
  plVar7 = (longlong *)func_0x000180020d20(0x180030f70,puVar5);
  uVar3 = uRam0000000180030f70;
  puVar10 = &UNK_180025740;
  if ((*(uint *)debug_exref & 0x10000) != 0) {
    puStack_98 = (undefined *)0x0;
    lStack_90 = 0;
    uStack_88 = 0;
    lVar1 = plVar7[0x12];
    lVar2 = plVar7[0x10];
    puVar9 = &UNK_180025740;
    if ((*(byte *)(plVar7 + 0x13) & 1) != 0) {
      puVar9 = &UNK_1800257c0;
    }
    uVar6 = func_0x000180020c96();
    FUN_180005230(&puStack_98,&UNK_1800257c8,uVar6,puVar9,lVar2,lVar1,uVar3);
    puVar9 = &UNK_18002644d;
    if (lStack_90 != 0) {
      puVar9 = puStack_98;
    }
    FUN_180002c10(&UNK_1800262c0,puVar9);
    if (puStack_98 != (undefined *)0x0) {
      lStack_90 = 0;
      func_0x000180020c24();
    }
  }
  cVar4 = FUN_180002dc0(plVar7);
  uVar3 = uRam0000000180030f70;
  if (cVar4 == '\0') {
    if (plVar7 != (longlong *)0x0) {
      (**(code **)(*plVar7 + 8))(plVar7,1);
    }
    plVar7 = (longlong *)0x0;
  }
  else {
    if ((*(uint *)debug_exref & 0x10000) != 0) {
      puStack_98 = (undefined *)0x0;
      lStack_90 = 0;
      uStack_88 = 0;
      lVar1 = plVar7[0x12];
      lVar2 = plVar7[0x10];
      if ((*(byte *)(plVar7 + 0x13) & 1) != 0) {
        puVar10 = &UNK_1800257c0;
      }
      uVar6 = func_0x000180020c96();
      FUN_180005230(&puStack_98,&UNK_1800257c8,uVar6,puVar10,lVar2,lVar1,uVar3);
      puVar10 = &UNK_18002644d;
      if (lStack_90 != 0) {
        puVar10 = puStack_98;
      }
      FUN_180002c10(&UNK_1800262e0,puVar10);
      if (puStack_98 != (undefined *)0x0) {
        lStack_90 = 0;
        func_0x000180020c24();
      }
    }
    plVar8 = plVar7 + 0xd;
    if (plVar7 == (longlong *)0x0) {
      plVar8 = (longlong *)0x0;
    }
    func_0x000180020d02(8,plVar8,plVar7,0);
    *(longlong **)dbg_exref = plVar7 + 0xf;
  }
  return plVar7;
}

