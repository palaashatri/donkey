// requested: invoke_plugin
// resolved: invoke_plugin @ 10011b1a0


undefined8 invoke_plugin(longlong param_1)

{
  char cVar1;
  longlong lVar2;
  longlong lVar3;
  
                    /* 0x11b1a0  974  invoke_plugin */
  cVar1 = func_0x00010009ef90();
  if (cVar1 == '\0') {
    lVar3 = 0;
  }
  else {
    lVar3 = *(longlong *)(lRam0000000101fddb40 + 0x6b0);
    if (lVar3 != 0) {
      lVar2 = FUN_100115690(lVar3,param_1,1);
      goto code_r0x00010011b1f5;
    }
  }
  if ((*(byte *)(param_1 + 0x90) & 0x80) == 0) {
    return 0;
  }
  lVar2 = *(longlong *)(param_1 + 0x30);
code_r0x00010011b1f5:
  if (lVar2 == 0) {
    return 0;
  }
  FUN_1001198f0(lVar3,lVar2,*(undefined8 *)(param_1 + 0x28));
  return 1;
}

