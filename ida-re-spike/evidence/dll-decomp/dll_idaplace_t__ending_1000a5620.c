// requested: idaplace_t__ending
// resolved: idaplace_t__ending @ 1000a5620


bool idaplace_t__ending(longlong param_1)

{
  longlong lVar1;
  
                    /* 0xa5620  908  idaplace_t__ending */
  lVar1 = FUN_100074060(*(undefined8 *)(lRam0000000101fddb40 + 0x668),
                        *(undefined8 *)(param_1 + 0x10));
  return lVar1 == -1;
}

