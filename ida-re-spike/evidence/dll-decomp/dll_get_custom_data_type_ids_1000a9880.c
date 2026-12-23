// requested: get_custom_data_type_ids
// resolved: get_custom_data_type_ids @ 1000a9880


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void get_custom_data_type_ids(undefined2 *param_1,byte *param_2)

{
  undefined8 *puVar1;
  undefined8 uVar2;
  undefined2 uVar3;
  int iVar4;
  longlong lVar5;
  byte bVar6;
  undefined1 auStack_128 [32];
  undefined8 uStack_108;
  undefined4 uStack_100;
  byte *pbStack_f8;
  byte *pbStack_f0;
  undefined8 uStack_e8;
  undefined8 uStack_e0;
  longlong lStack_d8;
  undefined8 uStack_d0;
  undefined8 uStack_c8;
  longlong lStack_c0;
  undefined8 uStack_b8;
  undefined8 uStack_b0;
  undefined8 uStack_a8;
  undefined8 uStack_a0;
  undefined2 uStack_98;
  undefined2 uStack_96;
  undefined8 uStack_78;
  undefined4 uStack_70;
  undefined8 uStack_68;
  undefined1 uStack_60;
  byte abStack_58 [32];
  ulonglong uStack_38;
  
                    /* 0xa9880  556  get_custom_data_type_ids */
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  uStack_38 = _DAT_101fb7140 ^ (ulonglong)auStack_128;
  if (param_1 != (undefined2 *)0x0) {
    *param_1 = 0;
    uVar2 = _UNK_10198f998;
    *(undefined8 *)(param_1 + 1) = _UNK_10198f990;
    *(undefined8 *)(param_1 + 5) = uVar2;
    pbStack_f8 = (byte *)0x0;
    pbStack_f0 = (byte *)0x0;
    FUN_1001da150(*puVar1,0x1a,&pbStack_f8,0x10);
    if ((pbStack_f8 <= param_2) && (param_2 < pbStack_f0)) {
      pbStack_f8 = (byte *)0x0;
      uStack_e8 = 0;
      uStack_e0 = 0;
      lStack_d8 = 0;
      uStack_d0 = 0;
      uStack_c8 = 0;
      lStack_c0 = 0;
      uStack_b8 = 0;
      uStack_b0 = 0;
      uStack_a8 = 0;
      uStack_a0 = 0;
      uStack_78 = 1;
      uStack_70 = 0xffffffff;
      uStack_68 = 0;
      uStack_60 = 0;
      lVar5 = get_udm_by_tid(&pbStack_f8,&uStack_e8,param_2);
      if ((lVar5 != -1) && (((byte)uStack_a0 & 0xf) == 0xc)) {
        *param_1 = uStack_98;
        param_1[1] = uStack_96;
        clear_tinfo_t(&uStack_a8);
        if (lStack_c0 != 0) {
          uStack_b8 = 0;
          func_0x0001003afc60();
          lStack_c0 = 0;
          uStack_b0 = 0;
        }
        if (lStack_d8 != 0) {
          uStack_d0 = 0;
          func_0x0001003afc60();
          lStack_d8 = 0;
          uStack_c8 = 0;
        }
        clear_tinfo_t(&pbStack_f8);
        goto code_r0x0001000a736c;
      }
      clear_tinfo_t(&uStack_a8);
      if (lStack_c0 != 0) {
        uStack_b8 = 0;
        func_0x0001003afc60();
        lStack_c0 = 0;
        uStack_b0 = 0;
      }
      if (lStack_d8 != 0) {
        uStack_d0 = 0;
        func_0x0001003afc60();
        lStack_d8 = 0;
        uStack_c8 = 0;
      }
      clear_tinfo_t(&pbStack_f8);
    }
    pbStack_f8 = (byte *)FUN_10006ac40(puVar1,param_2);
    uStack_100 = 0x53;
    uStack_108 = 0x1a;
    iVar4 = FUN_100363a30(&pbStack_f8,*puVar1,0x1c,abStack_58);
    uVar2 = _UNK_10198f998;
    if (0 < iVar4) {
      *(undefined8 *)(param_1 + 1) = _UNK_10198f990;
      *(undefined8 *)(param_1 + 5) = uVar2;
      pbStack_f8 = abStack_58;
      pbStack_f0 = abStack_58 + iVar4;
      uVar3 = unpack_dw();
      *param_1 = uVar3;
      bVar6 = 0;
      if (pbStack_f8 < pbStack_f0) {
        bVar6 = *pbStack_f8;
        pbStack_f8 = pbStack_f8 + 1;
      }
      if ((bVar6 & 1) != 0) {
        uVar3 = unpack_dw(&pbStack_f8);
        param_1[1] = uVar3;
      }
      if ((bVar6 & 2) != 0) {
        uVar3 = unpack_dw(&pbStack_f8,pbStack_f0);
        param_1[2] = uVar3;
      }
      if ((bVar6 & 4) != 0) {
        uVar3 = unpack_dw(&pbStack_f8,pbStack_f0);
        param_1[3] = uVar3;
      }
      if ((bVar6 & 8) != 0) {
        uVar3 = unpack_dw(&pbStack_f8,pbStack_f0);
        param_1[4] = uVar3;
      }
      if ((bVar6 & 0x10) != 0) {
        uVar3 = unpack_dw(&pbStack_f8,pbStack_f0);
        param_1[5] = uVar3;
      }
      if ((bVar6 & 0x20) != 0) {
        uVar3 = unpack_dw(&pbStack_f8,pbStack_f0);
        param_1[6] = uVar3;
      }
      if ((bVar6 & 0x40) != 0) {
        uVar3 = unpack_dw(&pbStack_f8,pbStack_f0);
        param_1[7] = uVar3;
      }
      if ((char)bVar6 < '\0') {
        uVar3 = unpack_dw(&pbStack_f8,pbStack_f0);
        param_1[8] = uVar3;
      }
    }
  }
code_r0x0001000a736c:
  FUN_1015efaf0(uStack_38 ^ (ulonglong)auStack_128);
  return;
}

