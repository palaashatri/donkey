// requested: get_loader_name
// resolved: get_loader_name @ 10025e3b0


undefined8 get_loader_name(undefined8 param_1,undefined8 param_2)

{
  bool bVar1;
  longlong lVar2;
  undefined1 *puVar3;
  longlong lVar4;
  undefined8 uVar5;
  bool bVar6;
  longlong alStackX_18 [2];
  longlong alStack_38 [4];
  
                    /* 0x25e3b0  678  get_loader_name */
  bVar6 = false;
  uVar5 = 0xffffffffffffffff;
  alStackX_18[0] = -1;
  netnode_check(alStackX_18,&UNK_1019b21c0,0,1);
  alStack_38[0] = 0;
  alStack_38[1] = 0;
  alStack_38[2] = 0;
  lVar2 = netnode_qsupstr(alStackX_18[0],alStack_38,0,0x53);
  if (lVar2 < 1) goto code_r0x00010025e499;
  lVar2 = func_0x0001003b49f0(alStack_38[0]);
  if (lVar2 != 0) {
    puVar3 = (undefined1 *)func_0x0001015f0dd8(lVar2,0x2e);
    if (puVar3 == (undefined1 *)0x0) {
      lVar4 = alStackX_18[0];
code_r0x00010025e461:
      bVar1 = false;
    }
    else {
      lVar4 = find_extlang(puVar3 + 1,0);
      bVar6 = true;
      if (lVar4 != 0) goto code_r0x00010025e461;
      bVar1 = true;
    }
    if ((bVar6) && (lVar4 != 0)) {
      *(int *)(lVar4 + 0xc) = *(int *)(lVar4 + 0xc) + -1;
    }
    if (bVar1) {
      *puVar3 = 0;
    }
    qstrlwr(lVar2);
  }
  qstrncpy(param_1,lVar2,param_2);
  uVar5 = func_0x0001015f0e20(param_1);
code_r0x00010025e499:
  if (alStack_38[0] != 0) {
    alStack_38[1] = 0;
    func_0x0001003afc60();
  }
  return uVar5;
}

