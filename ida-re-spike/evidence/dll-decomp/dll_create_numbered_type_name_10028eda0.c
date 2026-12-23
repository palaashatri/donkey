// requested: create_numbered_type_name
// resolved: create_numbered_type_name @ 10028eda0


longlong create_numbered_type_name(longlong param_1,int param_2)

{
  longlong lVar1;
  undefined1 *puVar2;
  undefined1 *puStack_28;
  longlong lStack_20;
  undefined8 uStack_18;
  
                    /* 0x28eda0  237  create_numbered_type_name */
  if (param_2 < 1) {
    return -1;
  }
  puStack_28 = (undefined1 *)0x0;
  lStack_20 = 0;
  uStack_18 = 0;
  puStack_28 = (undefined1 *)qvector_reserve(&puStack_28,0,2,1);
  lStack_20 = 2;
  *puStack_28 = 0x23;
  puStack_28[1] = 0;
  FUN_100260b20(&puStack_28,param_2);
  puVar2 = puStack_28;
  if (param_1 != 0) {
    if (puStack_28 != (undefined1 *)0x0) {
      lVar1 = func_0x0001015f0e20(puStack_28);
      if (lVar1 != 0) {
        FUN_10002b4d0(param_1,puVar2,lVar1);
        puVar2 = puStack_28;
        goto code_r0x00010028ee52;
      }
    }
    *(undefined8 *)(param_1 + 8) = 0;
  }
code_r0x00010028ee52:
  lVar1 = lStack_20 + -1;
  if (lStack_20 == 0) {
    lVar1 = 0;
  }
  if (puVar2 != (undefined1 *)0x0) {
    lStack_20 = 0;
    func_0x0001003afc60(puVar2);
  }
  return lVar1;
}

