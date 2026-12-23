// requested: get_loader_name_from_dll
// resolved: get_loader_name_from_dll @ 100253040


longlong get_loader_name_from_dll(void)

{
  bool bVar1;
  longlong lVar2;
  undefined1 *puVar3;
  longlong lVar4;
  bool bVar5;
  uint uStackX_14;
  
                    /* 0x253040  678  get_loader_name_from_dll */
  bVar5 = false;
  lVar2 = func_0x0001003a59d0();
  if (lVar2 == 0) {
    return 0;
  }
  puVar3 = (undefined1 *)func_0x0001015e16a8(lVar2,0x2e);
  if (puVar3 == (undefined1 *)0x0) {
    lVar4 = (ulonglong)uStackX_14 << 0x20;
  }
  else {
    lVar4 = find_extlang(puVar3 + 1,0);
    bVar5 = true;
    if (lVar4 == 0) {
      bVar1 = true;
      goto code_r0x000100253097;
    }
  }
  bVar1 = false;
code_r0x000100253097:
  if ((bVar5) && (lVar4 != 0)) {
    *(int *)(lVar4 + 0xc) = *(int *)(lVar4 + 0xc) + -1;
  }
  if ((((bVar1) && (*puVar3 = 0, (undefined1 *)(lVar2 + 2) < puVar3)) && (puVar3[-2] == '3')) &&
     (puVar3[-1] == '2')) {
    puVar3[-2] = 0;
  }
  qstrlwr(lVar2);
  return lVar2;
}

