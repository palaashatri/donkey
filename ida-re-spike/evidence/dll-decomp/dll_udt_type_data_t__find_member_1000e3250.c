// requested: udt_type_data_t__find_member
// resolved: udt_type_data_t__find_member @ 1000e3250


longlong udt_type_data_t__find_member(undefined8 param_1,undefined8 param_2,undefined4 param_3)

{
  int iVar1;
  undefined4 auStackX_18 [2];
  undefined1 auStackX_20 [8];
  
                    /* 0xe3250  1812  udt_type_data_t__find_member */
  auStackX_18[0] = param_3;
  iVar1 = FUN_1000c7330(*(undefined8 *)(lRam0000000101fddb40 + 0x668),param_2,auStackX_20,
                        auStackX_18,param_1);
  return (longlong)iVar1;
}

