// requested: invoke_plugin
// resolved: invoke_plugin @ 100114fc0


undefined8 invoke_plugin(longlong param_1)

{
  char cVar1;
  longlong lVar2;
  longlong lVar3;
  
                    /* 0x114fc0  973  invoke_plugin */
  cVar1 = func_0x00010009beb0();
  if (cVar1 == '\0') {
    lVar3 = 0;
  }
  else {
    lVar3 = *(longlong *)(lRam0000000101fc2c48 + 0x5f0);
    if (lVar3 != 0) {
      lVar2 = FUN_10010f400(lVar3,param_1,1);
      goto code_r0x000100115015;
    }
  }
  if ((*(byte *)(param_1 + 0x90) & 0x80) == 0) {
    return 0;
  }
  lVar2 = *(longlong *)(param_1 + 0x30);
code_r0x000100115015:
  if (lVar2 == 0) {
    return 0;
  }
  FUN_100113780(lVar3,lVar2,*(undefined8 *)(param_1 + 0x28));
  return 1;
}

