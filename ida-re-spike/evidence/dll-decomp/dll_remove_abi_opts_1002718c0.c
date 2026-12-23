// requested: remove_abi_opts
// resolved: remove_abi_opts @ 1002718c0


/* WARNING: Removing unreachable block (ram,0x00010026cbb9) */

undefined8 remove_abi_opts(longlong param_1,byte param_2)

{
  bool bVar1;
  bool bVar2;
  char cVar3;
  longlong lVar4;
  undefined *puVar5;
  ulonglong uVar6;
  undefined8 uVar7;
  ulonglong uVar8;
  ulonglong uVar9;
  longlong lVar10;
  ulonglong uVar11;
  undefined1 uStack_88;
  undefined7 uStack_87;
  undefined1 uStack_80;
  undefined1 uStack_7f;
  undefined2 uStack_7e;
  undefined4 uStack_7c;
  undefined8 uStack_78;
  undefined *puStack_70;
  longlong lStack_68;
  undefined8 uStack_60;
  undefined *puStack_58;
  longlong lStack_50;
  undefined8 uStack_48;
  
  puStack_58 = (undefined *)0x0;
  lStack_50 = 0;
  uStack_48 = 0;
  get_abi_name(&puStack_58);
  puStack_70 = (undefined *)0x0;
  lStack_68 = 0;
  uStack_60 = 0;
  if (param_1 != 0) {
    lVar4 = func_0x0001015f0e20(param_1);
    lVar10 = lVar4 + 1;
    puVar5 = (undefined *)0x0;
    if (lVar10 != 0) {
      puVar5 = (undefined *)qvector_reserve(&puStack_70,0,lVar10,1);
      puStack_70 = puVar5;
    }
    lStack_68 = lVar10;
    func_0x0001015f0dc6(puVar5,param_1,lVar4);
    puStack_70[lVar4] = 0;
  }
  bVar2 = false;
  bVar1 = false;
  uVar11 = 0;
  lVar10 = lStack_68;
  do {
    uVar8 = lVar10 - 1;
    if (lVar10 == 0) {
      uVar8 = 0;
    }
    if (uVar8 < uVar11) {
code_r0x00010026cb1a:
      uVar8 = 0xffffffffffffffff;
    }
    else {
      puVar5 = &UNK_10198c24b;
      if (lVar10 != 0) {
        puVar5 = puStack_70;
      }
      lVar4 = func_0x0001015f0dd2(puVar5 + uVar11,0x2d);
      lVar10 = lStack_68;
      if (lVar4 == 0) goto code_r0x00010026cb1a;
      uVar8 = lVar4 - (longlong)puVar5;
    }
    if (uVar11 < uVar8) {
      uVar6 = lVar10 - 1;
      if (lVar10 == 0) {
        uVar6 = 0;
      }
      uVar9 = uVar8;
      if (uVar6 < uVar8) {
        uVar9 = uVar6;
      }
      uVar6 = uVar9;
      if (uVar11 < uVar9) {
        uVar6 = uVar11;
      }
      puVar5 = &UNK_10198c24b;
      if (lVar10 != 0) {
        puVar5 = puStack_70;
      }
      lVar10 = uVar9 - uVar6;
      uStack_88 = 0;
      uStack_87 = 0;
      uStack_80 = 0;
      uStack_7f = 0;
      uStack_7e = 0;
      uStack_7c = 0;
      uStack_78 = 0;
      if (lVar10 != 0) {
        lVar4 = lVar10 + 1;
        uVar7 = 0;
        if (lVar4 != 0) {
          uVar7 = qvector_reserve(&uStack_88,0,lVar4,1);
          uStack_88 = (undefined1)uVar7;
          uStack_87 = (undefined7)((ulonglong)uVar7 >> 8);
        }
        uStack_80 = (undefined1)lVar4;
        uStack_7f = (undefined1)((ulonglong)lVar4 >> 8);
        uStack_7e = (undefined2)((ulonglong)lVar4 >> 0x10);
        uStack_7c = (undefined4)((ulonglong)lVar4 >> 0x20);
        func_0x0001015f0dc6(uVar7,puVar5 + uVar6,lVar10);
        *(undefined1 *)(CONCAT71(uStack_87,uStack_88) + lVar10) = 0;
      }
      cVar3 = FUN_100262560(&puStack_58);
      bVar1 = bVar2;
      if (cVar3 != '\0') {
        bVar1 = true;
      }
      if (CONCAT71(uStack_87,uStack_88) != 0) {
        uStack_80 = 0;
        uStack_7f = 0;
        uStack_7e = 0;
        uStack_7c = 0;
        func_0x0001003afc60();
      }
      lVar10 = lStack_68;
      bVar2 = bVar1;
    }
    uVar11 = uVar8 + 1;
  } while (uVar8 != 0xffffffffffffffff);
  if (bVar1) {
    puVar5 = &UNK_10198c24b;
    if (lStack_50 != 0) {
      puVar5 = puStack_58;
    }
    uStack_87 = 0;
    uStack_80 = 0;
    uStack_7f = 0;
    uStack_7c = 0;
    uStack_88 = 0;
    cVar3 = set_compiler(&uStack_88,(uint)param_2 << 3 | 4,puVar5);
    if (cVar3 != '\0') {
      uVar7 = 1;
      goto code_r0x00010026cc41;
    }
  }
  uVar7 = 0;
code_r0x00010026cc41:
  if (puStack_70 != (undefined *)0x0) {
    lStack_68 = 0;
    func_0x0001003afc60();
    puStack_70 = (undefined *)0x0;
    uStack_60 = 0;
  }
  if (puStack_58 != (undefined *)0x0) {
    lStack_50 = 0;
    func_0x0001003afc60();
  }
  return uVar7;
}

