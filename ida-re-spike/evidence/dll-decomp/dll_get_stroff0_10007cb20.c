// requested: get_stroff0
// resolved: get_stroff0 @ 10007cb20


undefined8 get_stroff0(ulonglong param_1,undefined8 *param_2,undefined8 *param_3)

{
  undefined8 *puVar1;
  longlong lVar2;
  undefined8 uVar3;
  undefined8 uStackX_8;
  ulonglong uStack_b8;
  ulonglong uStack_b0;
  undefined8 uStack_a8;
  undefined8 uStack_a0;
  longlong lStack_98;
  undefined8 uStack_90;
  undefined8 uStack_88;
  longlong lStack_80;
  undefined8 uStack_78;
  undefined8 uStack_70;
  undefined8 uStack_68;
  undefined8 uStack_60;
  undefined8 uStack_58;
  undefined4 uStack_50;
  undefined8 uStack_38;
  undefined4 uStack_30;
  undefined8 uStack_28;
  undefined1 uStack_20;
  
                    /* 0x7cb20  805  get_stroff0 */
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  uStack_b8 = 0;
  uStack_b0 = 0;
  FUN_1001da150(*puVar1,0x1a,&uStack_b8,0x10);
  if ((uStack_b8 <= param_1) && (param_1 < uStack_b0)) {
    uStackX_8 = 0;
    uStack_a8 = 0;
    uStack_a0 = 0;
    lStack_98 = 0;
    uStack_90 = 0;
    uStack_88 = 0;
    lStack_80 = 0;
    uStack_78 = 0;
    uStack_70 = 0;
    uStack_68 = 0;
    uStack_60 = 0;
    uStack_38 = 1;
    uStack_30 = 0xffffffff;
    uStack_28 = 0;
    uStack_20 = 0;
    lVar2 = get_udm_by_tid(&uStackX_8,&uStack_a8,param_1);
    if ((lVar2 != -1) && (((byte)uStack_60 & 0xf) == 0xb)) {
      if (param_2 != (undefined8 *)0x0) {
        uVar3 = FUN_1001f88c0(puVar1,puVar1[1],uStack_50);
        *param_2 = uVar3;
      }
      if (param_3 != (undefined8 *)0x0) {
        *param_3 = uStack_58;
      }
      clear_tinfo_t(&uStack_68);
      if (lStack_80 != 0) {
        uStack_78 = 0;
        func_0x0001003afc60();
        lStack_80 = 0;
        uStack_70 = 0;
      }
      if (lStack_98 != 0) {
        uStack_90 = 0;
        func_0x0001003afc60();
        lStack_98 = 0;
        uStack_88 = 0;
      }
      clear_tinfo_t(&uStackX_8);
      return 1;
    }
    clear_tinfo_t(&uStack_68);
    if (lStack_80 != 0) {
      uStack_78 = 0;
      func_0x0001003afc60();
      lStack_80 = 0;
      uStack_70 = 0;
    }
    if (lStack_98 != 0) {
      uStack_90 = 0;
      func_0x0001003afc60();
      lStack_98 = 0;
      uStack_88 = 0;
    }
    clear_tinfo_t(&uStackX_8);
  }
  uVar3 = FUN_100076740(puVar1,param_2,param_3,param_1,0xf);
  return uVar3;
}

