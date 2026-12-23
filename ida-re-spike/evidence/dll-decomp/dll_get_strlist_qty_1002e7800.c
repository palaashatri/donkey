// requested: get_strlist_qty
// resolved: get_strlist_qty @ 1002e7800


undefined8 get_strlist_qty(void)

{
  undefined8 *puVar1;
  longlong lVar2;
  undefined8 uStack_18;
  undefined8 uStack_10;
  
                    /* 0x2e7800  803  get_strlist_qty */
  uStack_18 = 0xffffffffffffffff;
  uStack_10 = 0xffffffffffffffff;
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x6e8);
  lVar2 = FUN_1002e5d90(puVar1,&uStack_18);
  FUN_1002e5ed0(lVar2,*puVar1);
  return *(undefined8 *)(lVar2 + 0x18);
}

