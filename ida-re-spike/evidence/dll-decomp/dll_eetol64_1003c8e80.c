// requested: eetol64
// resolved: eetol @ 1003c8e80


void eetol(undefined8 *param_1,undefined8 param_2,undefined1 param_3)

{
  int iVar1;
  undefined8 uStackX_20;
  
                    /* 0x3c8e80  386  eetol
                       0x3c8e80  387  eetol64 */
  iVar1 = FUN_1003c6e40(&uStackX_20,param_2,0x3f,param_3);
  if (iVar1 == 1) {
    *param_1 = uStackX_20;
  }
  return;
}

