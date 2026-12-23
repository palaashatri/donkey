// requested: merge_handler_init
// resolved: merge_handler_init @ 100129720


void merge_handler_init(longlong param_1,code *param_2)

{
  longlong lVar1;
  int iVar2;
  longlong lVar3;
  longlong *plVar4;
  
                    /* 0x129720  1126  merge_handler_init */
  lVar1 = *(longlong *)(param_1 + 8);
  iVar2 = 0;
  *(undefined8 *)(param_1 + 0x48) = 0;
  if (0 < *(int *)(lVar1 + 0x1c)) {
    lVar3 = 0x10;
    plVar4 = (longlong *)(param_1 + 0x38);
    do {
      lVar1 = (*param_2)(param_1,lVar1,*(undefined4 *)(lVar3 + lVar1));
      *plVar4 = lVar1;
      lVar3 = lVar3 + 4;
      plVar4 = plVar4 + 1;
      *(int *)(lVar1 + 0xc) = iVar2;
      iVar2 = iVar2 + 1;
      lVar1 = *(longlong *)(param_1 + 8);
    } while (iVar2 < *(int *)(lVar1 + 0x1c));
  }
  return;
}

