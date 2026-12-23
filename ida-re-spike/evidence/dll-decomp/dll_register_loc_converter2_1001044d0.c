// requested: register_loc_converter2
// resolved: register_loc_converter2 @ 1001044d0


void register_loc_converter2(undefined8 param_1,undefined8 param_2,undefined8 param_3)

{
  longlong lStackX_20;
  
                    /* 0x1044d0  1548  register_loc_converter2 */
  FUN_1000fa390(&lStackX_20);
  FUN_100101e70(lStackX_20,param_1,param_2,param_3,1);
  qmutex_unlock(*(undefined8 *)(lStackX_20 + 0x48));
  return;
}

