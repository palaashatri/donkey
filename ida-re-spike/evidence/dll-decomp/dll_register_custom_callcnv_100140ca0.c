// requested: register_custom_callcnv
// resolved: register_custom_callcnv @ 100140ca0


ulonglong register_custom_callcnv(longlong param_1)

{
  char cVar1;
  longlong lVar2;
  int iVar3;
  longlong lVar4;
  ulonglong uVar5;
  longlong *plVar6;
  char *pcVar7;
  uint auStackX_8 [2];
  
                    /* 0x140ca0  1542  register_custom_callcnv */
  pcVar7 = "";
  lVar2 = *(longlong *)(lRam0000000101fddb40 + 0x5f8);
  if (*(longlong *)(param_1 + 0x20) != 0) {
    pcVar7 = *(char **)(param_1 + 0x18);
  }
  cVar1 = *pcVar7;
  pcVar7 = pcVar7 + 1;
  if ((cVar1 != '\0') && (((-1 < cVar1 && (iVar3 = isalpha(cVar1), iVar3 != 0)) || (cVar1 == '_'))))
  {
    cVar1 = *pcVar7;
    while (cVar1 != '\0') {
      pcVar7 = pcVar7 + 1;
      if (((cVar1 < '\0') || (iVar3 = isalnum(cVar1), iVar3 == 0)) && (cVar1 != '_')) {
        return 0;
      }
      cVar1 = *pcVar7;
    }
    if (*(char *)(lVar2 + 0x28) != '\0') {
      lVar4 = FUN_10013f220(lVar2,param_1 + 0x18,0);
      if (lVar4 == 0) {
        uVar5 = FUN_10013ec80(lVar2,param_1);
      }
      else {
        uVar5 = (ulonglong)*(uint *)(lVar4 + 0x18);
      }
      auStackX_8[0] = (uint)uVar5;
      if (auStackX_8[0] == 0) {
        return uVar5;
      }
      plVar6 = (longlong *)FUN_10013e950(lVar2,auStackX_8);
      *plVar6 = param_1;
      return (ulonglong)auStackX_8[0];
    }
  }
  return 0;
}

