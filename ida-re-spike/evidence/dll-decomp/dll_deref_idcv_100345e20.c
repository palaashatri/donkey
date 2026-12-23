// requested: deref_idcv
// resolved: deref_idcv @ 100345e20


char * deref_idcv(char *param_1,ulonglong param_2)

{
  uint uVar1;
  int *piVar2;
  int iVar3;
  undefined8 uVar4;
  undefined8 *puVar5;
  char *pcVar6;
  char *pcVar7;
  undefined8 *puStack_28;
  longlong lStack_20;
  ulonglong uStack_18;
  
                    /* 0x345e20  323  deref_idcv */
  if (param_1 == (char *)0x0) {
    func_0x0001003b4090(0x61b);
    param_1 = (char *)0x0;
  }
  else if (*param_1 == '\n') {
    puStack_28 = (undefined8 *)0x0;
    lStack_20 = 0;
    uStack_18 = 0;
    uVar4 = FUN_10034a670();
    pcVar6 = param_1;
    while( true ) {
      pcVar7 = (char *)0x0;
      uVar1 = *(uint *)(pcVar6 + 0x10);
      if ((int)uVar1 < 0) {
        pcVar7 = (char *)FUN_100341830(uVar4,~uVar1);
      }
      else {
        piVar2 = *(int **)(pcVar6 + 8);
        if (((piVar2 != (int *)0x0) && (*piVar2 == 0x11434449)) &&
           ((ulonglong)(longlong)(int)uVar1 < *(ulonglong *)(piVar2 + 8))) {
          pcVar7 = (char *)((longlong)(int)uVar1 * 0x20 + *(longlong *)(piVar2 + 6));
        }
      }
      if (pcVar7 == (char *)0x0) break;
      if ((*pcVar7 != '\n') || ((param_2 & 1) != 0)) {
        if ((param_2 & 2) == 0) goto code_r0x000100345f7b;
        *param_1 = '\x02';
        iVar3 = copy_idcv(param_1,pcVar7);
        if (iVar3 != 0) goto code_r0x000100345f78;
        pcVar7 = param_1;
        goto code_r0x000100345f7b;
      }
      for (puVar5 = puStack_28; puVar5 != puStack_28 + lStack_20; puVar5 = puVar5 + 1) {
        if (pcVar7 == (char *)*puVar5) goto code_r0x000100345f6e;
      }
      if (puVar5 != puStack_28 + lStack_20) break;
      if (uStack_18 < lStack_20 + 1U) {
        puStack_28 = (undefined8 *)qvector_reserve(&puStack_28,puStack_28,lStack_20 + 1U,8);
      }
      puStack_28[lStack_20] = pcVar7;
      lStack_20 = lStack_20 + 1;
      pcVar6 = pcVar7;
    }
code_r0x000100345f6e:
    func_0x0001003b4090(0x61b);
code_r0x000100345f78:
    pcVar7 = (char *)0x0;
code_r0x000100345f7b:
    param_1 = pcVar7;
    if (puStack_28 != (undefined8 *)0x0) {
      lStack_20 = 0;
      func_0x0001003afc60();
    }
  }
  return param_1;
}

