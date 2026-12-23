// requested: idaplace_t__beginning
// resolved: idaplace_t__beginning @ 1000a54d0


bool idaplace_t__beginning(longlong param_1)

{
  longlong lVar1;
  
                    /* 0xa54d0  902  idaplace_t__beginning */
  lVar1 = FUN_100075620(*(undefined8 *)(lRam0000000101fddb40 + 0x668),
                        *(undefined8 *)(param_1 + 0x10));
  return lVar1 == -1;
}

