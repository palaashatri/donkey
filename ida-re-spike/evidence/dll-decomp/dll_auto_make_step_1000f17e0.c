// requested: auto_make_step
// resolved: auto_make_step @ 1000f17e0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined8 auto_make_step(longlong param_1,longlong param_2)

{
  undefined1 uVar1;
  undefined4 uVar2;
  longlong lVar3;
  longlong *plVar4;
  char cVar5;
  int iVar6;
  uint uVar7;
  longlong lVar8;
  ulonglong uVar9;
  undefined8 uStackX_8;
  undefined1 auStack_48 [8];
  longlong lStack_40;
  longlong lStack_38;
  ulonglong uStack_30;
  
                    /* 0xf17e0  74  auto_make_step */
  plVar4 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  lVar3 = *(longlong *)(*plVar4 + 0x5e0);
  if (*(int *)(lVar3 + 0x74) != 0x3fff) {
    uStackX_8 = uStackX_8 & 0xffffffff00000000;
    do {
      lVar8 = FUN_1000ee960(lVar3,param_1,param_2,&uStackX_8,3);
      if (lVar8 != -1) {
        uVar2 = *(undefined4 *)(&UNK_1019972e0 + (longlong)(int)uStackX_8 * 4);
        cVar5 = FUN_1001da1c0(*plVar4,0x2c,4);
        if ((cVar5 != '\0') && (cVar5 = func_0x00010009ef90(), cVar5 != '\0')) {
          lVar3 = *(longlong *)(lRam0000000101fddb40 + 0x5e0);
          *(undefined4 *)(lVar3 + 8) = uVar2;
          *(longlong *)(lVar3 + 0x10) = lVar8;
        }
        *(undefined4 *)(*(longlong *)(*plVar4 + 0x5e0) + 0x18) = 3;
        FUN_1000efc20(plVar4,lVar8,uVar2);
        return 1;
      }
      iVar6 = (int)uStackX_8 + 1;
      uStackX_8 = CONCAT44(uStackX_8._4_4_,iVar6);
    } while (iVar6 < 0xe);
    if (param_1 != 0) {
      return 0;
    }
    if (param_2 != -1) {
      return 0;
    }
    uStackX_8 = CONCAT44(uStackX_8._4_4_,*(undefined4 *)(lVar3 + 0x74)) | 0x3fff;
    FUN_1000eae10(lVar3 + 0x74,&uStackX_8,0x74);
    *(undefined4 *)(lVar3 + 0x58) = 2;
  }
  if ((*(char *)(lVar3 + 0x78) == '\0') && (*(char *)(lVar3 + 0x5d) != '\0')) {
    uVar7 = FUN_1001da070(*plVar4,10);
    if (((uVar7 >> 10 & 1) != 0) && (uVar9 = FUN_1001da070(*plVar4,0x39), (uVar9 & 0xf) != 0)) {
      uStackX_8 = 0xffffffffffffffff;
      cVar5 = netnode_check(&uStackX_8,&UNK_1019975c0,0,1);
      if (cVar5 != '\0') {
        FUN_1002fc730(*plVar4);
        return 1;
      }
    }
    netnode_check(auStack_48,&UNK_1019975b0,0,0);
    cVar5 = netnode_exist(auStack_48);
    if (cVar5 == '\0') {
      cVar5 = FUN_1001da1c0(*plVar4,0x2d,0x10);
      if ((cVar5 == '\0') && (uVar9 = func_0x000100131b40(), (uVar9 & 3) == 0)) {
        lVar8 = plVar4[2];
        cVar5 = netnode_inited();
        if ((cVar5 != '\0') &&
           (((*(uint *)(lVar8 + 0xc) >> 5 & 1) != 0 &&
            (iVar6 = reg_int_op(&UNK_1019975d8,0,0,0), iVar6 != 0)))) {
          uStackX_8 = 0xffffffffffffffff;
          cVar5 = netnode_check(&uStackX_8,&UNK_1019975e8,0,1);
          if ((cVar5 != '\0') && (cVar5 = FUN_10037a0b0(), cVar5 != '\0')) {
            return 1;
          }
        }
      }
      FUN_10006c370(3);
      if (*(int *)(lVar3 + 0x74) != 0x3fff) {
        return 1;
      }
      cVar5 = netnode_check(auStack_48,&UNK_1019975b0,0,1);
      if (cVar5 == '\0') {
        FUN_10004c210(&UNK_101997540);
      }
      FUN_10004bc80(&UNK_101997600);
      if (batch == '\0') {
        (*_callui)(0x15,0);
      }
      FUN_10006c370(4);
    }
    cVar5 = must_journal();
    if (cVar5 != '\0') {
      lStack_40 = 0;
      lStack_38 = 0;
      uStack_30 = 0;
      uVar1 = *(undefined1 *)(lVar3 + 0x78);
      lStack_40 = qvector_reserve(&lStack_40,0,1);
      *(undefined1 *)(lStack_40 + lStack_38) = uVar1;
      uVar9 = lStack_38 + 2;
      if (uStack_30 < uVar9) {
        lStack_38 = lStack_38 + 1;
        lStack_40 = qvector_reserve(&lStack_40,lStack_40,uVar9,1);
      }
      else {
        lStack_38 = lStack_38 + 1;
      }
      *(undefined1 *)(lStack_38 + lStack_40) = 1;
      lStack_38 = lStack_38 + 1;
      func_0x00010010e9f0(0x75,lStack_40);
      if (lStack_40 != 0) {
        lStack_38 = 0;
        func_0x0001003afc60();
      }
    }
    *(undefined1 *)(lVar3 + 0x78) = 1;
  }
  *(undefined4 *)(*(longlong *)(*plVar4 + 0x5e0) + 0x18) = 0;
  cVar5 = func_0x00010009ef90();
  if (cVar5 != '\0') {
    lVar3 = *(longlong *)(lRam0000000101fddb40 + 0x5e0);
    *(undefined4 *)(lVar3 + 8) = 0;
    *(undefined8 *)(lVar3 + 0x10) = 0xffffffffffffffff;
  }
  return 0;
}

