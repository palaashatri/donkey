// requested: is_in_nlist
// resolved: is_in_nlist @ 100141490


undefined4 is_in_nlist(undefined8 param_1)

{
  longlong lVar1;
  undefined8 uStackX_8;
  longlong lStackX_10;
  
                    /* 0x141490  1002  is_in_nlist */
  lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x6a0);
  FUN_10014c580();
  uStackX_8 = param_1;
  func_0x000100139e50(lVar1 + 0x30,&lStackX_10,&uStackX_8);
  if (lStackX_10 == *(longlong *)(lVar1 + 0x38)) {
    return 0xffffff00;
  }
  return CONCAT31((int3)((uint)*(int *)(lStackX_10 + 0x18) >> 8),*(int *)(lStackX_10 + 0x18) != -1);
}

