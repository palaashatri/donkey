// requested: reloc_value
// resolved: reloc_value @ 1003b8210


void reloc_value(ulonglong *param_1,int param_2,longlong param_3,char param_4)

{
  ulonglong uVar1;
  ulonglong uVar2;
  
                    /* 0x3b8210  1554  reloc_value */
  if (param_1 != (ulonglong *)0x0) {
    if (param_4 != '\0') {
      swap_value(param_1,param_1,param_2);
    }
    if (param_2 == 1) {
      *(char *)param_1 = (char)*param_1 + (char)param_3;
    }
    else if (param_2 == 2) {
      *(short *)param_1 = (short)*param_1 + (short)param_3;
    }
    else if (param_2 == 4) {
      *(int *)param_1 = (int)*param_1 + (int)param_3;
    }
    else if (param_2 == 8) {
      *param_1 = *param_1 + param_3;
    }
    else if (param_2 == 0x10) {
      uVar2 = *param_1;
      uVar1 = uVar2 + param_3;
      *param_1 = uVar1;
      if (param_3 < 1) {
        if ((param_3 < 0) && (uVar2 < uVar1)) {
          param_1[1] = param_1[1] - 1;
        }
      }
      else if (uVar1 < uVar2) {
        param_1[1] = param_1[1] + 1;
      }
    }
    if (param_4 != '\0') {
      swap_value(param_1,param_1,param_2);
    }
  }
  return;
}

