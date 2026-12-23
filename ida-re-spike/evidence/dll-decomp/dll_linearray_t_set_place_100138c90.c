// requested: linearray_t_set_place
// resolved: linearray_t_set_place @ 100138c90


ulonglong linearray_t_set_place(longlong param_1,longlong *param_2)

{
  code *pcVar1;
  int iVar2;
  ulonglong uVar3;
  undefined8 uVar4;
  int iVar5;
  uint uVar6;
  
                    /* 0x138c90  1068  linearray_t_set_place */
  if (param_2 == (longlong *)0x0) {
    return 0;
  }
  if (*(longlong **)(param_1 + 0x18) == (longlong *)0x0) {
    uVar4 = (**(code **)(*param_2 + 0x10))(param_2);
    *(undefined8 *)(param_1 + 0x18) = uVar4;
  }
  else {
    (**(code **)(**(longlong **)(param_1 + 0x18) + 0x18))();
  }
  (**(code **)(**(longlong **)(param_1 + 0x18) + 0x30))
            (*(longlong **)(param_1 + 0x18),*(undefined8 *)(param_1 + 0x20));
  uVar6 = 0;
  FUN_100036860(param_1,0);
  *(undefined4 *)(param_1 + 0x2c) = 0xffffffff;
  iVar5 = *(int *)(param_1 + 0x4c);
  if (*(int *)(param_1 + 0x4c) == 0) {
    iVar5 = iRam0000000101f6cc10;
  }
  iVar2 = (**(code **)(**(longlong **)(param_1 + 0x18) + 0x58))
                    (*(longlong **)(param_1 + 0x18),param_1,param_1 + 0x48,param_1 + 0x28,
                     (undefined4 *)(param_1 + 0x2c),*(undefined8 *)(param_1 + 0x20),iVar5);
  if (iVar5 < iVar2) {
    if (under_debugger == '\0') {
      interr(0x60);
      pcVar1 = (code *)swi(3);
      uVar3 = (*pcVar1)();
      return uVar3;
    }
    pcVar1 = (code *)swi(3);
    uVar3 = (*pcVar1)();
    return uVar3;
  }
  if (*(int *)(*(longlong *)(param_1 + 0x18) + 8) == -2) {
    *(int *)(*(longlong *)(param_1 + 0x18) + 8) = (int)*(short *)(param_1 + 0x48);
  }
  iVar5 = *(int *)(*(longlong *)(param_1 + 0x18) + 8);
  if (iVar2 <= iVar5) {
    iVar2 = (int)(short)((short)iVar2 + -1);
    uVar6 = iVar5 - iVar2;
    *(int *)(*(longlong *)(param_1 + 0x18) + 8) = iVar2;
  }
  if (*(int *)(*(longlong *)(param_1 + 0x18) + 8) < 0) {
    *(undefined4 *)(*(longlong *)(param_1 + 0x18) + 8) = 0;
  }
  return (ulonglong)uVar6;
}

