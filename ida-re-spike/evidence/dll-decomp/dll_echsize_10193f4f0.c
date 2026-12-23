// requested: echsize
// resolved: echsize @ 10193f4f0


void echsize(undefined8 param_1,ulonglong param_2)

{
  code *pcVar1;
  longlong lVar2;
  undefined8 uVar3;
  int iVar4;
  undefined4 uVar5;
  longlong lVar6;
  ulonglong uVar7;
  undefined1 auStackX_18 [16];
  
                    /* 0x193f4f0  383  echsize */
  lVar6 = qftell();
  if (lVar6 != -1) {
    qfseek(param_1,0,2);
    uVar7 = qftell(param_1);
    if (uVar7 != 0xffffffffffffffff) {
      if (uVar7 < param_2) {
        auStackX_18[0] = 0;
        iVar4 = qfseek(param_1,param_2 - 1,0);
        if ((iVar4 != 0) || (lVar2 = qfwrite(param_1,auStackX_18,1), lVar2 != 1))
        goto code_r0x00010193f5a9;
        iVar4 = qfseek(param_1,lVar6,0);
      }
      else {
        qflush(param_1);
        uVar5 = _fileno(param_1);
        iVar4 = qchsize(uVar5,param_2);
      }
      if (iVar4 == 0) {
        return;
      }
    }
  }
code_r0x00010193f5a9:
  uVar3 = qerrstr(0xffffffff);
  FUN_10004a6a0(&UNK_101e28cf0,uVar3);
  pcVar1 = (code *)swi(3);
  (*pcVar1)();
  return;
}

