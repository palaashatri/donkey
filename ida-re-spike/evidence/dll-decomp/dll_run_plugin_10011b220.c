// requested: run_plugin
// resolved: run_plugin @ 10011b220


ulonglong run_plugin(longlong param_1,undefined8 param_2,undefined8 param_3,undefined8 param_4)

{
  undefined8 *puVar1;
  byte bVar2;
  ulonglong uVar3;
  longlong lVar4;
  longlong lVar5;
  undefined8 unaff_RDI;
  
                    /* 0x11b220  1581  run_plugin */
  uVar3 = func_0x00010009ef90();
  if ((char)uVar3 == '\0') {
    lVar5 = 0;
  }
  else {
    lVar5 = *(longlong *)(uRam0000000101fddb40 + 0x6b0);
    uVar3 = uRam0000000101fddb40;
  }
  if (param_1 == 0) {
    return uVar3 & 0xffffffffffffff00;
  }
  if ((debug & 0x20) != 0) {
    FUN_10004bc80(&UNK_101998d10,*(undefined8 *)(param_1 + 0x30),param_2,param_4,unaff_RDI);
  }
  bVar2 = FUN_100117f40(param_1,param_2);
  if (((byte)*(undefined4 *)(param_1 + 4) & 0x28) != 8) {
    for (puVar1 = *(undefined8 **)(lVar5 + 8); lVar4 = param_1, puVar1 != (undefined8 *)0x0;
        puVar1 = (undefined8 *)*puVar1) {
      if (puVar1[6] == param_1) {
        lVar4 = puVar1[0x11];
        if (lVar4 == 0) goto code_r0x000100119983;
        break;
      }
    }
    if ((*(uint *)(lVar4 + 4) >> 3 & 1) == 0) goto code_r0x000100119983;
  }
  if (lVar5 != 0) {
    FUN_10011a300(lVar5,param_1);
    return (ulonglong)bVar2;
  }
  FUN_10011a520(param_1);
code_r0x000100119983:
  return (ulonglong)bVar2;
}

