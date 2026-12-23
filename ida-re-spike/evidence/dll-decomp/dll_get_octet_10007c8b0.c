// requested: get_octet
// resolved: get_octet @ 10007c8b0


ulonglong get_octet(undefined1 *param_1,ulonglong *param_2)

{
  longlong lVar1;
  code *pcVar2;
  int iVar3;
  char cVar4;
  uint uVar5;
  ulonglong uVar6;
  ulonglong in_RAX;
  ulonglong uVar7;
  ulonglong uVar8;
  uint uVar9;
  
                    /* 0x7c8b0  725  get_octet */
  lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  if (param_2 == (ulonglong *)0x0) {
    *param_1 = 0xff;
    return in_RAX & 0xffffffffffffff00;
  }
  uVar9 = (uint)param_2[2];
  if ((int)uVar9 < 1) {
    uVar7 = 0x100000000;
    if (*(int *)(*(longlong *)(lVar1 + 0x18) + 0x18) == 8) {
      uVar7 = 0xffffffffffffffff;
    }
    uVar8 = param_2[1];
    uVar6 = CONCAT71((int7)((ulonglong)*(longlong *)(lVar1 + 0x18) >> 8),uVar8 < uVar7);
    if (uVar8 < uVar7) {
      uVar6 = FUN_10006f6a0(lVar1,param_2,uVar8);
      param_2[1] = param_2[1] + 1;
      uVar8 = param_2[1];
    }
    if ((char)uVar6 == '\0') {
      *(undefined4 *)(param_2 + 2) = 0;
      *param_1 = 0xff;
      return uVar6;
    }
    if ((*(int *)(*(longlong *)(lVar1 + 0x10) + 0x10) ==
         *(int *)(*(longlong *)(lVar1 + 0x10) + 0x14)) ||
       (cVar4 = FUN_1000835c0(lVar1,uVar8 - 1), cVar4 == '\x02')) {
      uVar9 = *(uint *)(*(longlong *)(lVar1 + 0x10) + 0x10);
    }
    else {
      uVar9 = *(uint *)(*(longlong *)(lVar1 + 0x10) + 0x14);
    }
    if (*(char *)((longlong)param_2 + 0x14) != '\0') {
      uVar9 = uVar9 + 7 & 0xfffffff8;
    }
    uVar5 = uVar9;
  }
  else {
    if (param_2[1] == 0) {
      if (under_debugger == '\0') {
        interr(0xb1f);
        pcVar2 = (code *)swi(3);
        uVar7 = (*pcVar2)();
        return uVar7;
      }
      pcVar2 = (code *)swi(3);
      uVar7 = (*pcVar2)();
      return uVar7;
    }
    if ((*(int *)(*(longlong *)(lVar1 + 0x10) + 0x10) ==
         *(int *)(*(longlong *)(lVar1 + 0x10) + 0x14)) ||
       (cVar4 = FUN_1000835c0(lVar1,param_2[1] - 1), cVar4 == '\x02')) {
      uVar5 = *(uint *)(*(longlong *)(lVar1 + 0x10) + 0x10);
    }
    else {
      uVar5 = *(uint *)(*(longlong *)(lVar1 + 0x10) + 0x14);
    }
  }
  *(uint *)(param_2 + 2) = uVar9 - 8;
  iVar3 = uVar9 - 8;
  if (*(char *)((longlong)param_2 + 0x14) == '\0') {
    iVar3 = uVar5 - uVar9;
  }
  uVar7 = *param_2 >> ((byte)iVar3 & 0x3f);
  *param_1 = (char)uVar7;
  return CONCAT71((int7)(uVar7 >> 8),1);
}

