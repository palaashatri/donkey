// FUN_130009990 @ 130009990


void FUN_130009990(longlong *param_1,byte *param_2)

{
  byte bVar1;
  
  (**(code **)(*param_1 + 0x38))(param_1,0xc);
  if ((char)*param_2 < '\0') {
    (**(code **)(*param_1 + 0x58))(param_1,0x2d);
  }
  (**(code **)(*param_1 + 0x58))(param_1,(param_2[3] & 0xf) + 0x30);
  (**(code **)(*param_1 + 0x58))(param_1,0x2e);
  (**(code **)(*param_1 + 0x58))(param_1,(param_2[4] >> 4) + 0x30);
  (**(code **)(*param_1 + 0x58))(param_1,(param_2[4] & 0xf) + 0x30);
  (**(code **)(*param_1 + 0x58))(param_1,(param_2[5] >> 4) + 0x30);
  (**(code **)(*param_1 + 0x58))(param_1,(param_2[5] & 0xf) + 0x30);
  (**(code **)(*param_1 + 0x58))(param_1,(param_2[6] >> 4) + 0x30);
  (**(code **)(*param_1 + 0x58))(param_1,(param_2[6] & 0xf) + 0x30);
  (**(code **)(*param_1 + 0x58))(param_1,(param_2[7] >> 4) + 0x30);
  (**(code **)(*param_1 + 0x58))(param_1,(param_2[7] & 0xf) + 0x30);
  (**(code **)(*param_1 + 0x58))(param_1,(param_2[8] >> 4) + 0x30);
  (**(code **)(*param_1 + 0x58))(param_1,(param_2[8] & 0xf) + 0x30);
  (**(code **)(*param_1 + 0x58))(param_1,(param_2[9] >> 4) + 0x30);
  (**(code **)(*param_1 + 0x58))(param_1,(param_2[9] & 0xf) + 0x30);
  (**(code **)(*param_1 + 0x58))(param_1,(param_2[10] >> 4) + 0x30);
  (**(code **)(*param_1 + 0x58))(param_1,(param_2[10] & 0xf) + 0x30);
  (**(code **)(*param_1 + 0x58))(param_1,(param_2[0xb] >> 4) + 0x30);
  (**(code **)(*param_1 + 0x58))(param_1,(param_2[0xb] & 0xf) + 0x30);
  if (((*param_2 & 0xf) != 0) || (param_2[1] != 0)) {
    (**(code **)(*param_1 + 0x58))(param_1,0x65);
    if ((*param_2 & 0x40) != 0) {
      (**(code **)(*param_1 + 0x58))(param_1,0x2d);
    }
    bVar1 = *param_2;
    if ((bVar1 & 0xf) != 0) {
      (**(code **)(*param_1 + 0x58))(param_1,(bVar1 & 0xf) + 0x30);
    }
    if ((param_2[1] >> 4 != 0) || ((bVar1 & 0xf) != 0)) {
      (**(code **)(*param_1 + 0x58))(param_1,(param_2[1] >> 4) + 0x30);
    }
    (**(code **)(*param_1 + 0x58))(param_1,(param_2[1] & 0xf) + 0x30);
  }
                    /* WARNING: Could not recover jumptable at 0x000130009b8a. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  (**(code **)(*param_1 + 0x40))(param_1,0xc);
  return;
}

