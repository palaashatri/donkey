// requested: 0x130001010
// resolved: FUN_130001010 @ 130001010


undefined2 FUN_130001010(longlong param_1,longlong param_2,undefined8 param_3,undefined8 param_4)

{
  if (*(char *)(param_1 + 0xea) != '\0') {
                    /* WARNING: Subroutine does not return */
    FUN_130002e20("interr: ana: ana()",param_2,param_3,param_4);
  }
  FUN_130001050(param_2);
  if (*(short *)(param_2 + 0x18) == 0) {
    return 0;
  }
  return *(undefined2 *)(param_2 + 0x1a);
}

