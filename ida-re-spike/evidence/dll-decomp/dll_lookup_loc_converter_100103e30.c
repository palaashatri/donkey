// requested: lookup_loc_converter
// resolved: lookup_loc_converter @ 100103e30


undefined8 lookup_loc_converter(undefined8 param_1,undefined8 param_2)

{
  undefined8 uVar1;
  longlong alStackX_18 [2];
  
                    /* 0x103e30  1099  lookup_loc_converter */
  FUN_1000fa390(alStackX_18);
  uVar1 = FUN_1000fe490(alStackX_18[0],param_1,param_2,0);
  qmutex_unlock(*(undefined8 *)(alStackX_18[0] + 0x48));
  return uVar1;
}

