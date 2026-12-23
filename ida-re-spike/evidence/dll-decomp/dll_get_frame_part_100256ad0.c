// requested: get_frame_part
// resolved: get_frame_part @ 100256ad0


void get_frame_part(ulonglong *param_1,longlong param_2,int param_3)

{
  code *pcVar1;
  char cVar2;
  int iVar3;
  longlong lVar4;
  longlong lVar5;
  ulonglong uVar6;
  ulonglong uVar7;
  ulonglong uVar8;
  undefined8 uStackX_8;
  
                    /* 0x256ad0  627  get_frame_part */
  if ((param_1 != (ulonglong *)0x0) && (param_2 != 0)) {
    lVar4 = get_ph();
    lVar5 = FUN_10004bce0(0x3c,&uStackX_8,param_2);
    if (lVar5 < 1) {
      cVar2 = get_func_bitness(param_2);
      iVar3 = 1 << (cVar2 + 4U & 0x1f);
      iVar3 = (int)((iVar3 >> 0x1f & 7U) + iVar3) >> 3;
    }
    else {
      iVar3 = (int)uStackX_8;
    }
    if (param_3 == 0) {
      uStackX_8 = 0;
      get_func_frame(&uStackX_8,param_2);
      uVar7 = func_0x0001000e1ea0(0,uStackX_8,0);
      uVar8 = (ulonglong)*(ushort *)(param_2 + 0x28) + *(longlong *)(param_2 + 0x20) +
              (longlong)iVar3;
      if (uVar8 < uVar7) {
        uVar7 = uVar7 - uVar8;
      }
      else {
        uVar7 = *(ulonglong *)(param_2 + 0x30);
      }
      uVar6 = *(ulonglong *)(param_2 + 0x30);
      if ((*(uint *)(lVar4 + 8) & 0x8000) != 0) {
        uVar8 = 0;
      }
      *param_1 = uVar8;
      if (uVar6 <= uVar7) {
        uVar6 = uVar7;
      }
      param_1[1] = uVar6 + uVar8;
      clear_tinfo_t(&uStackX_8);
    }
    else if (param_3 == 1) {
      if ((*(uint *)(lVar4 + 8) & 0x8000) == 0) {
        uVar7 = (ulonglong)*(ushort *)(param_2 + 0x28) + *(longlong *)(param_2 + 0x20);
        *param_1 = uVar7;
        param_1[1] = (longlong)iVar3 + uVar7;
      }
      else {
        uVar7 = *(ulonglong *)(param_2 + 0x30);
        *param_1 = uVar7;
        param_1[1] = (longlong)iVar3 + uVar7;
      }
    }
    else if (param_3 == 2) {
      if ((*(uint *)(lVar4 + 8) & 0x8000) == 0) {
        uVar7 = *(ulonglong *)(param_2 + 0x20);
        *param_1 = uVar7;
        param_1[1] = *(ushort *)(param_2 + 0x28) + uVar7;
      }
      else {
        uVar7 = (longlong)iVar3 + *(longlong *)(param_2 + 0x30);
        *param_1 = uVar7;
        param_1[1] = *(ushort *)(param_2 + 0x28) + uVar7;
      }
    }
    else {
      if (param_3 != 3) {
        if (under_debugger == '\0') {
          interr(0x387);
          pcVar1 = (code *)swi(3);
          (*pcVar1)();
          return;
        }
        pcVar1 = (code *)swi(3);
        (*pcVar1)();
        return;
      }
      if ((*(uint *)(lVar4 + 8) & 0x8000) == 0) {
        *param_1 = 0;
        param_1[1] = *(ulonglong *)(param_2 + 0x20);
      }
      else {
        uVar7 = (ulonglong)*(ushort *)(param_2 + 0x28) + *(longlong *)(param_2 + 0x30) +
                (longlong)iVar3;
        *param_1 = uVar7;
        param_1[1] = *(longlong *)(param_2 + 0x20) + uVar7;
      }
    }
  }
  return;
}

