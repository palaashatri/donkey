// requested: diff_source_merge_region
// resolved: diff_source_merge_region @ 100161670


void diff_source_merge_region(longlong *param_1,longlong *param_2,ulonglong *param_3)

{
  code *pcVar1;
  bool bVar2;
  bool bVar3;
  bool bVar4;
  bool bVar5;
  ulonglong uVar6;
  ulonglong uVar7;
  
  uVar7 = param_3[1];
  bVar2 = false;
  bVar5 = false;
  bVar4 = false;
                    /* 0x161670  335  diff_source_merge_region */
  uVar6 = uVar7;
code_r0x00010015f9c8:
  bVar3 = false;
  if (bVar5) goto code_r0x00010015fa0b;
code_r0x00010015f9cf:
  do {
    if (bVar2) {
      if (under_debugger == '\0') {
        interr(0x741);
        pcVar1 = (code *)swi(3);
        (*pcVar1)();
        return;
      }
      pcVar1 = (code *)swi(3);
      (*pcVar1)();
      return;
    }
    bVar5 = true;
    uVar6 = (**(code **)(*param_1 + 0x20))(param_1,uVar6,2);
    if ((uVar6 < *param_3) || (param_3[1] <= uVar6)) {
      bVar2 = true;
      uVar6 = *param_3;
    }
    if (!bVar3) {
code_r0x00010015fa0b:
      if (bVar4) {
        if (under_debugger == '\0') {
          interr(0x742);
          pcVar1 = (code *)swi(3);
          (*pcVar1)();
          return;
        }
        pcVar1 = (code *)swi(3);
        (*pcVar1)();
        return;
      }
      bVar3 = true;
      uVar7 = (**(code **)(*param_2 + 0x20))(param_2,uVar7,2);
      if ((uVar7 < *param_3) || (param_3[1] <= uVar7)) {
        bVar4 = true;
        uVar7 = *param_3;
      }
    }
    if ((uVar6 < uVar7) || ((bVar2 && (!bVar4)))) break;
    if (uVar6 <= uVar7) {
      if (bVar2) {
        if (bVar4) {
          return;
        }
        if (under_debugger == '\0') {
          interr(0x743);
          pcVar1 = (code *)swi(3);
          (*pcVar1)();
          return;
        }
        pcVar1 = (code *)swi(3);
        (*pcVar1)();
        return;
      }
      if (!bVar4) {
        (**(code **)(*param_1 + 0x58))(param_1,param_2,uVar7);
        bVar3 = false;
        goto code_r0x00010015f9cf;
      }
    }
    (**(code **)(*param_1 + 0x50))(param_1,uVar6);
  } while( true );
  (**(code **)(*param_1 + 0x48))(param_1,param_2,uVar7);
  goto code_r0x00010015f9c8;
}

