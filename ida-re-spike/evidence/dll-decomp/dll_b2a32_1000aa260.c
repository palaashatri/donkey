// requested: b2a32
// resolved: b2a32 @ 1000aa260


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void b2a32(undefined8 param_1,ulonglong param_2,undefined4 param_3,undefined4 param_4,
          undefined4 param_5)

{
  undefined4 uVar1;
  int iVar2;
  int iVar3;
  char *pcVar4;
  undefined1 auStack_98 [40];
  char acStack_70 [40];
  ulonglong uStack_48;
  
                    /* 0xaa260  80  b2a32 */
  uStack_48 = _DAT_101fb7140 ^ (ulonglong)auStack_98;
  uVar1 = FUN_1003bd0c0(param_5);
  iVar2 = func_0x0001003bd0a0(param_4,4);
  if ((param_2 < 0x21) || (iVar2 != 4)) {
    num2str_uint32(acStack_70,param_3,uVar1,1);
    pcVar4 = acStack_70;
    if (iVar2 != 4) {
      iVar3 = b2a_width(4,uVar1);
      iVar2 = b2a_width(iVar2,uVar1);
      iVar3 = iVar3 - iVar2;
      for (; (iVar3 != 0 && (iVar3 = iVar3 + -1, *pcVar4 == '0')); pcVar4 = pcVar4 + 1) {
      }
    }
    qstpncpy(param_1,pcVar4,param_2);
  }
  else {
    num2str_uint32(param_1,param_3,uVar1,1);
  }
  FUN_1015efaf0(uStack_48 ^ (ulonglong)auStack_98);
  return;
}

