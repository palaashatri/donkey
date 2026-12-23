// requested: guess_tinfo
// resolved: guess_tinfo @ 1002711a0


ulonglong guess_tinfo(undefined8 *param_1,longlong param_2)

{
  undefined8 uVar1;
  code *pcVar2;
  longlong lVar3;
  char cVar4;
  uint uVar5;
  uint uVar6;
  longlong lVar7;
  undefined8 uVar8;
  longlong lVar9;
  ulonglong uVar10;
  longlong lVar11;
  undefined *puVar12;
  undefined1 auStackX_18 [8];
  undefined8 in_stack_ffffffffffffff18;
  undefined *puStack_d8;
  longlong lStack_d0;
  undefined8 uStack_c8;
  undefined8 uStack_b8;
  undefined8 uStack_b0;
  longlong lStack_a8;
  undefined8 uStack_a0;
  undefined8 uStack_98;
  longlong lStack_90;
  undefined8 uStack_88;
  undefined8 uStack_80;
  undefined8 uStack_78;
  undefined8 uStack_70;
  undefined8 uStack_48;
  undefined4 uStack_40;
  undefined8 uStack_38;
  undefined1 uStack_30;
  
  lVar3 = lRam0000000101fddb40;
                    /* 0x2711a0  861  guess_tinfo */
  uVar6 = (uint)((ulonglong)in_stack_ffffffffffffff18 >> 0x20);
  uVar8 = *(undefined8 *)(lRam0000000101fddb40 + 0x668);
  cVar4 = FUN_1002657c0(uVar8,param_1,param_2);
  if (cVar4 != '\0') {
    return 2;
  }
  puStack_d8 = (undefined *)0x0;
  lStack_d0 = 0;
  uStack_c8 = 0;
  cVar4 = func_0x0001001f5720(uVar8);
  if ((cVar4 == '\0') && (cVar4 = func_0x0001001f8a30(uVar8,&puStack_d8,param_2), cVar4 != '\0')) {
    uStack_b8 = 0;
    uStack_b0 = 0;
    lStack_a8 = 0;
    uStack_a0 = 0;
    uStack_98 = 0;
    lStack_90 = 0;
    uStack_88 = 0;
    uStack_80 = 0;
    uStack_78 = 0;
    uStack_70 = 0;
    uStack_48 = 1;
    uStack_40 = 0xffffffff;
    uStack_38 = 0;
    uStack_30 = 0;
    puVar12 = &UNK_10198c24b;
    if (lStack_d0 != 0) {
      puVar12 = puStack_d8;
    }
    lVar7 = FUN_1001f8ed0(uVar8,&uStack_b8,puVar12,0);
    if (lVar7 != 0) {
      uVar8 = *param_1;
      *param_1 = uStack_78;
      uStack_78 = uVar8;
      clear_tinfo_t(&uStack_78);
      if (lStack_90 != 0) {
        uStack_88 = 0;
        func_0x0001003afc60();
        lStack_90 = 0;
        uStack_80 = 0;
      }
      if (lStack_a8 != 0) {
        uStack_a0 = 0;
        func_0x0001003afc60();
        lStack_a8 = 0;
        uStack_98 = 0;
      }
      if (puStack_d8 == (undefined *)0x0) {
        return 2;
      }
      lStack_d0 = 0;
      func_0x0001003afc60();
      return 2;
    }
    clear_tinfo_t(&uStack_78);
    if (lStack_90 != 0) {
      uStack_88 = 0;
      func_0x0001003afc60();
      lStack_90 = 0;
      uStack_80 = 0;
    }
    if (lStack_a8 != 0) {
      uStack_a0 = 0;
      func_0x0001003afc60();
    }
  }
  else {
    uVar1 = *(undefined8 *)(lVar3 + 0x730);
    lVar7 = func_0x0001001824a0(uVar1,&puStack_d8,param_2);
    if ((0 < lVar7) && (lVar7 = FUN_1001821d0(uVar1,auStackX_18,puStack_d8), lVar7 != 0)) {
      cVar4 = func_0x0001001f5720(uVar8);
      if (cVar4 == '\0') {
        if (under_debugger == '\0') {
          interr(0xbd6);
          pcVar2 = (code *)swi(3);
          uVar10 = (*pcVar2)();
          return uVar10;
        }
        pcVar2 = (code *)swi(3);
        uVar10 = (*pcVar2)();
        return uVar10;
      }
      puVar12 = &UNK_10198c24b;
      if (lStack_d0 != 0) {
        puVar12 = puStack_d8;
      }
      lVar9 = func_0x0001015f0dd8(puVar12,0x2e);
      lVar11 = lVar9 + 1;
      if (lVar9 == 0) {
        lVar11 = 0;
      }
      lVar9 = 0;
      if ((*(byte *)(lVar7 + 0x1c) & 2) == 0) {
        lVar9 = *(longlong *)(lVar7 + 8);
      }
      uVar6 = FUN_1002682b0(*(undefined8 *)(lVar3 + 0x650),param_2,*(undefined4 *)(lVar7 + 0x18),
                            *(longlong *)(lVar7 + 0x10) - lVar9,lVar11,param_1);
      if (puStack_d8 == (undefined *)0x0) {
        return (ulonglong)uVar6;
      }
      lStack_d0 = 0;
      func_0x0001003afc60();
      return (ulonglong)uVar6;
    }
  }
  puVar12 = &UNK_10198c24b;
  if (lStack_d0 != 0) {
    puVar12 = puStack_d8;
  }
  cVar4 = segtype(param_2);
  if (cVar4 != '\x01') {
    if (cVar4 == '\x06') {
      if (puStack_d8 != (undefined *)0x0) {
        lStack_d0 = 0;
        func_0x0001003afc60();
      }
      return 0;
    }
    if ((cVar4 != '\n') && (cVar4 != '\v')) {
      uVar5 = get_flags_ex(param_2,4);
      if ((uVar5 & 0x600) != 0x400) {
        uVar6 = FUN_100261ae0(lVar3,param_2,puVar12,param_1,(ulonglong)uVar6 << 0x20);
        if (puStack_d8 == (undefined *)0x0) {
          return (ulonglong)uVar6;
        }
        lStack_d0 = 0;
        func_0x0001003afc60();
        return (ulonglong)uVar6;
      }
      lVar7 = get_item_end(param_2);
      uVar8 = get_flags_ex(param_2,4);
      uVar6 = FUN_1002682b0(*(undefined8 *)(lVar3 + 0x650),param_2,uVar8,lVar7 - param_2,puVar12,
                            param_1);
      if (puStack_d8 == (undefined *)0x0) {
        return (ulonglong)uVar6;
      }
      lStack_d0 = 0;
      func_0x0001003afc60();
      return (ulonglong)uVar6;
    }
  }
  uVar6 = FUN_10026b160(*(undefined8 *)(lVar3 + 0x650),param_2,cVar4,puVar12,param_1);
  if (puStack_d8 != (undefined *)0x0) {
    lStack_d0 = 0;
    func_0x0001003afc60();
  }
  return (ulonglong)uVar6;
}

