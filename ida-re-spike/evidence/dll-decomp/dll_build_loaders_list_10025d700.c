// requested: build_loaders_list
// resolved: build_loaders_list @ 10025d700


undefined8 build_loaders_list(undefined8 param_1,longlong param_2)

{
  undefined8 uVar1;
  longlong lVar2;
  longlong lVar3;
  longlong lVar4;
  undefined *puStack_98;
  undefined8 *puStack_90;
  undefined *puStack_88;
  undefined8 *puStack_80;
  undefined8 uStack_78;
  undefined8 auStack_68 [2];
  undefined8 uStack_58;
  longlong lStack_50;
  longlong lStack_48;
  undefined8 uStack_40;
  longlong lStack_38;
  longlong lStack_30;
  undefined8 uStack_28;
  
                    /* 0x25d700  115  build_loaders_list */
  lStack_50 = 0;
  lStack_48 = 0;
  uStack_40 = 0;
  lStack_38 = 0;
  lStack_30 = 0;
  uStack_28 = 0;
  uStack_58 = 0;
  auStack_68[0] = param_1;
  if (param_2 != 0) {
    lVar2 = func_0x0001015f0e20(param_2);
    if (lVar2 != 0) {
      lVar4 = lVar2 + 1;
      lVar3 = 0;
      if (lVar4 != 0) {
        lVar3 = qvector_reserve(&lStack_50,0,lVar4,1);
        lStack_50 = lVar3;
      }
      lStack_48 = lVar4;
      func_0x0001015f0dc6(lVar3,param_2,lVar2);
      *(undefined1 *)(lStack_50 + lVar2) = 0;
      goto code_r0x00010025d7a2;
    }
  }
  lStack_48 = 0;
code_r0x00010025d7a2:
  puStack_98 = &UNK_1019b2310;
  puStack_90 = auStack_68;
  FUN_100259f90(uRam0000000101fddb40,&lStack_38);
  FUN_1002598c0(0,0,&UNK_101994d80,&puStack_98);
  puStack_88 = &UNK_1019b2440;
  puStack_80 = auStack_68;
  uStack_78 = param_1;
  for_all_extlangs(&puStack_88,1);
  uVar1 = uStack_58;
  puStack_98 = &UNK_101993c58;
  if (lStack_38 != 0) {
    if (lStack_30 != 0) {
      lVar4 = 0;
      lVar2 = lStack_30;
      do {
        lVar3 = lStack_38;
        if (*(longlong *)(lVar4 + 0x18 + lStack_38) != 0) {
          *(undefined8 *)(lVar4 + 0x20 + lStack_38) = 0;
          func_0x0001003afc60();
          *(undefined8 *)(lVar4 + 0x18 + lVar3) = 0;
          *(undefined8 *)(lVar4 + 0x28 + lVar3) = 0;
        }
        if (*(longlong *)(lVar4 + lVar3) != 0) {
          *(undefined8 *)(lVar4 + 8 + lVar3) = 0;
          func_0x0001003afc60();
          *(undefined8 *)(lVar4 + lVar3) = 0;
          *(undefined8 *)(lVar4 + 0x10 + lVar3) = 0;
        }
        lVar4 = lVar4 + 0x38;
        lVar2 = lVar2 + -1;
      } while (lVar2 != 0);
    }
    lStack_30 = 0;
    func_0x0001003afc60(lStack_38);
    lStack_38 = 0;
    uStack_28 = 0;
  }
  if (lStack_50 != 0) {
    lStack_48 = 0;
    func_0x0001003afc60();
  }
  return uVar1;
}

