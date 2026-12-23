// requested: 0x10008a540
// resolved: FUN_10008a540 @ 10008a540


longlong FUN_10008a540(undefined8 *param_1,longlong param_2)

{
  char cVar1;
  longlong lVar2;
  longlong lVar3;
  longlong lStackX_8;
  
  cVar1 = FUN_1001da070(*param_1,0x23);
  if (cVar1 != '\n') {
    return 0;
  }
  if ((param_2 != -1) && (lVar2 = netnode_altval(param_1[0xf4],param_2,0x141), lVar2 != 0)) {
    return lVar2;
  }
  lVar2 = param_1[0xf5] + 1;
  param_1[0xf5] = lVar2;
  cVar1 = must_journal();
  if (cVar1 != '\0') {
    func_0x00010010e9f0(0x8c,0,0);
  }
  lVar3 = FUN_10006ac40(param_1,param_2);
  lStackX_8 = lVar2;
  netnode_supset(param_1[0xf4],lVar3,&lStackX_8,8,0x41);
  lStackX_8 = lVar3 + 1;
  netnode_supset(param_1[0xf3],lVar2,&lStackX_8,8,0x41);
  return lVar2;
}

