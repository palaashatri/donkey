// requested: append_snprintf
// resolved: append_snprintf @ 1003b03e0


undefined8
append_snprintf(undefined8 param_1,longlong param_2,undefined8 param_3,undefined8 param_4)

{
  longlong lVar1;
  undefined8 uVar2;
  undefined8 uStackX_20;
  
                    /* 0x3b03e0  49  append_snprintf */
  uStackX_20 = param_4;
  lVar1 = func_0x0001015f0dd2(param_1,0);
  if (param_2 - lVar1 < 1) {
    return 0;
  }
  uVar2 = qvsnprintf(lVar1,param_2 - lVar1,param_3,&uStackX_20);
  return uVar2;
}

