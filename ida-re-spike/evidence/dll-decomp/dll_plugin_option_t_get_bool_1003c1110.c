// requested: plugin_option_t_get_bool
// resolved: plugin_option_t_get_bool @ 1003c1110


undefined4
plugin_option_t_get_bool
          (undefined8 *param_1,undefined1 *param_2,undefined8 param_3,undefined1 param_4)

{
  code *pcVar1;
  undefined8 uVar2;
  undefined8 uVar3;
  int iVar4;
  undefined4 uVar5;
  undefined *puVar6;
  
                    /* 0x3c1110  1298  plugin_option_t_get_bool */
  if (param_1[1] == 0) {
    puVar6 = &UNK_10198c24b;
  }
  else {
    puVar6 = (undefined *)*param_1;
  }
  iVar4 = func_0x0001015f0e32(puVar6,param_3);
  if (iVar4 != 0) {
    return 0;
  }
  if (1 < (ulonglong)param_1[4]) {
    iVar4 = func_0x0001015f0e32(param_1[3],&UNK_1019aa2f8);
    if (iVar4 != 0) {
      iVar4 = func_0x0001015f0e32(param_1[3],&UNK_101993c50);
      if (iVar4 != 0) {
        uVar2 = func_0x00010002b570(param_1 + 3);
        uVar3 = func_0x00010002b570(param_1);
        FUN_10004a6a0(&UNK_1019c86c0,uVar3,uVar2);
        pcVar1 = (code *)swi(3);
        uVar5 = (*pcVar1)();
        return uVar5;
      }
    }
  }
  if (param_2 != (undefined1 *)0x0) {
    if (1 < (ulonglong)param_1[4]) {
      iVar4 = func_0x0001015f0e32(param_1[3],&UNK_1019aa2f8);
      param_4 = iVar4 == 0;
    }
    *param_2 = param_4;
  }
  return 1;
}

