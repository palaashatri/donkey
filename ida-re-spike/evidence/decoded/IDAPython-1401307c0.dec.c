// keyword: IDAPython  string: 0x1403bb8e0
// function: 1401307c0
// decoded function: FUN_1401307c0


void FUN_1401307c0(longlong param_1,undefined8 param_2,undefined8 param_3)

{
  longlong lVar1;
  longlong lVar2;
  int iVar3;
  undefined **_Str1;
  undefined **_Str2;
  int *piVar4;
  longlong lVar5;
  ulonglong uVar6;
  longlong lVar7;
  longlong *plVar8;
  ulonglong uVar9;
  longlong *plVar10;
  ulonglong uVar11;
  ulonglong uVar12;
  longlong lStackX_20;
  longlong lStack_60;
  ulonglong uStack_58;
  longlong lStack_50;
  
  lVar1 = *(longlong *)(param_1 + 0x1b8);
  uVar11 = 0;
  if (*(longlong *)(lVar1 + 0x18) != 0) {
    lStackX_20 = 0;
    do {
      uVar12 = 0;
      plVar10 = (longlong *)(*(longlong *)(lVar1 + 0x10) + lStackX_20);
      lStack_60 = 0;
      uStack_58 = 0;
      lStack_50 = 0;
      uVar9 = uVar12;
      if (*(longlong *)(param_1 + 0x1b8) != 0) {
        uVar9 = *(ulonglong *)(*(longlong *)(param_1 + 0x1b8) + 8);
      }
      FUN_140131ea0(param_1,&lStack_60,uVar9,uVar11 & 0xffffffff);
      uVar6 = uStack_58;
      lVar7 = lStack_60;
      uVar9 = plVar10[1];
      if (uVar9 == uStack_58) {
        if (uVar9 != 0) {
          plVar8 = (longlong *)(lStack_60 + 0x10);
          piVar4 = (int *)(*plVar10 + 0x24);
          do {
            if (*piVar4 != *(int *)((longlong)plVar8 + 0x14)) goto LAB_1401308bf;
            _Str2 = &PTR_14038bf10;
            if (*plVar8 != 0) {
              _Str2 = (undefined **)plVar8[-1];
            }
            _Str1 = &PTR_14038bf10;
            if (*(longlong *)(piVar4 + -5) != 0) {
              _Str1 = *(undefined ***)(piVar4 + -7);
            }
            iVar3 = strcmp((char *)_Str1,(char *)_Str2);
            if (iVar3 != 0) goto LAB_1401308bf;
            uVar12 = uVar12 + 1;
            piVar4 = piVar4 + 0x44;
            plVar8 = plVar8 + 0x22;
          } while (uVar12 < uVar9);
        }
      }
      else {
LAB_1401308bf:
        lVar5 = lVar7;
        if (DAT_140639cec == '\0') {
          FUN_1400265f0(
                       "WARNING: It appears the graph_viewer_t instance is changing its\nWARNING: textual/color data without calling refresh() afterwards.\nWARNING: In order to provide backwards-compatibility, IDA will\nWARNING: still consider the new data, but later versions of IDA\nWARNING: will likely not. Please consider calling refresh_viewer()\nWARNING: (or the Refresh() method if you are using IDAPython)\nWARNING: after changes occur in the data.\n"
                       );
          DAT_140639cec = '\x01';
          lVar5 = lStack_60;
        }
        lVar7 = *plVar10;
        uVar6 = plVar10[1];
        lVar2 = plVar10[2];
        *plVar10 = lVar5;
        plVar10[1] = uStack_58;
        plVar10[2] = lStack_50;
        lStack_60 = lVar7;
        uStack_58 = uVar6;
        lStack_50 = lVar2;
      }
      if (lVar7 != 0) {
        if (uVar6 != 0) {
          lVar5 = 0;
          do {
            FUN_14002e980(lVar5 + lVar7);
            lVar5 = lVar5 + 0x110;
            uVar6 = uVar6 - 1;
            lVar7 = lStack_60;
          } while (uVar6 != 0);
        }
        uStack_58 = 0;
        qfree(lVar7);
      }
      uVar11 = uVar11 + 1;
      lStackX_20 = lStackX_20 + 0x18;
    } while (uVar11 < *(ulonglong *)(lVar1 + 0x18));
  }
  FUN_14013e720(param_1,param_2,param_3);
  return;
}

