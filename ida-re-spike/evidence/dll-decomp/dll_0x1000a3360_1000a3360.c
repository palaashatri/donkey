// requested: 0x1000a3360
// resolved: FUN_1000a3360 @ 1000a3360


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_1000a3360(uint param_1,undefined8 param_2,uint param_3)

{
  ulonglong uStackX_10;
  undefined8 uStackX_18;
  ulonglong uStackX_20;
  
  uStackX_20 = (ulonglong)param_3;
  uStackX_10 = (ulonglong)param_1;
  if (_errorexit == 0) {
    uStackX_18 = param_2;
    invoke_callbacks(3,6,&uStackX_10);
  }
  return;
}

