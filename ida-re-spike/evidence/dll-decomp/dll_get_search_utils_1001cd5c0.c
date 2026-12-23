// requested: get_search_utils
// resolved: get_search_utils @ 1001cd5c0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined8 * get_search_utils(void)

{
  longlong unaff_GS_OFFSET;
  
                    /* 0x1cd5c0  766  get_search_utils */
  if (*(int *)(*(longlong *)(*(longlong *)(unaff_GS_OFFSET + 0x58) + (ulonglong)__tls_index * 8) +
              0x138) < iRam0000000101fdde98) {
    FUN_1015f06f0(0x101fdde98);
    if (iRam0000000101fdde98 == -1) {
      puRam0000000101fdde90 = (undefined8 *)FUN_1015ef998(8);
      if (puRam0000000101fdde90 != (undefined8 *)0x0) {
        *puRam0000000101fdde90 = &UNK_1019a49a0;
      }
      FUN_1015f0684(0x101fdde98);
      return puRam0000000101fdde90;
    }
  }
  return puRam0000000101fdde90;
}

