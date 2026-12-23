// requested: set_import_ordinal
// resolved: set_import_ordinal @ 100302c40


void set_import_ordinal(undefined8 param_1,longlong param_2,longlong param_3)

{
  longlong lVar1;
  char cVar2;
  longlong lVar3;
  longlong lVar4;
  longlong lVar5;
  longlong *plVar6;
  longlong *plVar7;
  longlong lStackX_8;
  undefined8 uStackX_10;
  longlong lStackX_18;
  undefined4 uVar8;
  undefined8 in_stack_ffffffffffffffa8;
  longlong *plStack_48;
  longlong lStack_40;
  ulonglong uStack_38;
  
  lVar1 = lRam0000000101fddb40;
  uVar8 = (undefined4)((ulonglong)in_stack_ffffffffffffffa8 >> 0x20);
  lStackX_8 = param_2;
  uStackX_10 = param_1;
  FUN_1002fcdb0(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x740,&lStackX_8);
  lVar3 = FUN_10006ac40(*(undefined8 *)(lVar1 + 0x668),param_2);
  if (param_3 == -1) {
    plStack_48 = (longlong *)0x0;
    lStack_40 = 0;
    uStack_38 = 0;
    for (lVar4 = func_0x000100363970(&uStackX_10,lVar1,0x41); lVar4 != -1;
        lVar4 = func_0x000100363990(&uStackX_10,lVar1,lVar4,0x41)) {
      lVar5 = func_0x000100363820(&uStackX_10,lVar1,lVar4,0x41);
      if (lVar3 == lVar5) {
        if (uStack_38 < lStack_40 + 1U) {
          plStack_48 = (longlong *)qvector_reserve(&plStack_48,plStack_48,lStack_40 + 1U,8);
        }
        plStack_48[lStack_40] = lVar4;
        lStack_40 = lStack_40 + 1;
      }
    }
    plVar6 = plStack_48 + lStack_40;
    for (plVar7 = plStack_48; plVar7 != plVar6; plVar7 = plVar7 + 1) {
      func_0x000100363930(&uStackX_10,lVar1,*plVar7,0x41);
    }
    func_0x000100363930(&uStackX_10,lVar1,lVar3,0x4f);
    for (lVar3 = func_0x000100363970(&uStackX_10,lVar1,0x4f); lVar3 != -1;
        lVar3 = func_0x000100363990(&uStackX_10,lVar1,lVar3,0x4f)) {
      lVar4 = func_0x000100363820(&uStackX_10,lVar1,lVar3,0x4f);
      for (plVar6 = plStack_48; plVar6 != plStack_48 + lStack_40; plVar6 = plVar6 + 1) {
        if (lVar4 == *plVar6) {
          func_0x000100363930(&uStackX_10,lVar1,lVar3,0x4f);
          lStackX_8 = lVar3;
          func_0x0001003639d0(&uStackX_10,lVar1,lVar4,&lStackX_8,8,0x41);
          goto code_r0x00010030229c;
        }
      }
    }
code_r0x00010030229c:
    if (plStack_48 != (longlong *)0x0) {
      lStack_40 = 0;
      func_0x0001003afc60();
    }
  }
  else {
    cVar2 = func_0x000100363b10(&uStackX_10,lVar1,&lStackX_18,param_3,CONCAT44(uVar8,0x41));
    if (cVar2 == '\0') {
      lStackX_8 = lVar3;
      func_0x0001003639d0(&uStackX_10,lVar1,param_3,&lStackX_8,8,0x41);
    }
    else if (lVar3 != lStackX_18) {
      lStackX_8 = param_3;
      func_0x0001003639d0(&uStackX_10,lVar1,lVar3,&lStackX_8,8,0x4f);
    }
  }
  return;
}

