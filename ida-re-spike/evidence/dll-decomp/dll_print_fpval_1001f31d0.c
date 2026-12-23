// requested: print_fpval
// resolved: print_fpval @ 1001f31d0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void print_fpval(longlong param_1,undefined8 param_2,undefined8 param_3,uint param_4)

{
  byte bVar1;
  char cVar2;
  short sVar3;
  int iVar4;
  undefined1 auStack_68 [32];
  undefined1 auStack_48 [16];
  ulonglong uStack_38;
  
                    /* 0x1f31d0  1312  print_fpval */
  uStack_38 = _DAT_101fb7140 ^ (ulonglong)auStack_68;
  if ((param_4 < 0xd) && (bVar1 = (&UNK_1019ab588)[(int)param_4], -1 < (char)bVar1)) {
    sVar3 = (short)((int)param_4 / 2) + -1;
    iVar4 = FUN_10004bce0(0x4b,param_3,auStack_48,sVar3);
    if (iVar4 == 0) {
      iVar4 = ieee_realcvt(param_3,auStack_48,sVar3);
    }
    if (iVar4 == 1) {
      cVar2 = *(char *)((ulonglong)bVar1 + 0x400 + lRam0000000101fddb40);
      if ((cVar2 != '\0') && (param_1 != 0)) {
        realtoasc(param_1,param_2,auStack_48,
                  (*(int *)(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x110) << 8 |
                  *(uint *)(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x114)) << 8 | (int)cVar2)
        ;
      }
    }
  }
  FUN_1015efaf0(uStack_38 ^ (ulonglong)auStack_68);
  return;
}

