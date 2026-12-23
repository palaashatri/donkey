// requested: get_fixup_value
// resolved: get_fixup_value @ 10009ddb0


ulonglong get_fixup_value(undefined8 param_1,ushort param_2)

{
  char cVar1;
  longlong *plVar2;
  byte bVar3;
  ushort uVar4;
  uint uVar5;
  ulonglong uVar6;
  int iVar7;
  longlong lVar8;
  ulonglong uVar9;
  
                    /* 0x9ddb0  621  get_fixup_value */
  plVar2 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  if ((short)param_2 < 0) {
    if ((param_2 & 0x7fff) == 0) {
      return 0;
    }
    uVar6 = (ulonglong)(param_2 & 0xffff7fff);
    if (*(ulonglong *)(*(longlong *)(*plVar2 + 0x620) + 0x18) <= uVar6) {
      return 0;
    }
    lVar8 = *(longlong *)(*(longlong *)(*(longlong *)(*plVar2 + 0x620) + 0x10) + uVar6 * 0x10);
  }
  else {
    if (0xf < (ushort)(param_2 - 1)) {
      return 0;
    }
    lVar8 = *(longlong *)(&UNK_1019945e0 + (ulonglong)(uint)param_2 * 8);
  }
  if (lVar8 == 0) {
    return 0;
  }
  if (*(code **)(lVar8 + 0x28) != (code *)0x0) {
    uVar6 = (**(code **)(lVar8 + 0x28))(lVar8);
    return *(ulonglong *)(plVar2[3] + 0x10) & uVar6;
  }
  if (*(char *)(lVar8 + 0x15) == '\0') {
    return 0;
  }
  cVar1 = *(char *)(lVar8 + 0x14);
  if (cVar1 == '\x01') {
    bVar3 = get_byte(param_1);
    uVar6 = (ulonglong)bVar3;
  }
  else if (cVar1 == '\x02') {
    uVar4 = func_0x00010007cc40(param_1);
    uVar6 = (ulonglong)uVar4;
  }
  else if (cVar1 == '\x04') {
    uVar5 = get_dword(param_1);
    uVar6 = (ulonglong)uVar5;
  }
  else {
    if (cVar1 != '\b') {
      return 0;
    }
    uVar6 = func_0x00010007c960(param_1);
  }
  uVar9 = 0;
  if (*(byte *)(lVar8 + 0x16) < 0x40) {
    uVar9 = uVar6 << (*(byte *)(lVar8 + 0x16) & 0x3f);
  }
  iVar7 = 0x40 - (uint)*(byte *)(lVar8 + 0x15);
  if (0 < iVar7) {
    uVar6 = 0x40 - (ulonglong)*(byte *)(lVar8 + 0x15);
    bVar3 = (byte)iVar7;
    lVar8 = 0;
    if (uVar6 < 0x40) {
      lVar8 = uVar9 << (bVar3 & 0x3f);
    }
    uVar9 = lVar8 >> 0x3f;
    if (uVar6 < 0x40) {
      uVar9 = lVar8 >> (bVar3 & 0x3f);
    }
  }
  return *(ulonglong *)(plVar2[3] + 0x10) & uVar9;
}

