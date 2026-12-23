// requested: prev_idcv_attr
// resolved: prev_idcv_attr @ 100347490


undefined * prev_idcv_attr(char *param_1,longlong param_2)

{
  longlong lVar1;
  char cVar2;
  int iVar3;
  longlong lVar4;
  undefined *puVar5;
  undefined *puVar6;
  longlong *plVar7;
  undefined *puVar8;
  undefined *puVar9;
  longlong *plVar10;
  longlong *plVar11;
  undefined *puStack_48;
  longlong lStack_40;
  undefined8 uStack_38;
  
                    /* 0x347490  1303  prev_idcv_attr */
  if ((param_1 != (char *)0x0) && (*param_1 == '\x05')) {
    plVar10 = *(longlong **)(param_1 + 8);
    puStack_48 = (undefined *)0x0;
    lStack_40 = 0;
    uStack_38 = 0;
    if (param_2 != 0) {
      lVar4 = func_0x0001015f0e20(param_2);
      lVar1 = lVar4 + 1;
      puVar5 = (undefined *)0x0;
      if (lVar1 != 0) {
        puVar5 = (undefined *)qvector_reserve(&puStack_48,0,lVar1,1);
        puStack_48 = puVar5;
      }
      lStack_40 = lVar1;
      func_0x0001015f0dc6(puVar5,param_2,lVar4);
      puStack_48[lVar4] = 0;
    }
    lVar1 = lStack_40;
    puVar8 = puStack_48;
    plVar11 = (longlong *)*plVar10;
    plVar7 = (longlong *)plVar11[1];
    puVar5 = &UNK_10198c24b;
    if (*(char *)((longlong)plVar7 + 0x19) == '\0') {
      do {
        puVar9 = &UNK_10198c24b;
        if (lVar1 != 0) {
          puVar9 = puVar8;
        }
        puVar6 = &UNK_10198c24b;
        if (plVar7[5] != 0) {
          puVar6 = (undefined *)plVar7[4];
        }
        iVar3 = func_0x0001015f0e32(puVar6,puVar9);
        if (iVar3 < 0) {
          plVar7 = plVar7 + 2;
        }
        else {
          plVar11 = plVar7;
        }
        plVar7 = (longlong *)*plVar7;
      } while (*(char *)((longlong)plVar7 + 0x19) == '\0');
    }
    if (puVar8 != (undefined *)0x0) {
      lStack_40 = 0;
      func_0x0001003afc60(puVar8);
      puStack_48 = (undefined *)0x0;
      uStack_38 = 0;
    }
    if (plVar11 != *(longlong **)*plVar10) {
      if (*(char *)((longlong)plVar11 + 0x19) == '\0') {
        plVar10 = (longlong *)*plVar11;
        if (*(char *)((longlong)plVar10 + 0x19) == '\0') {
          cVar2 = *(char *)(plVar10[2] + 0x19);
          plVar11 = (longlong *)plVar10[2];
          while (cVar2 == '\0') {
            cVar2 = *(char *)(plVar11[2] + 0x19);
            plVar10 = plVar11;
            plVar11 = (longlong *)plVar11[2];
          }
        }
        else {
          cVar2 = *(char *)(plVar11[1] + 0x19);
          plVar7 = (longlong *)plVar11[1];
          while ((plVar10 = plVar7, cVar2 == '\0' && (plVar11 == (longlong *)*plVar10))) {
            cVar2 = *(char *)(plVar10[1] + 0x19);
            plVar7 = (longlong *)plVar10[1];
            plVar11 = plVar10;
          }
          if (*(char *)((longlong)plVar11 + 0x19) != '\0') {
            plVar10 = plVar11;
          }
        }
      }
      else {
        plVar10 = (longlong *)plVar11[2];
      }
      lVar1 = plVar10[5];
      puVar8 = &UNK_10198c24b;
      if (lVar1 != 0) {
        puVar8 = (undefined *)plVar10[4];
      }
      iVar3 = func_0x0001015f0e32(puVar8,param_2);
      if (iVar3 < 0) {
        if (lVar1 != 0) {
          puVar5 = (undefined *)plVar10[4];
        }
        return puVar5;
      }
    }
  }
  return (undefined *)0x0;
}

