// requested: get_db_byte
// resolved: get_db_byte @ 100079ce0


undefined1 get_db_byte(undefined4 param_1)

{
  ulonglong uVar1;
  undefined1 uVar2;
  
                    /* 0x79ce0  560  get_db_byte */
  uVar1 = FUN_10006bbf0(*(undefined8 *)(lRam0000000101fc2c48 + 0x5a8),param_1,2);
  uVar2 = 0xff;
  if ((uVar1 >> 8 & 1) != 0) {
    uVar2 = (char)uVar1;
  }
  return uVar2;
}

