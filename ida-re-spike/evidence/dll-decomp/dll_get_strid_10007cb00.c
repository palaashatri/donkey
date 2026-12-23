// requested: get_strid
// resolved: get_strid @ 10007cb00


longlong get_strid(ulonglong param_1)

{
  undefined8 *puVar1;
  char cVar2;
  int iVar3;
  longlong lVar4;
  longlong lVar5;
  ulonglong uStackX_8;
  undefined8 uStackX_10;
  undefined8 uStackX_18;
  ulonglong uStackX_20;
  ulonglong uStack_c8;
  ulonglong uStack_c0;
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
  
                    /* 0x7cb00  799  get_strid */
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  uStackX_8 = uStackX_8 & 0xffffffff00000000;
  uStack_c8 = 0;
  uStack_c0 = 0;
  FUN_1001da150(*puVar1,0x1a,&uStack_c8,0x10);
  lVar5 = -1;
  if ((uStack_c8 <= param_1) && (param_1 < uStack_c0)) {
    uStackX_18 = 0;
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
    lVar4 = get_udm_by_tid(&uStackX_18,&uStack_b8,param_1);
    if (lVar4 != -1) {
      uStackX_10 = 0;
      uStackX_8 = CONCAT44(uStackX_8._4_4_,1);
      uStackX_10 = get_tinfo_property(uStack_78,0x121);
      lVar5 = get_tinfo_tid(&uStackX_10,0);
      clear_tinfo_t(&uStackX_10);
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
      clear_tinfo_t(&uStackX_18);
      return lVar5;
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
      lStack_a8 = 0;
      uStack_98 = 0;
    }
    clear_tinfo_t(&uStackX_18);
  }
  if (param_1 != 0xffffffffffffffff) {
    lVar4 = FUN_1001da070(*puVar1,0x1d);
    param_1 = lVar4 + param_1;
    if ((*(int *)(puVar1[3] + 0x18) == 4) &&
       ((iVar3 = (int)(param_1 >> 0x20), iVar3 == -1 || (iVar3 == 1)))) {
      param_1 = param_1 & *(ulonglong *)(puVar1[3] + 0x10);
    }
  }
  uStackX_8 = param_1;
  cVar2 = func_0x000100363b10(&uStackX_8,*puVar1,&uStackX_20,3,0x2041);
  if (cVar2 != '\0') {
    if (uStackX_20 != 0xffffffffffffffff) {
      lVar5 = FUN_1001da070(*puVar1,0x1d);
      uStackX_20 = uStackX_20 - lVar5;
      if ((*(int *)(puVar1[3] + 0x18) == 4) &&
         ((iVar3 = (int)(uStackX_20 >> 0x20), iVar3 == -1 || (iVar3 == 1)))) {
        uStackX_20 = uStackX_20 & *(ulonglong *)(puVar1[3] + 0x10);
      }
    }
    lVar5 = uStackX_20 - 1;
  }
  return lVar5;
}

