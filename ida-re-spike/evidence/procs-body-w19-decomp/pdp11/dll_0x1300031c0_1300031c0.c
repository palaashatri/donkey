// requested: 0x1300031c0
// resolved: FUN_1300031c0 @ 1300031c0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

longlong FUN_1300031c0(longlong param_1,longlong param_2,longlong *param_3)

{
  longlong *plVar1;
  byte bVar2;
  undefined2 uVar3;
  undefined4 uVar4;
  int iVar5;
  undefined8 uVar6;
  longlong lVar7;
  longlong unaff_GS_OFFSET;
  
  if (param_2 < 0xbb9) {
    if (param_2 == 3000) {
      if ((longlong *)*param_3 == (longlong *)0x0) {
        return 1;
      }
      plVar1 = (longlong *)param_3[1];
      if (plVar1 == (longlong *)0x0) {
        return 1;
      }
      *(longlong *)*param_3 = param_1 + 0x80;
      *plVar1 = param_1 + 0x78;
    }
    else {
      switch(param_2) {
      case 0:
      case 0x5f:
        func_0x000130003bd5(param_1 + 0x78,&UNK_130006380,0,1);
        return 1;
      case 1:
        func_0x000130003bff(uRam0000000130008140);
        return 1;
      case 2:
        return 1;
      case 5:
      case 0x56:
        uVar3 = func_0x000130003ad9(*(undefined8 *)(param_1 + 0x78),0xffffffffffffffff,0x41);
        *(undefined2 *)(param_1 + 0x88) = uVar3;
        uVar3 = func_0x000130003ad9(*(undefined8 *)(param_1 + 0x78),0xfffffffffffffffe,0x41);
        *(undefined2 *)(param_1 + 0x84) = uVar3;
        uVar3 = func_0x000130003ad9(*(undefined8 *)(param_1 + 0x78),0xfffffffffffffffd,0x41);
        *(undefined2 *)(param_1 + 0x86) = uVar3;
        uVar4 = func_0x000130003ad9(*(undefined8 *)(param_1 + 0x78),0xfffffffffffffffb,0x41);
        *(undefined4 *)(param_1 + 0x80) = uVar4;
        return 1;
      case 10:
        iVar5 = FUN_130001010(param_1,*param_3);
        return (longlong)iVar5;
      case 0xb:
        iVar5 = FUN_1300019c0(param_1,*param_3);
        lVar7 = -1;
        if (iVar5 != 0) {
          lVar7 = 1;
        }
        return lVar7;
      case 0xc:
        func_0x000130002d90(*param_3);
        return 1;
      case 0xd:
        FUN_130002c80(param_1,*param_3);
        return 1;
      case 0xe:
        FUN_130002db0(param_1,*param_3,param_3[1]);
        return 1;
      case 0x11:
        FUN_1300022a0(*param_3);
        return 1;
      case 0x12:
        func_0x0001300023e0(*param_3);
        return 1;
      case 0x13:
        bVar2 = func_0x0001300027f0(*param_3,param_3[1]);
        return (ulonglong)bVar2 * 2 + -1;
      case 0x14:
        FUN_130002830(param_1,*param_3,(char)param_3[1]);
        return 1;
      case 0x19:
        lVar7 = *param_3;
        uVar6 = func_0x000130003b69(0xe);
        uVar6 = func_0x000130003bdb(uVar6);
        *(undefined8 *)
         (lVar7 + 0x38 + (longlong)(0xf - *(int *)(*(longlong *)(param_1 + 0x10) + 0x44)) * 8) =
             uVar6;
        return 1;
      case 0x4b:
        iVar5 = FUN_130003640(*param_3,param_3[1],(short)param_3[2]);
        return (longlong)iVar5;
      case 0x5e:
        FUN_130003930(*param_3);
        return 1;
      case 0x60:
        if ((*(int *)(*(longlong *)
                       (*(longlong *)(unaff_GS_OFFSET + 0x58) + (ulonglong)__tls_index * 8) + 4) <
             iRam00000001300081c8) && (FUN_130003e00(0x1300081c8), iRam00000001300081c8 == -1)) {
          uRam0000000130008150 = *(undefined8 *)(param_1 + 0x78);
          uRam0000000130008160 = 0xffffffffffffffff;
          uRam0000000130008158 = 0x241;
          uRam0000000130008168 = *(undefined8 *)(param_1 + 0x78);
          uRam0000000130008170 = 0x241;
          uRam0000000130008178 = 0xfffffffffffffffe;
          uRam0000000130008180 = *(undefined8 *)(param_1 + 0x78);
          uRam0000000130008188 = 0x241;
          uRam0000000130008190 = 0xfffffffffffffffd;
          uRam0000000130008198 = *(undefined8 *)(param_1 + 0x78);
          uRam00000001300081a0 = 0x241;
          uRam00000001300081a8 = 0xfffffffffffffffc;
          uRam00000001300081b0 = *(undefined8 *)(param_1 + 0x78);
          uRam00000001300081b8 = 0x2241;
          uRam00000001300081c0 = 0xfffffffffffffffb;
          FUN_130003d94(0x1300081c8);
        }
        iVar5 = func_0x000130003c05(param_3,0x130008150,5);
        return (longlong)iVar5;
      }
    }
  }
  return 0;
}

