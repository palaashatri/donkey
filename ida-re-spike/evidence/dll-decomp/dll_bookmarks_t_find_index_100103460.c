// requested: bookmarks_t_find_index
// resolved: bookmarks_t_find_index @ 100103460


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

uint bookmarks_t_find_index(longlong param_1,undefined8 param_2)

{
  longlong *plVar1;
  longlong lVar2;
  char cVar3;
  uint uVar4;
  uint uVar5;
  int iVar6;
  longlong lVar7;
  longlong lVar8;
  uint uVar9;
  int iVar10;
  uint auStackX_18 [2];
  undefined8 uStackX_20;
  longlong lStack_a8;
  undefined8 uStack_a0;
  undefined8 uStack_98;
  undefined8 uStack_90;
  undefined8 uStack_88;
  byte bStack_7c;
  undefined8 uStack_78;
  undefined8 uStack_70;
  undefined8 uStack_68;
  undefined8 uStack_60;
  undefined4 uStack_58;
  longlong lStack_50;
  
                    /* 0x103460  101  bookmarks_t_find_index */
  FUN_1000fa460(&uStack_a0,uRam0000000101fddb40,param_1,param_2,0);
  uVar9 = 0xffffffff;
  if ((bStack_7c & 1) != 0) {
    plVar1 = *(longlong **)(param_1 + 0x28);
    iVar10 = 0;
    auStackX_18[0] = 0;
    uStackX_20 = uStack_88;
    uVar4 = func_0x000100363820(&uStackX_20,uStack_a0,1,0x41);
    if (auStackX_18[0] < uVar4) {
      do {
        uStack_78 = 0;
        uStack_70 = 0;
        uStack_68 = 0;
        uStack_60 = 0xffffffffffffffff;
        uStack_58 = 0;
        lStack_50 = 0;
        if (auStackX_18[0] == 0xffffffff) {
          auStackX_18[0] = 0;
          cVar3 = (*_callui)(0xbb,auStackX_18,&uStack_78,uStack_90);
          if (cVar3 != '\0') goto code_r0x00010010353a;
code_r0x00010010362e:
          if (lStack_50 != 0) {
            func_0x0001003afc60();
          }
        }
        else {
code_r0x00010010353a:
          uVar4 = auStackX_18[0];
          uStackX_20 = uStack_88;
          uVar5 = func_0x000100363820(&uStackX_20,uStack_a0,1,0x41);
          if ((uVar5 <= uVar4) ||
             (cVar3 = FUN_1000fe1b0(uStack_a0,&uStack_78,uStack_88,uVar4), lVar2 = lStack_50,
             cVar3 == '\0')) goto code_r0x00010010362e;
          iVar6 = (**(code **)(*plVar1 + 0xa0))(plVar1,lStack_50,param_2);
          if (iVar6 == 0) {
            if (iVar10 == 0) {
              iVar6 = (**(code **)(*plVar1 + 0x70))(plVar1);
              FUN_1000fa390(&lStack_a8);
              lVar7 = *(longlong *)(lStack_a8 + 0x18);
              lVar8 = *(longlong *)(lStack_a8 + 0x20) * 0x20 + lVar7;
              for (; lVar7 != lVar8; lVar7 = lVar7 + 0x20) {
                if (*(int *)(lVar7 + 0x10) == iVar6) {
                  iVar10 = *(int *)(lVar7 + 0x18);
                  break;
                }
              }
              qmutex_unlock(*(undefined8 *)(lStack_a8 + 0x48));
            }
            if ((iVar10 < 0x398) ||
               (cVar3 = (**(code **)(*plVar1 + 0xa8))(plVar1,lVar2,param_2), cVar3 != '\0')) {
              uVar9 = auStackX_18[0];
              if (lStack_50 != 0) {
                func_0x0001003afc60();
              }
              break;
            }
            if (lStack_50 != 0) {
              func_0x0001003afc60();
            }
          }
          else if (lStack_50 != 0) {
            func_0x0001003afc60();
          }
        }
        auStackX_18[0] = auStackX_18[0] + 1;
        uStackX_20 = uStack_88;
        uVar4 = func_0x000100363820(&uStackX_20,uStack_a0,1,0x41);
      } while (auStackX_18[0] < uVar4);
    }
  }
  func_0x0001003afc60(uStack_98);
  return uVar9;
}

