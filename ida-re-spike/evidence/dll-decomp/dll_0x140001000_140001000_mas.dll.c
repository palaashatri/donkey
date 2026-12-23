// requested: 0x140001000
// resolved: FUN_140001000 @ 140001000


undefined8 FUN_140001000(undefined8 param_1,undefined8 param_2,undefined8 param_3)

{
  longlong lVar1;
  short asStack_18 [8];
  
  asStack_18[0] = 0;
  lVar1 = func_0x0001400017b6(param_3,asStack_18,2);
  if ((lVar1 == 2) && (asStack_18[0] == 0x1489)) {
    FUN_1400011e0(param_1,&UNK_140003550,0x20);
    return 1;
  }
  return 0;
}

