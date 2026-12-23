// requested: patch_fixup_value
// resolved: patch_fixup_value @ 10009e120


ulonglong patch_fixup_value(undefined8 param_1,ushort *param_2)

{
  byte bVar1;
  char cVar2;
  ushort uVar3;
  byte bVar4;
  ulonglong uVar5;
  ulonglong uVar6;
  longlong lVar7;
  ulonglong uVar8;
  ulonglong uVar9;
  ulonglong uStackX_10;
  
                    /* 0x9e120  1288  patch_fixup_value */
  uVar3 = *param_2;
  uVar6 = *(ulonglong *)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x620);
  if ((short)uVar3 < 0) {
    if (((uVar3 & 0x7fff) == 0) || (*(ulonglong *)(uVar6 + 0x18) <= (ulonglong)(uVar3 & 0xffff7fff))
       ) goto code_r0x00010009e1a3;
    uVar6 = *(ulonglong *)(uVar6 + 0x10);
    lVar7 = *(longlong *)(uVar6 + (ulonglong)(uVar3 & 0xffff7fff) * 0x10);
  }
  else {
    uVar6 = (ulonglong)(uVar3 - 1);
    if (0xf < (ushort)(uVar3 - 1)) goto code_r0x00010009e1a3;
    lVar7 = *(longlong *)(&UNK_1019945e0 + (ulonglong)uVar3 * 8);
  }
  if (lVar7 == 0) {
code_r0x00010009e1a3:
    return uVar6 & 0xffffffffffffff00;
  }
  if (*(code **)(lVar7 + 0x30) != (code *)0x0) {
                    /* WARNING: Could not recover jumptable at 0x00010009e18e. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar6 = (**(code **)(lVar7 + 0x30))(lVar7,param_1,param_2);
    return uVar6;
  }
  uStackX_10 = *(longlong *)(param_2 + 0x10) + *(longlong *)(param_2 + 0xc);
  bVar4 = FUN_10009da00((*(longlong **)(lRam0000000101fddb40 + 0x668))[3],lVar7,&uStackX_10);
  bVar1 = *(byte *)(lVar7 + 0x16);
  uVar6 = 0;
  if (bVar1 < 0x40) {
    uVar9 = uStackX_10 >> (bVar1 & 0x3f);
  }
  else {
    uVar9 = 0;
  }
  uVar5 = (ulonglong)*(byte *)(lVar7 + 0x14) << 3;
  if ((int)((uint)*(byte *)(lVar7 + 0x15) - (uint)bVar1) < (int)uVar5) {
    uVar5 = (ulonglong)*(byte *)(lVar7 + 0x14);
    if (uVar5 == 1) {
      uVar5 = get_byte(param_1);
      uVar8 = uVar5 & 0xff;
code_r0x00010009d6ad:
      if ((ulonglong)*(byte *)(lVar7 + 0x15) - (ulonglong)*(byte *)(lVar7 + 0x16) < 0x40) {
        uVar6 = -1L << (*(byte *)(lVar7 + 0x15) - *(byte *)(lVar7 + 0x16) & 0x3f);
      }
      uVar9 = uVar9 | uVar6 & uVar8;
      goto code_r0x00010009d6da;
    }
    if (uVar5 == 2) {
      uVar5 = get_word(param_1);
      uVar8 = uVar5 & 0xffff;
      goto code_r0x00010009d6ad;
    }
    uVar5 = uVar5 - 4;
    if (uVar5 == 0) {
      uVar5 = get_dword(param_1);
      uVar8 = uVar5 & 0xffffffff;
      goto code_r0x00010009d6ad;
    }
    if (uVar5 == 4) {
      uVar5 = get_qword(param_1);
      uVar8 = uVar5;
      goto code_r0x00010009d6ad;
    }
code_r0x00010009d6f2:
    uVar5 = uVar5 & 0xffffffffffffff00;
  }
  else {
code_r0x00010009d6da:
    cVar2 = *(char *)(lVar7 + 0x14);
    if (cVar2 == '\x01') {
      put_byte(param_1,uVar9);
    }
    else if (cVar2 == '\x02') {
      func_0x0001001e7b80(param_1,uVar9);
    }
    else if (cVar2 == '\x04') {
      func_0x0001001e7b40(param_1,uVar9);
    }
    else {
      if (cVar2 != '\b') goto code_r0x00010009d6f2;
      func_0x0001001e7b60(param_1,uVar9);
    }
    uVar5 = (ulonglong)bVar4;
  }
  return uVar5;
}

