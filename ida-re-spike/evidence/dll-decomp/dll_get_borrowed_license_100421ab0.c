// requested: get_borrowed_license
// resolved: get_borrowed_license @ 100421ab0


undefined8
get_borrowed_license
          (undefined8 *param_1,longlong param_2,undefined8 *param_3,undefined8 param_4,
          undefined8 param_5)

{
  longlong lVar1;
  undefined8 uVar2;
  undefined8 uVar3;
  undefined4 uVar4;
  undefined4 uVar5;
  undefined4 uVar6;
  longlong lVar7;
  undefined8 uVar8;
  longlong lVar9;
  undefined8 uStack_28;
  longlong lStack_20;
  longlong lStack_18;
  undefined8 uStack_10;
  
                    /* 0x421ab0  537  get_borrowed_license */
  lStack_20 = 0;
  lStack_18 = 0;
  uStack_10 = 0;
  lVar7 = FUN_10041fcd0(&lStack_20,&uStack_28,param_4,param_5);
  if (lVar7 == 0) {
    uVar8 = 0;
  }
  else {
    if (param_1 != (undefined8 *)0x0) {
      uVar8 = *(undefined8 *)(lVar7 + 0x20);
      *param_1 = *(undefined8 *)(lVar7 + 0x18);
      param_1[1] = uVar8;
      uVar8 = *(undefined8 *)(lVar7 + 0x30);
      param_1[2] = *(undefined8 *)(lVar7 + 0x28);
      param_1[3] = uVar8;
      uVar8 = *(undefined8 *)(lVar7 + 0x40);
      param_1[4] = *(undefined8 *)(lVar7 + 0x38);
      param_1[5] = uVar8;
      uVar8 = *(undefined8 *)(lVar7 + 0x50);
      param_1[6] = *(undefined8 *)(lVar7 + 0x48);
      param_1[7] = uVar8;
      uVar8 = *(undefined8 *)(lVar7 + 0x60);
      param_1[8] = *(undefined8 *)(lVar7 + 0x58);
      param_1[9] = uVar8;
      uVar8 = *(undefined8 *)(lVar7 + 0x70);
      param_1[10] = *(undefined8 *)(lVar7 + 0x68);
      param_1[0xb] = uVar8;
      uVar8 = *(undefined8 *)(lVar7 + 0x80);
      param_1[0xc] = *(undefined8 *)(lVar7 + 0x78);
      param_1[0xd] = uVar8;
      uVar8 = *(undefined8 *)(lVar7 + 0x90);
      param_1[0xe] = *(undefined8 *)(lVar7 + 0x88);
      param_1[0xf] = uVar8;
      uVar8 = *(undefined8 *)(lVar7 + 0xa0);
      param_1[0x10] = *(undefined8 *)(lVar7 + 0x98);
      param_1[0x11] = uVar8;
      uVar8 = *(undefined8 *)(lVar7 + 0xb0);
      param_1[0x12] = *(undefined8 *)(lVar7 + 0xa8);
      param_1[0x13] = uVar8;
      uVar8 = *(undefined8 *)(lVar7 + 0xc0);
      param_1[0x14] = *(undefined8 *)(lVar7 + 0xb8);
      param_1[0x15] = uVar8;
      uVar8 = *(undefined8 *)(lVar7 + 0xd0);
      param_1[0x16] = *(undefined8 *)(lVar7 + 200);
      param_1[0x17] = uVar8;
      uVar8 = *(undefined8 *)(lVar7 + 0xe0);
      param_1[0x18] = *(undefined8 *)(lVar7 + 0xd8);
      param_1[0x19] = uVar8;
      uVar4 = *(undefined4 *)(lVar7 + 0xec);
      uVar5 = *(undefined4 *)(lVar7 + 0xf0);
      uVar6 = *(undefined4 *)(lVar7 + 0xf4);
      *(undefined4 *)(param_1 + 0x1a) = *(undefined4 *)(lVar7 + 0xe8);
      *(undefined4 *)((longlong)param_1 + 0xd4) = uVar4;
      *(undefined4 *)(param_1 + 0x1b) = uVar5;
      *(undefined4 *)((longlong)param_1 + 0xdc) = uVar6;
      *(undefined4 *)(param_1 + 0x1c) = *(undefined4 *)(lVar7 + 0xf8);
      *(undefined2 *)((longlong)param_1 + 0xe4) = *(undefined2 *)(lVar7 + 0xfc);
    }
    if (param_2 != 0) {
      FUN_10041e860(param_2,uStack_28);
    }
    if (param_3 != (undefined8 *)0x0) {
      uVar8 = *param_3;
      uVar2 = param_3[1];
      uVar3 = param_3[2];
      *param_3 = *(undefined8 *)(lVar7 + 0x100);
      param_3[1] = *(undefined8 *)(lVar7 + 0x108);
      param_3[2] = *(undefined8 *)(lVar7 + 0x110);
      *(undefined8 *)(lVar7 + 0x100) = uVar8;
      *(undefined8 *)(lVar7 + 0x108) = uVar2;
      *(undefined8 *)(lVar7 + 0x110) = uVar3;
    }
    uVar8 = 1;
  }
  if (lStack_20 != 0) {
    if (lStack_18 != 0) {
      lVar9 = 0;
      lVar7 = lStack_18;
      do {
        lVar1 = lVar9 + lStack_20;
        if (*(longlong *)(lVar1 + 0x100) != 0) {
          *(undefined8 *)(lVar1 + 0x108) = 0;
          func_0x0001003afc60();
          *(undefined8 *)(lVar1 + 0x100) = 0;
          *(undefined8 *)(lVar1 + 0x110) = 0;
        }
        FUN_10041e790(lVar1);
        lVar9 = lVar9 + 0x118;
        lVar7 = lVar7 + -1;
      } while (lVar7 != 0);
    }
    lStack_18 = 0;
    func_0x0001003afc60();
  }
  return uVar8;
}

