// requested: exec_system_script
// resolved: exec_system_script @ 10034c6f0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void exec_system_script(undefined8 param_1,char param_2)

{
  char cVar1;
  longlong lVar2;
  undefined *puVar3;
  undefined1 auStack_178 [32];
  undefined **ppuStack_158;
  undefined8 uStack_150;
  undefined *puStack_148;
  longlong lStack_140;
  undefined8 uStack_138;
  undefined1 auStack_128 [272];
  ulonglong uStack_18;
  
                    /* 0x34c6f0  417  exec_system_script */
  uStack_18 = _DAT_101fb7140 ^ (ulonglong)auStack_178;
  lVar2 = get_idc_filename(auStack_128,0x104,param_1);
  if (lVar2 == 0) {
    if (param_2 != '\0') {
      FUN_10004c210(&UNK_1019bfe80,param_1);
    }
  }
  else {
    puStack_148 = (undefined *)0x0;
    lStack_140 = 0;
    uStack_138 = 0;
    cVar1 = compile_idc_file(lVar2,&puStack_148,3);
    if (cVar1 != '\0') {
      uStack_150 = 0;
      ppuStack_158 = &puStack_148;
      cVar1 = call_idc_func(0,&UNK_1019902cc,0,0);
      if (cVar1 != '\0') {
        if (puStack_148 != (undefined *)0x0) {
          lStack_140 = 0;
          func_0x0001003afc60();
        }
        goto code_r0x00010034c7e8;
      }
    }
    puVar3 = &UNK_10198c24b;
    if (lStack_140 != 0) {
      puVar3 = puStack_148;
    }
    FUN_10004c210(&UNK_10198f5c4,puVar3);
    if (puStack_148 != (undefined *)0x0) {
      lStack_140 = 0;
      func_0x0001003afc60();
    }
  }
code_r0x00010034c7e8:
  FUN_1015efaf0(uStack_18 ^ (ulonglong)auStack_178);
  return;
}

