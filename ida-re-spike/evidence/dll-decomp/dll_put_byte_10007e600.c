// requested: put_byte
// resolved: put_byte @ 10007e600


bool put_byte(undefined8 param_1,undefined8 param_2)

{
  int iVar1;
  
                    /* 0x7e600  1326  put_byte */
  iVar1 = FUN_10007a960(*(undefined8 *)(lRam0000000101fddb40 + 0x668),param_1,param_2,3);
  return iVar1 != 0;
}

