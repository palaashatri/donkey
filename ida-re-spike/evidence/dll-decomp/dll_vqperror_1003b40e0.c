// requested: vqperror
// resolved: vqperror @ 1003b40e0


void vqperror(undefined8 param_1,undefined8 param_2,undefined8 param_3,undefined8 param_4)

{
  undefined8 uStackX_10;
  undefined8 uStackX_18;
  undefined8 uStackX_20;
  
                    /* 0x3b40e0  1882  vqperror */
  qveprintf();
  uStackX_10 = qstrerror(0xffffffff);
  uStackX_18 = param_3;
  uStackX_20 = param_4;
  qveprintf(&UNK_1019c7f28,&uStackX_10);
  return;
}

