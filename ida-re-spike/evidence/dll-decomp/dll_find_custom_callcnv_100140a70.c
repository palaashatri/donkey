// requested: find_custom_callcnv
// resolved: find_custom_callcnv @ 100140a70


undefined4 find_custom_callcnv(undefined8 param_1)

{
  longlong lVar1;
  int iVar2;
  undefined *puVar3;
  undefined8 *puVar4;
  undefined8 *puVar5;
  
                    /* 0x140a70  437  find_custom_callcnv */
  lVar1 = *(longlong *)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x5f8);
  puVar4 = *(undefined8 **)(lVar1 + 0x10);
  puVar5 = puVar4 + *(longlong *)(lVar1 + 0x18) * 4;
  while( true ) {
    if (puVar4 == puVar5) {
      return 0;
    }
    puVar3 = &UNK_10198c24b;
    if (puVar4[1] != 0) {
      puVar3 = (undefined *)*puVar4;
    }
    iVar2 = func_0x0001015f0e32(puVar3,param_1);
    if (iVar2 == 0) break;
    puVar4 = puVar4 + 4;
  }
  return *(undefined4 *)(puVar4 + 3);
}

