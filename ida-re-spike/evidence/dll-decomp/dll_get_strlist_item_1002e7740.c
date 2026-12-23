// requested: get_strlist_item
// resolved: get_strlist_item @ 1002e7740


ulonglong get_strlist_item(undefined8 *param_1,ulonglong param_2)

{
  undefined8 *puVar1;
  undefined8 uVar2;
  ulonglong in_RAX;
  longlong lVar3;
  undefined8 uStack_18;
  undefined8 uStack_10;
  
                    /* 0x2e7740  801  get_strlist_item */
  if (param_1 != (undefined8 *)0x0) {
    uStack_18 = 0xffffffffffffffff;
    uStack_10 = 0xffffffffffffffff;
    puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x6e8);
    lVar3 = FUN_1002e5d90(puVar1,&uStack_18);
    in_RAX = FUN_1002e5ed0(lVar3,*puVar1);
    if (param_2 < *(ulonglong *)(lVar3 + 0x18)) {
      lVar3 = *(longlong *)(lVar3 + 0x10);
      puVar1 = (undefined8 *)(lVar3 + param_2 * 0x10);
      uVar2 = puVar1[1];
      *param_1 = *puVar1;
      param_1[1] = uVar2;
      return CONCAT71((int7)((ulonglong)lVar3 >> 8),1);
    }
  }
  return in_RAX & 0xffffffffffffff00;
}

