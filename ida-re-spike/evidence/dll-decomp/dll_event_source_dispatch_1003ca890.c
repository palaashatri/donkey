// requested: event_source_dispatch
// resolved: event_source_dispatch @ 1003ca890


longlong event_source_dispatch(longlong param_1,undefined8 param_2,undefined8 param_3)

{
  undefined8 *puVar1;
  longlong lVar2;
  undefined8 *puVar3;
  
                    /* 0x3ca890  416  event_source_dispatch */
  puVar3 = *(undefined8 **)(param_1 + 8);
  puVar1 = puVar3 + *(longlong *)(param_1 + 0x10);
  while( true ) {
    if (puVar3 == puVar1) {
      return 0;
    }
    lVar2 = (**(code **)(*(longlong *)*puVar3 + 8))((longlong *)*puVar3,param_2,param_3);
    if (lVar2 != 0) break;
    puVar3 = puVar3 + 1;
  }
  return lVar2;
}

