// requested: get_func_name
// resolved: get_func_name @ 100223e00


undefined8 get_func_name(undefined8 param_1,undefined8 param_2)

{
  longlong lVar1;
  undefined8 uVar2;
  undefined8 *puVar3;
  
                    /* 0x223e00  637  get_func_name */
  lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x668) + 0x588;
  puVar3 = (undefined8 *)FUN_10013ab00(lVar1,param_2);
  if (puVar3 == (undefined8 *)0x0) {
    return 0xffffffffffffffff;
  }
  if (((*(uint *)(puVar3 + 2) >> 0xf & 1) == 0) ||
     (puVar3 = (undefined8 *)FUN_10013ab00(lVar1,puVar3[3]), puVar3 != (undefined8 *)0x0)) {
    uVar2 = FUN_10008e150(*(undefined8 *)(lRam0000000101fddb40 + 0x668),param_1,*puVar3,0,0);
    return uVar2;
  }
  return 0xffffffffffffffff;
}

