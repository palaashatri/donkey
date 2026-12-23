// requested: b2a64
// resolved: b2a64 @ 1000aa340


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void b2a64(undefined8 param_1,ulonglong param_2,ulonglong param_3,undefined4 param_4,
          undefined4 param_5)

{
  int iVar1;
  undefined4 uVar2;
  int iVar3;
  char *pcVar4;
  undefined1 auStack_e8 [40];
  char acStack_c0 [40];
  char acStack_98 [80];
  ulonglong uStack_48;
  
                    /* 0xaa340  81  b2a64 */
  uStack_48 = _DAT_101fb7140 ^ (ulonglong)auStack_e8;
  iVar1 = func_0x0001003bd0a0(param_4,8);
  if (iVar1 < 5) {
    uVar2 = FUN_1003bd0c0(param_5);
    iVar1 = func_0x0001003bd0a0(iVar1,4);
    if ((0x20 < param_2) && (iVar1 == 4)) {
      num2str_uint32(param_1,param_3 & 0xffffffff,uVar2,1);
      goto code_r0x0001000aa493;
    }
    num2str_uint32(acStack_c0,param_3 & 0xffffffff,uVar2,1);
    pcVar4 = acStack_c0;
    if (iVar1 != 4) {
      iVar3 = b2a_width(4,uVar2);
      iVar1 = b2a_width(iVar1,uVar2);
      iVar3 = iVar3 - iVar1;
      for (; (iVar3 != 0 && (iVar3 = iVar3 + -1, *pcVar4 == '0')); pcVar4 = pcVar4 + 1) {
      }
    }
  }
  else {
    uVar2 = FUN_1003bd0c0(param_5);
    if ((0x40 < param_2) && (iVar1 == 8)) {
      num2str_uint64(param_1,param_3,uVar2,1);
      goto code_r0x0001000aa493;
    }
    num2str_uint64(acStack_98,param_3,uVar2,1);
    pcVar4 = acStack_98;
    if (iVar1 != 8) {
      iVar3 = b2a_width(8,uVar2);
      iVar1 = b2a_width(iVar1,uVar2);
      iVar3 = iVar3 - iVar1;
      for (; (iVar3 != 0 && (iVar3 = iVar3 + -1, *pcVar4 == '0')); pcVar4 = pcVar4 + 1) {
      }
    }
  }
  qstpncpy(param_1,pcVar4,param_2);
code_r0x0001000aa493:
  FUN_1015efaf0(uStack_48 ^ (ulonglong)auStack_e8);
  return;
}

