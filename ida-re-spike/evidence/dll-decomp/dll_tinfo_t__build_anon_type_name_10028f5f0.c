// requested: tinfo_t__build_anon_type_name
// resolved: tinfo_t__build_anon_type_name @ 10028f5f0


undefined8 tinfo_t__build_anon_type_name(undefined8 param_1,undefined8 *param_2)

{
  undefined8 *puVar1;
  char cVar2;
  undefined8 uVar3;
  longlong lVar4;
  undefined8 auStackX_18 [2];
  longlong lStack_68;
  ulonglong uStack_60;
  undefined8 uStack_58;
  longlong alStack_50 [3];
  undefined *puStack_38;
  undefined8 uStack_30;
  undefined8 uStack_28;
  
                    /* 0x28f5f0  1778  tinfo_t__build_anon_type_name */
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  alStack_50[0] = 0;
  alStack_50[1] = 0;
  alStack_50[2] = 0;
  lStack_68 = 0;
  uStack_60 = 0;
  uStack_58 = 0;
  cVar2 = serialize_tinfo(alStack_50,&lStack_68,0,param_2,0x10);
  if (cVar2 == '\0') {
    if (lStack_68 != 0) {
      uStack_60 = 0;
      qfree();
      lStack_68 = 0;
      uStack_58 = 0;
    }
    if (alStack_50[0] != 0) {
      alStack_50[1] = 0;
      qfree();
    }
    uVar3 = 0;
  }
  else {
    get_tinfo_pdata(auStackX_18,*param_2,3);
    puStack_38 = &UNK_1019b4f00;
    uStack_30 = *puVar1;
    uStack_28 = auStackX_18[0];
    FUN_100281e90(auStackX_18[0],alStack_50 + 3,alStack_50,0,0);
    lVar4 = lStack_68;
    if (uStack_60 < 2) {
      lVar4 = 0;
    }
    FUN_1002876e0(puVar1,param_1,alStack_50[0],lVar4);
    if (lStack_68 != 0) {
      uStack_60 = 0;
      qfree();
      lStack_68 = 0;
      uStack_58 = 0;
    }
    if (alStack_50[0] != 0) {
      alStack_50[1] = 0;
      qfree();
    }
    uVar3 = 1;
  }
  return uVar3;
}

