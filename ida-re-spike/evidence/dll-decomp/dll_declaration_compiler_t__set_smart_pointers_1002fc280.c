// requested: declaration_compiler_t__set_smart_pointers
// resolved: declaration_compiler_t__set_smart_pointers @ 1002fc280


void declaration_compiler_t__set_smart_pointers(longlong param_1,longlong param_2)

{
  longlong *plVar1;
  longlong lVar2;
  ulonglong uVar3;
  ulonglong uVar4;
  undefined8 uVar5;
  longlong lVar6;
  ulonglong uVar7;
  longlong lVar8;
  longlong lVar9;
  ulonglong uVar10;
  ulonglong uStack_48;
  longlong lStack_40;
  undefined8 uStack_38;
  
                    /* 0x2fc280  269  declaration_compiler_t__set_smart_pointers */
  uStack_38 = 0;
  uStack_48 = 0;
  lStack_40 = 0;
  if (param_2 != 0) {
    lVar2 = func_0x0001015f0e20(param_2);
    lVar9 = lVar2 + 1;
    uVar3 = 0;
    if (lVar9 != 0) {
      uVar3 = qvector_reserve(&uStack_48,0,lVar9,1);
      uStack_48 = uVar3;
    }
    lStack_40 = lVar9;
    func_0x0001015f0dc6(uVar3,param_2,lVar2);
    *(undefined1 *)(uStack_48 + lVar2) = 0;
  }
  lVar2 = *(longlong *)(param_1 + 0x20);
  lVar9 = lStack_40 + -1;
  if (lStack_40 == 0) {
    lVar9 = 0;
  }
  uVar10 = lVar9 + uStack_48;
  uVar3 = uStack_48;
  while (uVar3 < uVar10) {
    uVar4 = func_0x0001015f0da8(uVar3,&UNK_101993de0);
    uVar7 = uVar10;
    if (uVar4 != 0) {
      uVar7 = uVar4;
    }
    lVar9 = uVar7 - uVar3;
    if (lVar9 != 0) {
      uVar7 = *(longlong *)(lVar2 + 0x68) + 1;
      if (*(ulonglong *)(lVar2 + 0x70) < uVar7) {
        uVar5 = qvector_reserve(lVar2 + 0x60,*(undefined8 *)(lVar2 + 0x60),uVar7,0x18);
        *(undefined8 *)(lVar2 + 0x60) = uVar5;
      }
      plVar1 = (longlong *)(*(longlong *)(lVar2 + 0x60) + *(longlong *)(lVar2 + 0x68) * 0x18);
      *plVar1 = 0;
      plVar1[1] = 0;
      plVar1[2] = 0;
      *(longlong *)(lVar2 + 0x68) = *(longlong *)(lVar2 + 0x68) + 1;
      lVar8 = plVar1[1] + -1;
      if (plVar1[1] == 0) {
        lVar8 = 0;
      }
      uVar7 = lVar8 + 1 + lVar9;
      if ((ulonglong)plVar1[2] < uVar7) {
        lVar6 = qvector_reserve(plVar1,*plVar1,uVar7,1);
        *plVar1 = lVar6;
      }
      plVar1[1] = uVar7;
      *(undefined1 *)(lVar8 + lVar9 + *plVar1) = 0;
      func_0x0001015f0dc6(*plVar1 + lVar8,uVar3,lVar9);
    }
    uVar3 = uVar4 + 1;
    if (uVar4 == 0) {
      uVar3 = uVar10;
    }
  }
  lVar9 = lStack_40 + -1;
  if (lStack_40 == 0) {
    lVar9 = 0;
  }
  if (lVar9 != 0) {
    strncmp((uStack_48 - 1) + lVar9,&UNK_101993de0,1);
  }
  if (uStack_48 != 0) {
    lStack_40 = 0;
    func_0x0001003afc60(uStack_48);
  }
  return;
}

