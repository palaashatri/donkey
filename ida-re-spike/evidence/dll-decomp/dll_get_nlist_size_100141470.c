// requested: get_nlist_size
// resolved: get_nlist_size @ 100141470


longlong get_nlist_size(void)

{
  longlong lVar1;
  
                    /* 0x141470  720  get_nlist_size */
  lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x6a0);
  FUN_10014c580();
  return (ulonglong)*(uint *)(lVar1 + 0x28) -
         (*(longlong *)(lVar1 + 0x18) - *(longlong *)(lVar1 + 0x10) >> 2);
}

