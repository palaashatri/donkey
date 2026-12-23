// requested: is_loaded
// resolved: is_loaded @ 10007d1e0


ulonglong is_loaded(undefined8 param_1)

{
  undefined8 uVar1;
  
                    /* 0x7d1e0  1005  is_loaded */
  uVar1 = FUN_10006d8f0(*(undefined8 *)(lRam0000000101fddb40 + 0x668),param_1,1);
  return CONCAT71((uint7)((ulonglong)uVar1 >> 0x10),(char)((ulonglong)uVar1 >> 8)) &
         0xffffffffffffff01;
}

