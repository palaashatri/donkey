// requested: is_cp_graphical
// resolved: is_cp_graphical @ 100425110


ulonglong is_cp_graphical(int param_1)

{
  char cVar1;
  ulonglong uVar2;
  
                    /* 0x425110  984  is_cp_graphical */
  uVar2 = FUN_100424680();
  cVar1 = (char)(uVar2 >> 0x10);
  if (((((cVar1 == '\0') || (cVar1 == '\x01')) || (param_1 - 0x2028U < 2)) ||
      (((short)uVar2 == 0x122 || ((short)uVar2 == 0x10e)))) ||
     ((param_1 == 0x61c ||
      ((param_1 - 0x200eU < 0x21 &&
       ((0x1f0000003U >> ((ulonglong)(param_1 - 0x200eU) & 0x3f) & 1) != 0)))))) {
    return uVar2 & 0xffffffffffffff00;
  }
  return (ulonglong)CONCAT11((char)(uVar2 >> 0x18),cVar1 != '\x05');
}

