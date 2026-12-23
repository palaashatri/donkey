// requested: check_process_exit
// resolved: check_process_exit @ 1003b96f0


undefined8 check_process_exit(undefined8 param_1,int *param_2,int param_3)

{
  int iVar1;
  int iVar2;
  int aiStackX_18 [4];
  
                    /* 0x3b96f0  164  check_process_exit */
  iVar1 = -1;
  if (param_3 != 1) {
    iVar1 = param_3;
  }
  iVar1 = WaitForSingleObject(param_1,iVar1);
  if (iVar1 == 0) {
    iVar2 = GetExitCodeProcess(param_1,aiStackX_18);
    if (iVar2 != 0) {
      if (param_2 != (int *)0x0) {
        *param_2 = aiStackX_18[0];
      }
      CloseHandle(param_1);
      return 0;
    }
  }
  else if (iVar1 == 0x102) {
    return 1;
  }
  if (param_2 != (int *)0x0) {
    iVar2 = GetLastError();
    *param_2 = iVar2;
    if ((iVar1 == 0) && (iVar2 == 6)) {
      *param_2 = -9;
      return 0;
    }
  }
  return 0xffffffff;
}

