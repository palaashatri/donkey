// requested: install_custom_argloc
// resolved: install_custom_argloc @ 100260f60


int install_custom_argloc(undefined8 param_1)

{
  ulonglong uVar1;
  longlong lVar2;
  longlong lVar3;
  longlong *plVar4;
  int iVar5;
  
                    /* 0x260f60  961  install_custom_argloc */
  iVar5 = 0;
  lVar2 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  if (*(ulonglong *)(lVar2 + 0x8e0) != 0) {
    plVar4 = *(longlong **)(lVar2 + 0x8d8);
    do {
      if (*plVar4 == 0) break;
      iVar5 = iVar5 + 1;
      plVar4 = plVar4 + 1;
    } while ((ulonglong)(longlong)iVar5 < *(ulonglong *)(lVar2 + 0x8e0));
  }
  plVar4 = (longlong *)(lVar2 + 0x8d8);
  if ((longlong)iVar5 == *(longlong *)(lVar2 + 0x8e0)) {
    uVar1 = *(longlong *)(lVar2 + 0x8e0) + 1;
    if (*(ulonglong *)(lVar2 + 0x8e8) < uVar1) {
      lVar3 = qvector_reserve(plVar4,*plVar4,uVar1,8);
      *plVar4 = lVar3;
    }
    *(undefined8 *)(*plVar4 + *(longlong *)(lVar2 + 0x8e0) * 8) = param_1;
    *(longlong *)(lVar2 + 0x8e0) = *(longlong *)(lVar2 + 0x8e0) + 1;
  }
  else {
    *(undefined8 *)(*plVar4 + (longlong)iVar5 * 8) = param_1;
  }
  return iVar5 + 7;
}

