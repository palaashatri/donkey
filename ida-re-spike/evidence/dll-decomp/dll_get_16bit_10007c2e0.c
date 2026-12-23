// requested: get_16bit
// resolved: get_16bit @ 10007c2e0


ulonglong get_16bit(ulonglong param_1)

{
  longlong lVar1;
  code *pcVar2;
  char cVar3;
  ushort uVar4;
  uint uVar5;
  byte bVar6;
  int iVar7;
  uint uVar8;
  ulonglong uVar9;
  longlong *plVar10;
  ulonglong uVar11;
  ulonglong uStackX_8;
  ulonglong uStack_48;
  ulonglong uStack_40;
  uint uStack_38;
  char cStack_34;
  
                    /* 0x7c2e0  524  get_16bit */
  lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  if ((*(int *)(*(longlong *)(lVar1 + 0x10) + 0x10) == *(int *)(*(longlong *)(lVar1 + 0x10) + 0x14))
     || (cVar3 = FUN_1000835c0(lVar1,param_1), cVar3 == '\x02')) {
    iVar7 = *(int *)(*(longlong *)(lVar1 + 0x10) + 0x10);
  }
  else {
    iVar7 = *(int *)(*(longlong *)(lVar1 + 0x10) + 0x14);
  }
  plVar10 = (longlong *)(lVar1 + 0x10);
  if (iVar7 < 0x11) {
    if (iVar7 < 9) {
      uVar4 = FUN_10006fa30(lVar1,param_1);
      return (ulonglong)uVar4;
    }
    FUN_10006f6a0(lVar1,&uStackX_8,param_1);
    return uStackX_8;
  }
  uStack_48 = 0;
  uStack_38 = 0;
  uStack_40 = param_1;
  cStack_34 = getinf_flag(3,0x40);
  uVar5 = uStack_38;
  uVar11 = 0x100000000;
  if ((int)uStack_38 < 1) {
    uVar9 = 0x100000000;
    if (*(int *)(*(longlong *)(lVar1 + 0x18) + 0x18) == 8) {
      uVar9 = 0xffffffffffffffff;
    }
    cVar3 = '\0';
    if (uStack_40 < uVar9) {
      cVar3 = FUN_10006f6a0(lVar1,&uStack_48);
      uStack_40 = uStack_40 + 1;
    }
    if (cVar3 != '\0') {
      if ((*(int *)(*(longlong *)(lVar1 + 0x10) + 0x10) ==
           *(int *)(*(longlong *)(lVar1 + 0x10) + 0x14)) ||
         (cVar3 = FUN_1000835c0(lVar1,uStack_40 - 1), cVar3 == '\x02')) {
        uVar5 = *(uint *)(*(longlong *)(lVar1 + 0x10) + 0x10);
      }
      else {
        uVar5 = *(uint *)(*(longlong *)(lVar1 + 0x10) + 0x14);
      }
      if (cStack_34 != '\0') {
        uVar5 = uVar5 + 7 & 0xfffffff8;
      }
      uVar8 = uVar5;
      goto code_r0x00010006c6c3;
    }
    uStack_38 = 0;
    uVar5 = 0xff;
  }
  else {
    if (uStack_40 == 0) goto code_r0x00010006c80e;
    if ((*(int *)(*plVar10 + 0x10) == *(int *)(*plVar10 + 0x14)) ||
       (cVar3 = FUN_1000835c0(lVar1,uStack_40 - 1), cVar3 == '\x02')) {
      uVar8 = *(uint *)(*plVar10 + 0x10);
    }
    else {
      uVar8 = *(uint *)(*plVar10 + 0x14);
    }
code_r0x00010006c6c3:
    uStack_38 = uVar5 - 8;
    uVar5 = uVar8 - uVar5;
    if (cStack_34 != '\0') {
      uVar5 = uStack_38;
    }
    uVar5 = (uint)(uStack_48 >> ((byte)uVar5 & 0x3f));
  }
  uVar8 = uStack_38;
  if ((int)uStack_38 < 1) {
    if (*(int *)(*(longlong *)(lVar1 + 0x18) + 0x18) == 8) {
      uVar11 = 0xffffffffffffffff;
    }
    cVar3 = '\0';
    if (uStack_40 < uVar11) {
      cVar3 = FUN_10006f6a0(lVar1,&uStack_48,uStack_40);
      uStack_40 = uStack_40 + 1;
    }
    if (cVar3 == '\0') {
      uVar8 = 0xff;
      goto code_r0x00010006c79d;
    }
    if ((*(int *)(*(longlong *)(lVar1 + 0x10) + 0x10) ==
         *(int *)(*(longlong *)(lVar1 + 0x10) + 0x14)) ||
       (cVar3 = FUN_1000835c0(lVar1,uStack_40 - 1), cVar3 == '\x02')) {
      uVar8 = *(uint *)(*(longlong *)(lVar1 + 0x10) + 0x10);
    }
    else {
      uVar8 = *(uint *)(*(longlong *)(lVar1 + 0x10) + 0x14);
    }
    if (cStack_34 != '\0') {
      uVar8 = uVar8 + 7 & 0xfffffff8;
    }
    cVar3 = (char)uVar8;
  }
  else {
    if (uStack_40 == 0) {
code_r0x00010006c80e:
      if (under_debugger == '\0') {
        interr(0xb1f);
        pcVar2 = (code *)swi(3);
        uVar11 = (*pcVar2)();
        return uVar11;
      }
      pcVar2 = (code *)swi(3);
      uVar11 = (*pcVar2)();
      return uVar11;
    }
    if ((*(int *)(*(longlong *)(lVar1 + 0x10) + 0x10) ==
         *(int *)(*(longlong *)(lVar1 + 0x10) + 0x14)) ||
       (cVar3 = FUN_1000835c0(lVar1,uStack_40 - 1), cVar3 == '\x02')) {
      cVar3 = (char)*(undefined4 *)(*(longlong *)(lVar1 + 0x10) + 0x10);
    }
    else {
      cVar3 = (char)*(undefined4 *)(*(longlong *)(lVar1 + 0x10) + 0x14);
    }
  }
  if (cStack_34 == '\0') {
    bVar6 = cVar3 - (char)uVar8;
  }
  else {
    bVar6 = (char)uVar8 - 8;
  }
  uVar8 = (uint)(uStack_48 >> (bVar6 & 0x3f));
code_r0x00010006c79d:
  uVar5 = uVar5 & 0xff;
  uVar8 = uVar8 & 0xff;
  if (cStack_34 == '\0') {
    uVar8 = uVar8 << 8;
  }
  else {
    uVar5 = uVar5 << 8;
  }
  return (ulonglong)(uVar5 + uVar8);
}

