// requested: get_loader_name
// resolved: get_loader_name @ 100252f00


undefined8 get_loader_name(undefined8 param_1,undefined8 param_2)

{
  bool bVar1;
  longlong lVar2;
  undefined1 *puVar3;
  longlong lVar4;
  undefined8 uVar5;
  bool bVar6;
  undefined4 uStackX_18;
  undefined4 uStackX_1c;
  longlong alStack_38 [4];
  
                    /* 0x252f00  677  get_loader_name */
  bVar6 = false;
  uStackX_18 = 0xffffffff;
  netnode_check(&uStackX_18,&UNK_1019996f8,0,1);
  alStack_38[0] = 0;
  alStack_38[1] = 0;
  alStack_38[2] = 0;
  lVar2 = netnode_qsupstr(uStackX_18,alStack_38,0,0x53);
  if (lVar2 < 1) {
    uVar5 = 0xffffffffffffffff;
    goto code_r0x000100253009;
  }
  lVar2 = func_0x0001003a59d0(alStack_38[0]);
  if (lVar2 != 0) {
    puVar3 = (undefined1 *)func_0x0001015e16a8(lVar2,0x2e);
    if (puVar3 == (undefined1 *)0x0) {
      lVar4 = CONCAT44(uStackX_1c,uStackX_18);
code_r0x000100252fb8:
      bVar1 = false;
    }
    else {
      lVar4 = find_extlang(puVar3 + 1,0);
      bVar6 = true;
      if (lVar4 != 0) goto code_r0x000100252fb8;
      bVar1 = true;
    }
    if ((bVar6) && (lVar4 != 0)) {
      *(int *)(lVar4 + 0xc) = *(int *)(lVar4 + 0xc) + -1;
    }
    if ((((bVar1) && (*puVar3 = 0, (undefined1 *)(lVar2 + 2) < puVar3)) && (puVar3[-2] == '3')) &&
       (puVar3[-1] == '2')) {
      puVar3[-2] = 0;
    }
    qstrlwr(lVar2);
  }
  qstrncpy(param_1,lVar2,param_2);
  uVar5 = func_0x0001015e16f0(param_1);
code_r0x000100253009:
  if (alStack_38[0] != 0) {
    alStack_38[1] = 0;
    func_0x0001003a0e10();
  }
  return uVar5;
}

