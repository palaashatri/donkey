// requested: qerrstr
// resolved: qerrstr @ 1003b3de0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void qerrstr(int param_1)

{
  ulonglong uVar1;
  longlong *plVar2;
  longlong lVar3;
  int iVar4;
  int *piVar5;
  longlong lVar6;
  longlong lVar7;
  longlong unaff_GS_OFFSET;
  undefined1 auStack_438 [32];
  undefined1 auStack_418 [1024];
  ulonglong uStack_18;
  
                    /* 0x3b3de0  1352  qerrstr */
  uStack_18 = _DAT_101fb7140 ^ (ulonglong)auStack_438;
  if (param_1 == -1) {
    piVar5 = (int *)_errno();
    param_1 = *piVar5;
  }
  lVar3 = *(longlong *)(*(longlong *)(unaff_GS_OFFSET + 0x58) + (ulonglong)__tls_index * 8);
  plVar2 = (longlong *)(lVar3 + 0xc0);
  iVar4 = strerror_s(auStack_418,0x400,param_1);
  if (iVar4 == 0) {
    lVar6 = func_0x0001015f0e20(auStack_418);
    if (lVar6 == 0) {
      *(undefined8 *)(lVar3 + 200) = 0;
    }
    else {
      uVar1 = lVar6 + 1;
      if (*(ulonglong *)(lVar3 + 0xd0) < uVar1) {
        lVar7 = qvector_reserve(plVar2,*plVar2,uVar1,1);
        *plVar2 = lVar7;
      }
      *(ulonglong *)(lVar3 + 200) = uVar1;
      func_0x0001015f0dc6(*plVar2,auStack_418,lVar6);
      *(undefined1 *)(lVar6 + *plVar2) = 0;
    }
  }
  else {
    FUN_10002cc20(plVar2,&UNK_1019c7f10,param_1);
  }
  FUN_1015efaf0(uStack_18 ^ (ulonglong)auStack_438);
  return;
}

