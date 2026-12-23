// requested: 0x130009470
// resolved: FUN_130009470 @ 130009470


undefined8 FUN_130009470(undefined8 param_1,undefined8 param_2,longlong param_3)

{
  uint uVar1;
  undefined8 uVar2;
  
  uVar1 = get_dword(param_2);
  uVar2 = put_dword(param_2,*(int *)(param_3 + 0x20) + *(int *)(param_3 + 0x18) & 0x3ffU |
                            uVar1 & 0xffffe000);
  return CONCAT71((int7)((ulonglong)uVar2 >> 8),1);
}

