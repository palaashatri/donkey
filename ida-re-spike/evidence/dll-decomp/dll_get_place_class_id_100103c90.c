// requested: get_place_class_id
// resolved: get_place_class_id @ 100103c90


undefined4 get_place_class_id(longlong param_1)

{
  int iVar1;
  undefined8 uVar2;
  undefined8 *puVar3;
  undefined4 uVar4;
  undefined8 *puVar5;
  longlong lStackX_8;
  
                    /* 0x103c90  741  get_place_class_id */
  FUN_1000fa390(&lStackX_8);
  if (param_1 != 0) {
    puVar5 = *(undefined8 **)(lStackX_8 + 0x18);
    puVar3 = puVar5 + *(longlong *)(lStackX_8 + 0x20) * 4;
    for (; puVar5 != puVar3; puVar5 = puVar5 + 4) {
      uVar2 = (**(code **)(*(longlong *)*puVar5 + 0x78))();
      iVar1 = func_0x0001015f0e32(param_1,uVar2);
      if (iVar1 == 0) {
        uVar4 = *(undefined4 *)(puVar5 + 2);
        goto code_r0x000100103cf6;
      }
    }
  }
  uVar4 = 0xffffffff;
code_r0x000100103cf6:
  qmutex_unlock(*(undefined8 *)(lStackX_8 + 0x48));
  return uVar4;
}

