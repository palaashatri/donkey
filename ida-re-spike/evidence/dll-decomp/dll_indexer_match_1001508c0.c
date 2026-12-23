// requested: indexer_match
// resolved: indexer_match @ 1001508c0


void indexer_match(undefined8 param_1,undefined8 param_2,undefined8 *param_3,longlong param_4)

{
  longlong *plVar1;
  longlong lVar2;
  undefined8 uStackX_10;
  undefined *puStack_18;
  longlong lStack_10;
  
                    /* 0x1508c0  942  indexer_match */
  plVar1 = *(longlong **)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x738);
  if (*(char *)(*(longlong *)(*plVar1 + 0x668) + 0x201) != '\0') {
    uStackX_10 = param_2;
    func_0x000100139e50(plVar1 + 5,&puStack_18,&uStackX_10);
    if (puStack_18 != (undefined *)plVar1[6]) {
      FUN_10015c7e0(*(undefined8 *)(puStack_18 + 0x18),param_1,param_3,param_4);
    }
    lVar2 = param_3[1];
    lStack_10 = lVar2 + -1;
    if (lVar2 == 0) {
      lStack_10 = 0;
    }
    puStack_18 = &UNK_10198c24b;
    if (lVar2 != 0) {
      puStack_18 = (undefined *)*param_3;
    }
    FUN_10015ef60(param_1,&puStack_18,(longlong)*(int *)(param_4 + 8));
  }
  return;
}

