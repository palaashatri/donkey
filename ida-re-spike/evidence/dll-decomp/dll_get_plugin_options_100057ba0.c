// requested: get_plugin_options
// resolved: get_plugin_options @ 100057ba0


undefined * get_plugin_options(undefined8 param_1)

{
  ulonglong uVar1;
  int iVar2;
  undefined *puVar3;
  undefined8 *puVar4;
  undefined *puVar5;
  ulonglong uVar6;
  
                    /* 0x57ba0  742  get_plugin_options */
  uVar1 = uRam0000000101fddae8;
  uVar6 = 0;
  if (uRam0000000101fddae8 != 0) {
    puVar5 = &UNK_10198c24b;
    puVar4 = puRam0000000101fddae0;
    do {
      puVar3 = &UNK_10198c24b;
      if (puVar4[1] != 0) {
        puVar3 = (undefined *)*puVar4;
      }
      iVar2 = func_0x0001015f0e32(puVar3,param_1);
      if (iVar2 == 0) {
        if (*(longlong *)(lRam0000000101fddac8 + 8 + uVar6 * 0x18) != 0) {
          puVar5 = *(undefined **)(lRam0000000101fddac8 + uVar6 * 0x18);
        }
        return puVar5;
      }
      uVar6 = uVar6 + 1;
      puVar4 = puVar4 + 3;
    } while (uVar6 < uVar1);
  }
  return (undefined *)0x0;
}

