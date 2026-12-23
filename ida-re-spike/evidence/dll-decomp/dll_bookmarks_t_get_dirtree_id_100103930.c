// requested: bookmarks_t_get_dirtree_id
// resolved: bookmarks_t_get_dirtree_id @ 100103930


char bookmarks_t_get_dirtree_id(longlong param_1)

{
  longlong *plVar1;
  int iVar2;
  int iVar3;
  undefined *apuStack_28 [2];
  undefined4 uStack_18;
  undefined8 uStack_10;
  
                    /* 0x103930  105  bookmarks_t_get_dirtree_id */
  plVar1 = *(longlong **)(param_1 + 0x28);
  apuStack_28[0] = &UNK_10198f488;
  iVar2 = func_0x0001000a5980(apuStack_28);
  iVar3 = (**(code **)(*plVar1 + 0x70))(plVar1);
  if (iVar2 == iVar3) {
    return '\x04';
  }
  plVar1 = *(longlong **)(param_1 + 0x28);
  apuStack_28[0] = &UNK_1019976c8;
  uStack_18 = 0;
  uStack_10 = 0xfffffffffffffffe;
  iVar2 = func_0x0001001274f0(apuStack_28);
  iVar3 = (**(code **)(*plVar1 + 0x70))(plVar1);
  return (iVar2 != iVar3) + '\x06';
}

