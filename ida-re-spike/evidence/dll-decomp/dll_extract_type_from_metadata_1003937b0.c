// requested: extract_type_from_metadata
// resolved: extract_type_from_metadata @ 1003937b0


longlong * extract_type_from_metadata(longlong param_1,char *param_2,char *param_3)

{
  longlong *plVar1;
  char cVar2;
  longlong lVar3;
  char *pcVar4;
  ulonglong uVar5;
  longlong lVar6;
  longlong lVar7;
  undefined8 unaff_R14;
  
                    /* 0x3937b0  428  extract_type_from_metadata */
  cVar2 = '\0';
  if (param_2 < param_3) {
    cVar2 = *param_2;
    param_2 = param_2 + 1;
  }
  *(bool *)param_1 = cVar2 != '\0';
  pcVar4 = (char *)func_0x0001015f0dea(param_2,0,(longlong)param_3 - (longlong)param_2);
  if (pcVar4 == (char *)0x0) {
    pcVar4 = param_3;
  }
  else {
    FUN_10002b430(param_1 + 0x20,pcVar4 + 1,param_3 + (-1 - (longlong)pcVar4));
  }
  lVar7 = (longlong)pcVar4 - (longlong)param_2;
  plVar1 = (longlong *)(param_1 + 8);
  lVar6 = *(longlong *)(param_1 + 0x10) + -1;
  if (*(longlong *)(param_1 + 0x10) == 0) {
    lVar6 = 0;
  }
  uVar5 = lVar7 + 1 + lVar6;
  if (*(ulonglong *)(param_1 + 0x18) < uVar5) {
    lVar3 = qvector_reserve(plVar1,*plVar1,uVar5,1,unaff_R14);
    *plVar1 = lVar3;
  }
  *(ulonglong *)(param_1 + 0x10) = uVar5;
  *(undefined1 *)(*plVar1 + lVar6 + lVar7) = 0;
  func_0x0001015f0dc6(*plVar1 + lVar6,param_2,lVar7);
  return plVar1;
}

