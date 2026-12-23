// requested: indexer_unregister_subindex
// resolved: indexer_unregister_subindex @ 100150b90


undefined8 indexer_unregister_subindex(undefined8 param_1)

{
  longlong *plVar1;
  longlong *plVar2;
  longlong lVar3;
  undefined8 *puVar4;
  longlong *plVar5;
  undefined8 uStackX_8;
  longlong *plStackX_10;
  
                    /* 0x150b90  946  indexer_unregister_subindex */
  plVar1 = *(longlong **)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x738);
  if (*(char *)(*(longlong *)(*plVar1 + 0x668) + 0x201) != '\0') {
    uStackX_8 = param_1;
    func_0x000100139e50(plVar1 + 5,&plStackX_10,&uStackX_8);
    plVar2 = (longlong *)plVar1[6];
    if (plStackX_10 != plVar2) {
      plVar5 = (longlong *)
               (((((((((((ulonglong)*(byte *)(plStackX_10 + 2) ^ 0xcbf29ce484222325) * 0x100000001b3
                       ^ (ulonglong)*(byte *)((longlong)plStackX_10 + 0x11)) * 0x100000001b3 ^
                      (ulonglong)*(byte *)((longlong)plStackX_10 + 0x12)) * 0x100000001b3 ^
                     (ulonglong)*(byte *)((longlong)plStackX_10 + 0x13)) * 0x100000001b3 ^
                    (ulonglong)*(byte *)((longlong)plStackX_10 + 0x14)) * 0x100000001b3 ^
                   (ulonglong)*(byte *)((longlong)plStackX_10 + 0x15)) * 0x100000001b3 ^
                  (ulonglong)*(byte *)((longlong)plStackX_10 + 0x16)) * 0x100000001b3 ^
                 (ulonglong)*(byte *)((longlong)plStackX_10 + 0x17)) * 0x100000001b3 & plVar1[0xb])
                * 0x10 + plVar1[8]);
      if ((longlong *)plVar5[1] == plStackX_10) {
        if ((longlong *)*plVar5 == plStackX_10) {
          *plVar5 = (longlong)plVar2;
          plVar5[1] = (longlong)plVar2;
        }
        else {
          plVar5[1] = plStackX_10[1];
        }
      }
      else if ((longlong *)*plVar5 == plStackX_10) {
        *plVar5 = *plStackX_10;
      }
      lVar3 = *plStackX_10;
      plVar1[7] = plVar1[7] + -1;
      *(longlong *)plStackX_10[1] = lVar3;
      *(longlong *)(lVar3 + 8) = plStackX_10[1];
      puVar4 = (undefined8 *)plStackX_10[3];
      if (puVar4 != (undefined8 *)0x0) {
        (**(code **)*puVar4)(puVar4,1);
      }
      func_0x0001015ef9d4(plStackX_10,0x20);
      return param_1;
    }
  }
  return 0;
}

