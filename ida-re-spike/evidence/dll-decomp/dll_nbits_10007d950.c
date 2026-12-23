// requested: nbits
// resolved: nbits @ 10007d950


undefined4 nbits(undefined8 param_1)

{
  longlong lVar1;
  char cVar2;
  
                    /* 0x7d950  1154  nbits */
  lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  if (*(int *)(*(longlong *)(lVar1 + 0x10) + 0x10) != *(int *)(*(longlong *)(lVar1 + 0x10) + 0x14))
  {
    cVar2 = FUN_1000835c0(lVar1,param_1);
    if (cVar2 != '\x02') {
      return *(undefined4 *)(*(longlong *)(lVar1 + 0x10) + 0x14);
    }
  }
  return *(undefined4 *)(*(longlong *)(lVar1 + 0x10) + 0x10);
}

