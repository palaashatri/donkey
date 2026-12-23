// requested: put_dbg_byte
// resolved: put_dbg_byte @ 1000c0bc0


bool put_dbg_byte(undefined8 param_1,undefined4 param_2)

{
  int iVar1;
  
                    /* 0xc0bc0  1329  put_dbg_byte */
  iVar1 = FUN_10007a960(*(undefined8 *)(lRam0000000101fddb40 + 0x668),param_1,param_2,2);
  return iVar1 != 0;
}

