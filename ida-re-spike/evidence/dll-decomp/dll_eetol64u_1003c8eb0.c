// requested: eetol64u
// resolved: eetol64u @ 1003c8eb0


void eetol64u(undefined8 *param_1,undefined8 param_2,undefined1 param_3)

{
  int iVar1;
  undefined8 uStackX_20;
  
                    /* 0x3c8eb0  388  eetol64u */
  iVar1 = FUN_1003c6e40(&uStackX_20,param_2,0x40,param_3);
  if (iVar1 == 1) {
    *param_1 = uStackX_20;
  }
  return;
}

