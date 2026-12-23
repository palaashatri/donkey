// requested: recalc_spd
// resolved: recalc_spd @ 100256f40


undefined1 recalc_spd(ulonglong param_1)

{
  undefined8 uVar1;
  char cVar2;
  undefined1 uVar3;
  ulonglong *puVar4;
  longlong lStack_38;
  undefined *puStack_30;
  undefined8 uStack_28;
  undefined8 uStack_20;
  ulonglong uStack_18;
  
                    /* 0x256f40  1507  recalc_spd */
  puStack_30 = &UNK_100256f4e;
  puVar4 = (ulonglong *)get_func();
  if (puVar4 == (ulonglong *)0x0) {
    return 0;
  }
  uVar1 = *(undefined8 *)(lRam0000000101fddb40 + 0x668);
  lStack_38 = 0;
  puStack_30 = (undefined *)CONCAT44(puStack_30._4_4_,0xffffffff);
  uStack_28 = 0;
  uStack_20 = 0;
  if ((param_1 == 0xffffffffffffffff) && (puVar4 != (ulonglong *)0x0)) {
    uStack_18 = *puVar4;
  }
  else {
    uStack_18 = param_1;
  }
  func_tail_iterator_set(&lStack_38);
  cVar2 = func_item_iterator_succ(&lStack_38,&UNK_1000b27e0,0);
  if (cVar2 != '\0') {
    if ((uStack_18 < *puVar4) || (*puVar4 <= param_1)) {
      uVar3 = FUN_100255530(uVar1,puVar4);
      goto code_r0x000100255503;
    }
  }
  uVar3 = 0;
code_r0x000100255503:
  if (lStack_38 != 0) {
    lock_func_range(lStack_38,0);
  }
  return uVar3;
}

