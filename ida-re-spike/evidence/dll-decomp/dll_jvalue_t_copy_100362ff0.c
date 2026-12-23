// requested: jvalue_t_copy
// resolved: jvalue_t_copy @ 100362ff0


void jvalue_t_copy(int *param_1,int *param_2)

{
  code *pcVar1;
  undefined1 uVar2;
  undefined8 uVar3;
  undefined8 *puVar4;
  undefined8 *puVar5;
  longlong *plVar6;
  longlong *plVar7;
  longlong lVar8;
  undefined4 *puVar9;
  longlong lVar10;
  longlong lVar11;
  undefined8 *puVar12;
  longlong lVar13;
  
                    /* 0x362ff0  1043  jvalue_t_copy */
  jvalue_t_clear();
  switch(*param_2) {
  case 1:
    uVar3 = FUN_10005ee10(param_2);
    if (*param_1 != 0) {
      jvalue_t_clear(param_1);
    }
    *param_1 = 1;
    *(undefined8 *)(param_1 + 2) = uVar3;
    break;
  case 2:
    lVar10 = FUN_1015ef998(0x18);
    if (lVar10 == 0) {
      uVar3 = 0;
    }
    else {
      if (*param_2 != 2) {
        if (under_debugger == '\0') {
          interr(0x657);
          pcVar1 = (code *)swi(3);
          (*pcVar1)();
          return;
        }
        pcVar1 = (code *)swi(3);
        (*pcVar1)();
        return;
      }
      uVar3 = FUN_10002dfd0(lVar10,*(undefined8 *)(param_2 + 2));
    }
    if (*param_1 != 0) {
      jvalue_t_clear(param_1);
    }
    *param_1 = 2;
    *(undefined8 *)(param_1 + 2) = uVar3;
    break;
  case 3:
    plVar6 = (longlong *)FUN_10005ee40(param_2);
    puVar4 = (undefined8 *)qalloc_or_throw(0x18);
    if (puVar4 == (undefined8 *)0x0) {
      puVar4 = (undefined8 *)0x0;
    }
    else {
      *puVar4 = 0;
      puVar4[1] = 0;
      *puVar4 = 0;
      puVar4[1] = 0;
      puVar4[2] = 0;
    }
    lVar10 = plVar6[1];
    if (lVar10 != 0) {
      lVar13 = 0;
      do {
        puVar12 = (undefined8 *)(*plVar6 + lVar13);
        puVar5 = (undefined8 *)FUN_10005f130(puVar4);
        if (puVar5 != puVar12) {
          lVar11 = puVar12[1] + -1;
          if (puVar12[1] == 0) {
            lVar11 = 0;
          }
          if (lVar11 == 0) {
            puVar5[1] = 0;
          }
          else {
            FUN_10002b4d0(puVar5,*puVar12);
          }
        }
        jvalue_t_copy(puVar5 + 3,puVar12 + 3);
        lVar13 = lVar13 + 0x28;
        lVar10 = lVar10 + -1;
      } while (lVar10 != 0);
    }
    if (*param_1 != 0) {
      jvalue_t_clear(param_1);
    }
    *param_1 = 3;
    *(undefined8 **)(param_1 + 2) = puVar4;
    break;
  case 4:
    plVar6 = (longlong *)FUN_100361f60(param_2);
    plVar7 = (longlong *)FUN_1015ef998(0x18);
    if (plVar7 == (longlong *)0x0) {
      plVar7 = (longlong *)0x0;
    }
    else {
      *plVar7 = 0;
      plVar7[1] = 0;
      *plVar7 = 0;
      plVar7[1] = 0;
      plVar7[2] = 0;
    }
    lVar10 = plVar6[1];
    if (lVar10 != 0) {
      lVar13 = 0;
      do {
        lVar11 = *plVar6;
        if ((ulonglong)plVar7[2] < plVar7[1] + 1U) {
          lVar8 = qvector_reserve(plVar7,*plVar7,plVar7[1] + 1U,0x10);
          *plVar7 = lVar8;
        }
        puVar9 = (undefined4 *)(plVar7[1] * 0x10 + *plVar7);
        *puVar9 = 0;
        *(undefined8 *)(puVar9 + 2) = 0;
        plVar7[1] = plVar7[1] + 1;
        jvalue_t_copy(puVar9,lVar11 + lVar13);
        lVar13 = lVar13 + 0x10;
        lVar10 = lVar10 + -1;
      } while (lVar10 != 0);
    }
    if (*param_1 != 0) {
      jvalue_t_clear(param_1);
    }
    *param_1 = 4;
    *(longlong **)(param_1 + 2) = plVar7;
    break;
  case 5:
    uVar2 = FUN_10005fdf0(param_2);
    if (*param_1 != 0) {
      jvalue_t_clear(param_1);
    }
    *param_1 = 5;
    *(undefined1 *)(param_1 + 2) = uVar2;
    break;
  case 6:
    if (*param_1 != 0) {
      jvalue_t_clear(param_1);
    }
    *param_1 = 6;
    break;
  case 7:
    uVar3 = FUN_100362e30(param_2);
    if (*param_1 != 0) {
      jvalue_t_clear(param_1);
    }
    *param_1 = 7;
    *(undefined8 *)(param_1 + 2) = uVar3;
  }
  return;
}

