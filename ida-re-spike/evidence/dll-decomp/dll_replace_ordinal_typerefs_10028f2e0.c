// requested: replace_ordinal_typerefs
// resolved: replace_ordinal_typerefs @ 10028f2e0


undefined4 replace_ordinal_typerefs(undefined8 param_1,undefined8 *param_2)

{
  undefined8 uVar1;
  int iVar2;
  undefined4 uVar3;
  undefined *puStack_68;
  undefined8 uStack_60;
  undefined8 uStack_58;
  undefined4 uStack_50;
  undefined8 uStack_48;
  longlong lStack_40;
  undefined8 uStack_38;
  undefined8 uStack_30;
  longlong lStack_28;
  undefined8 uStack_20;
  undefined8 uStack_18;
  uint uStack_10;
  
                    /* 0x28f2e0  1568  replace_ordinal_typerefs */
  uStack_60 = 4;
  puStack_68 = &UNK_1019b4ef0;
  uStack_50 = 0;
  uStack_48 = 0;
  lStack_40 = 0;
  uStack_38 = 0;
  uStack_30 = 0;
  lStack_28 = 0;
  uStack_20 = 0;
  uStack_18 = 0;
  uStack_10 = 0;
  uStack_58 = param_1;
  iVar2 = visit_subtypes(&puStack_68,&uStack_48,param_2,0,0);
  uVar3 = uStack_50;
  if (iVar2 == 0) {
    if ((uStack_10 & 1) != 0) {
      uVar1 = *param_2;
      *param_2 = uStack_48;
      uStack_48 = uVar1;
    }
    if (lStack_28 != 0) {
      uStack_20 = 0;
      qfree();
      lStack_28 = 0;
      uStack_18 = 0;
    }
    if (lStack_40 != 0) {
      uStack_38 = 0;
      qfree();
      lStack_40 = 0;
      uStack_30 = 0;
    }
    clear_tinfo_t(&uStack_48);
  }
  else {
    if (lStack_28 != 0) {
      uStack_20 = 0;
      qfree();
      lStack_28 = 0;
      uStack_18 = 0;
    }
    if (lStack_40 != 0) {
      uStack_38 = 0;
      qfree();
      lStack_40 = 0;
      uStack_30 = 0;
    }
    clear_tinfo_t(&uStack_48);
    uVar3 = 0xffffffff;
  }
  return uVar3;
}

