// requested: get_db_byte
// resolved: get_db_byte @ 10007c560


undefined1 get_db_byte(undefined8 param_1)

{
  ulonglong uVar1;
  undefined1 uVar2;
  
                    /* 0x7c560  561  get_db_byte */
  uVar1 = FUN_10006d8f0(*(undefined8 *)(lRam0000000101fddb40 + 0x668),param_1,2);
  uVar2 = 0xff;
  if ((uVar1 >> 8 & 1) != 0) {
    uVar2 = (char)uVar1;
  }
  return uVar2;
}

