// requested: is_mapped
// resolved: is_mapped @ 10007d460


undefined8 is_mapped(undefined8 param_1)

{
  char cVar1;
  longlong lVar2;
  
                    /* 0x7d460  1010  is_mapped */
  lVar2 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  cVar1 = FUN_1000bfd10(lVar2,param_1);
  if (cVar1 == '\0') {
    lVar2 = rangeset_t_find_range(lVar2 + 0x330,param_1);
    if (lVar2 == 0) {
      return 0;
    }
  }
  return 1;
}

