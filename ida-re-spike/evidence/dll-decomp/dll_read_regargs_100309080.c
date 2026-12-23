// requested: read_regargs
// resolved: read_regargs @ 100309080


void read_regargs(undefined8 *param_1)

{
  uint uVar1;
  code *pcVar2;
  undefined4 uVar3;
  longlong lVar4;
  undefined8 uVar5;
  undefined8 *puVar6;
  ulonglong uVar7;
  undefined8 uStackX_8;
  longlong lStack_38;
  longlong lStack_30;
  longlong lStack_28;
  longlong lStack_20;
  undefined8 uStack_18;
  
                    /* 0x309080  1497  read_regargs */
  if ((param_1 != (undefined8 *)0x0) &&
     (puVar6 = *(undefined8 **)(lRam0000000101fddb40 + 0x668),
     (*(uint *)(param_1 + 2) >> 0xf & 1) == 0)) {
    uVar1 = *(uint *)(param_1 + 0xe);
    uVar7 = (ulonglong)uVar1;
    if ((uVar1 != 0) && (param_1[0xf] == 0)) {
      lStack_28 = 0;
      lStack_20 = 0;
      uStack_18 = 0;
      uStackX_8 = FUN_10006ac40(puVar6,*param_1);
      lVar4 = FUN_1003638b0(&uStackX_8,*puVar6,&lStack_28,1,0x6000,0x53);
      if (lVar4 < 1) {
        *(undefined4 *)(param_1 + 0xe) = 0;
        FUN_10004bc80(&UNK_1019bc358,*param_1);
        FUN_1002220a0(puVar6,param_1,0);
      }
      else {
        lStack_38 = lStack_28;
        lStack_30 = lStack_28 + lStack_20;
        lVar4 = qcalloc((longlong)(int)uVar1,0x18);
        if (lVar4 == 0) {
          FUN_1000743d0(&UNK_1019bc380);
          pcVar2 = (code *)swi(3);
          (*pcVar2)();
          return;
        }
        param_1[0xf] = lVar4;
        if (0 < (int)uVar1) {
          puVar6 = (undefined8 *)(lVar4 + 0x10);
          do {
            uVar3 = unpack_dd(&lStack_38,lStack_30);
            *(undefined4 *)(puVar6 + -2) = uVar3;
            uVar5 = unpack_ds(&lStack_38,lStack_30,1);
            puVar6[-1] = uVar5;
            uVar5 = unpack_ds(&lStack_38,lStack_30,1);
            *puVar6 = uVar5;
            puVar6 = puVar6 + 3;
            uVar7 = uVar7 - 1;
          } while (uVar7 != 0);
        }
      }
      if (lStack_28 != 0) {
        lStack_20 = 0;
        qfree();
      }
    }
  }
  return;
}

