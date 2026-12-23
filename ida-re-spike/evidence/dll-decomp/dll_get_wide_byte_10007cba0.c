// requested: get_wide_byte
// resolved: get_wide_byte @ 10007cba0


undefined8 get_wide_byte(undefined8 param_1)

{
  undefined8 auStackX_10 [3];
  
                    /* 0x7cba0  841  get_wide_byte */
  FUN_10006f6a0(*(undefined8 *)(lRam0000000101fddb40 + 0x668),auStackX_10,param_1);
  return auStackX_10[0];
}

