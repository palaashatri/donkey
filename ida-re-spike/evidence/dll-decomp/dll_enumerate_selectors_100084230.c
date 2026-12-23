// requested: enumerate_selectors
// resolved: enumerate_selectors @ 100084230


undefined8 enumerate_selectors(code *param_1)

{
  longlong lVar1;
  undefined8 uVar2;
  undefined8 *puVar3;
  undefined8 *puVar4;
  
                    /* 0x84230  408  enumerate_selectors */
  lVar1 = *(longlong *)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x6c0);
  puVar3 = *(undefined8 **)(lVar1 + 0x18);
  puVar4 = puVar3 + *(longlong *)(lVar1 + 0x20) * 2;
  while( true ) {
    if (puVar3 == puVar4) {
      return 0;
    }
    uVar2 = (*param_1)(*puVar3,puVar3[1]);
    if ((int)uVar2 != 0) break;
    puVar3 = puVar3 + 2;
  }
  return uVar2;
}

