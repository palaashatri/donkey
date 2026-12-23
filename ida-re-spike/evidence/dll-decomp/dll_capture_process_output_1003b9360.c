// requested: capture_process_output
// resolved: capture_process_output @ 1003b9360


undefined8
capture_process_output
          (undefined8 param_1,undefined8 *param_2,longlong *param_3,int param_4,longlong param_5)

{
  undefined1 auVar1 [16];
  undefined1 auVar2 [16];
  int iVar3;
  int iVar4;
  int iVar5;
  ulonglong uVar6;
  undefined8 uVar7;
  longlong lVar8;
  undefined8 uVar9;
  longlong lVar10;
  int aiStackX_20 [2];
  int aiStack_c8 [2];
  longlong lStack_c0;
  ulonglong uStack_b8;
  int iStack_b0;
  undefined *puStack_a8;
  undefined8 uStack_a0;
  undefined8 uStack_98;
  undefined8 *puStack_90;
  undefined8 uStack_88;
  longlong lStack_80;
  undefined8 uStack_78;
  undefined8 uStack_70;
  undefined8 uStack_68;
  undefined8 uStack_60;
  undefined8 uStack_58;
  undefined8 uStack_50;
  undefined8 uStack_48;
  undefined4 uStack_40;
  undefined4 uStack_3c;
  undefined4 uStack_38;
  undefined4 uStack_34;
  undefined4 uStack_30;
  undefined4 uStack_2c;
  
  aiStack_c8[0] = param_4;
                    /* 0x3b9360  154  capture_process_output */
  uVar6 = qtime64();
  lStack_c0 = (uVar6 >> 0x20) * 1000000 + (uVar6 & 0xffffffff);
  iVar4 = 0;
  if (aiStack_c8[0] < 0) {
    uStack_b8 = 0;
  }
  else {
    uStack_b8 = aiStack_c8[0] * 1000 + lStack_c0;
  }
  iStack_b0 = aiStack_c8[0];
  if (aiStack_c8[0] < -1) {
    iStack_b0 = -aiStack_c8[0];
  }
  if ((param_3 != (longlong *)0x0) && (*param_3 != 0)) {
    param_3[1] = 0;
    func_0x0001003afc60();
    *param_3 = 0;
    param_3[2] = 0;
  }
  uStack_a0 = 0;
  uStack_98 = 0;
  puStack_90 = (undefined8 *)0x0;
  puStack_a8 = &UNK_1019c8268;
  lStack_80 = param_5;
  uStack_88 = param_1;
  iVar3 = FUN_1003d0770(&puStack_a8,(param_5 != 0) + '\x01');
  if (iVar3 == 0) {
    uStack_78 = *param_2;
    uStack_70 = param_2[1];
    uStack_68 = param_2[2];
    uStack_60 = param_2[3];
    uStack_40 = *(undefined4 *)(param_2 + 7);
    uStack_3c = *(undefined4 *)((longlong)param_2 + 0x3c);
    uStack_38 = *(undefined4 *)(param_2 + 8);
    uStack_34 = *(undefined4 *)((longlong)param_2 + 0x44);
    uStack_30 = *(undefined4 *)(param_2 + 9);
    uStack_2c = *(undefined4 *)((longlong)param_2 + 0x4c);
    uStack_58 = 0xffffffffffffffff;
    uStack_50 = *puStack_90;
    uStack_48 = *(undefined8 *)((ulonglong)(-(uint)(param_5 != 0) & 8) + (longlong)puStack_90);
    lVar8 = launch_process(&uStack_78,param_3);
    FUN_1003d0710(&puStack_a8);
    uVar7 = uStack_68;
    if (lVar8 != 0) {
      if (aiStack_c8[0] < 0) {
code_r0x0001003b9521:
        iVar3 = FUN_1003d0960(&puStack_a8,param_3,aiStack_c8,0x400);
        FUN_1003d0670(&puStack_a8);
        if (iVar3 == -1) goto code_r0x0001003b95ac;
        if (-1 < aiStack_c8[0]) {
          uVar6 = qtime64();
          lVar10 = (uVar6 >> 0x20) * 1000000 + (uVar6 & 0xffffffff);
          if (uStack_b8 <= lVar10 + 10U) goto code_r0x0001003b95ac;
          uVar6 = (uStack_b8 - lVar10) + 999;
          auVar2._8_8_ = 0;
          auVar2._0_8_ = uVar6;
          lVar10 = SUB168(ZEXT816(0x624dd2f1a9fbe77) * auVar2,8);
          iStack_b0 = (int)((uVar6 - lVar10 >> 1) + lVar10 >> 9);
        }
        if (param_4 < 0) {
          iVar3 = -1;
        }
        else {
          iVar3 = iStack_b0;
          if (iStack_b0 == 1) {
            iVar3 = -1;
          }
        }
        iVar3 = WaitForSingleObject(lVar8,iVar3);
        if (iVar3 == 0) {
          iVar5 = GetExitCodeProcess(lVar8,aiStackX_20);
          if (iVar5 == 0) goto code_r0x0001003b9683;
          CloseHandle(lVar8);
code_r0x0001003b96bc:
          if (aiStackX_20[0] == 0) {
            uVar7 = 1;
            goto code_r0x0001003b9605;
          }
code_r0x0001003b96c0:
          FUN_1003b8b20(param_3,&UNK_1019c82e8,uVar7,aiStackX_20[0]);
          goto code_r0x0001003b9603;
        }
        if (iVar3 == 0x102) goto code_r0x0001003b96bc;
code_r0x0001003b9683:
        iVar5 = GetLastError();
        if ((iVar3 == 0) && (iVar5 == 6)) {
          aiStackX_20[0] = -9;
          goto code_r0x0001003b96c0;
        }
        FUN_1003b8b20(param_3,&UNK_1019c82c0,uVar7);
      }
      else {
        uVar6 = qtime64();
        lVar10 = (uVar6 >> 0x20) * 1000000 + (uVar6 & 0xffffffff);
        if (lVar10 + 10U < uStack_b8) {
          uVar6 = (uStack_b8 - lVar10) + 999;
          auVar1._8_8_ = 0;
          auVar1._0_8_ = uVar6;
          lVar10 = SUB168(ZEXT816(0x624dd2f1a9fbe77) * auVar1,8);
          iStack_b0 = (int)((uVar6 - lVar10 >> 1) + lVar10 >> 9);
          goto code_r0x0001003b9521;
        }
        FUN_1003d0670(&puStack_a8);
code_r0x0001003b95ac:
        FUN_1003b8b20(param_3,&UNK_1019c8298);
      }
      iVar3 = TerminateProcess(lVar8,0xff);
      if ((iVar3 != 0) || (iVar4 = GetLastError(), iVar4 != 6)) {
        CloseHandle(lVar8);
      }
      if (iVar4 != 0) {
        uVar9 = winerr(iVar4);
        FUN_1003b8b20(param_3,&UNK_1019c8308,uVar7,uVar9);
      }
    }
  }
  else {
    uVar7 = winerr(iVar3);
    FUN_1003b8b20(param_3,&UNK_1019c8278,uVar7);
  }
code_r0x0001003b9603:
  uVar7 = 0;
code_r0x0001003b9605:
  puStack_a8 = &UNK_1019c80e0;
  FUN_1003d0670(&puStack_a8);
  return uVar7;
}

