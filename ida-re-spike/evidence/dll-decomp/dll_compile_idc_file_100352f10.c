// requested: compile_idc_file
// resolved: compile_idc_file @ 100352f10


undefined1 compile_idc_file(undefined8 param_1,undefined8 param_2,ulonglong param_3)

{
  undefined8 uVar1;
  undefined1 uVar2;
  int iVar3;
  undefined8 uVar4;
  longlong lVar5;
  undefined **ppuVar6;
  undefined *puStack_38;
  undefined8 uStack_30;
  
                    /* 0x352f10  198  compile_idc_file */
  uVar1 = uRam0000000101fe5a88;
  qmutex_lock(uRam0000000101fe5a88);
  uVar4 = (*pcRam0000000101f6cd80)();
  FUN_10035b670(uVar4,0,0);
  uVar2 = 0;
  lVar5 = FUN_10034a670();
  iVar3 = lex_init_file(*(undefined8 *)(lVar5 + 0x20),param_1);
  if (iVar3 == 0) {
    puStack_38 = &UNK_1019bfc68;
    uStack_30 = 0xffffffffffffffff;
    ppuVar6 = &puStack_38;
    if ((param_3 & 2) == 0) {
      ppuVar6 = (undefined **)0x0;
    }
    uVar2 = FUN_100350ca0(lVar5,ppuVar6,param_2,
                          CONCAT31((uint3)(param_3 >> 8) >> 2,~(byte)((uint)param_3 >> 2)) &
                          0xffffff01);
  }
  else {
    FUN_100351b90(*(undefined8 *)(lVar5 + 0x20),0xffffffff,0,param_2);
  }
  func_0x00010035cbf0(*(undefined8 *)(lVar5 + 0x20),(byte)param_3 & 1);
  qmutex_unlock(uVar1);
  return uVar2;
}

