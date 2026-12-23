// requested: qwait_for_handles
// resolved: qwait_for_handles @ 1003d16d0


undefined8
qwait_for_handles(uint *param_1,undefined8 param_2,uint param_3,undefined8 param_4,
                 undefined4 param_5)

{
  code *pcVar1;
  uint uVar2;
  undefined8 uVar3;
  
                    /* 0x3d16d0  1469  qwait_for_handles */
  uVar2 = WaitForMultipleObjects(param_3,param_2,0,param_5);
  if (uVar2 == 0x102) {
    *param_1 = 0xffffffff;
    return 0;
  }
  if (uVar2 < param_3) {
    *param_1 = uVar2;
    return 0;
  }
  if ((uVar2 < 0x80) || (param_3 + 0x80 <= uVar2)) {
                    /* WARNING: Could not recover jumptable at 0x0001003d173b. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar3 = GetLastError();
    return uVar3;
  }
  if (under_debugger == '\0') {
    interr(0x1da);
    pcVar1 = (code *)swi(3);
    uVar3 = (*pcVar1)();
    return uVar3;
  }
  pcVar1 = (code *)swi(3);
  uVar3 = (*pcVar1)();
  return uVar3;
}

