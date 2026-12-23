// requested: get_place_class
// resolved: get_place_class @ 100103c00


undefined8 get_place_class(undefined4 *param_1,undefined4 *param_2,int param_3)

{
  undefined8 *puVar1;
  undefined8 uVar2;
  undefined8 *puVar3;
  longlong lStackX_20;
  
                    /* 0x103c00  740  get_place_class */
  FUN_1000fa390(&lStackX_20);
  puVar1 = *(undefined8 **)(lStackX_20 + 0x18);
  puVar3 = puVar1 + *(longlong *)(lStackX_20 + 0x20) * 4;
  do {
    if (puVar1 == puVar3) {
      uVar2 = 0;
code_r0x000100103c50:
      qmutex_unlock(*(undefined8 *)(lStackX_20 + 0x48));
      return uVar2;
    }
    if (*(int *)(puVar1 + 2) == param_3) {
      if (param_1 != (undefined4 *)0x0) {
        *param_1 = *(undefined4 *)((longlong)puVar1 + 0x14);
      }
      if (param_2 != (undefined4 *)0x0) {
        *param_2 = *(undefined4 *)(puVar1 + 3);
      }
      uVar2 = *puVar1;
      goto code_r0x000100103c50;
    }
    puVar1 = puVar1 + 4;
  } while( true );
}

