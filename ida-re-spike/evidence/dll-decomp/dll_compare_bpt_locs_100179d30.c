// requested: compare_bpt_locs
// resolved: compare_bpt_locs @ 100179d30


ulonglong compare_bpt_locs(ulonglong *param_1,ulonglong *param_2)

{
  int iVar1;
  undefined8 uVar2;
  undefined8 uVar3;
  
                    /* 0x179d30  196  compare_bpt_locs */
  iVar1 = *(int *)((longlong)param_1 + 0xc);
  if (*(int *)((longlong)param_2 + 0xc) <= iVar1) {
    if (*(int *)((longlong)param_2 + 0xc) < iVar1) {
      return 1;
    }
    if (iVar1 == 0) {
      if (*param_2 <= *param_1) {
        if (*param_2 < *param_1) {
          return 1;
        }
        return 0;
      }
    }
    else {
      if ((int)param_1[1] != (int)param_2[1]) {
        uVar2 = (**(code **)(lRam0000000101f6c768 + 0x50))(0x101f6c768);
        uVar3 = (**(code **)(lRam0000000101f6c768 + 0x50))(0x101f6c768,(int)param_1[1]);
        iVar1 = func_0x0001015f0e32(uVar3,uVar2);
        if (iVar1 < 0) {
          return 0xffffffff;
        }
        if (0 < iVar1) {
          return 1;
        }
      }
      if (*param_2 <= *param_1) {
        return (ulonglong)(*param_2 < *param_1);
      }
    }
  }
  return 0xffffffff;
}

