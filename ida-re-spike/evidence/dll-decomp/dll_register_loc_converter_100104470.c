// requested: register_loc_converter
// resolved: register_loc_converter @ 100104470


void register_loc_converter(undefined8 param_1,undefined8 param_2,undefined8 param_3)

{
  longlong lStackX_20;
  
                    /* 0x104470  1547  register_loc_converter */
  FUN_1000fa390(&lStackX_20);
  FUN_100101e70(lStackX_20,param_1,param_2,param_3,0);
  qmutex_unlock(*(undefined8 *)(lStackX_20 + 0x48));
  return;
}

