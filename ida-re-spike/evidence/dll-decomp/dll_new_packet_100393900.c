// requested: new_packet
// resolved: new_packet @ 100393900


undefined8 new_packet(char param_1,undefined8 param_2,undefined8 param_3,int param_4)

{
  ulonglong uVar1;
  undefined8 uVar2;
  int iVar3;
  ulonglong uVar4;
  
                    /* 0x393900  1226  new_packet */
  iVar3 = 6;
  if (-1 < param_4) {
    iVar3 = param_4;
  }
  uVar1 = 0;
  uVar4 = uVar1;
  do {
    if ((&UNK_1019c3af0)[uVar1] == param_1) {
                    /* WARNING: Could not recover jumptable at 0x000100393946. Too many branches */
                    /* WARNING: Treating indirect jump as call */
      uVar2 = (**(code **)(&UNK_1019c3b00 + uVar4 * 0x18))
                        (param_2,param_3,iVar3,*(code **)(&UNK_1019c3b00 + uVar4 * 0x18));
      return uVar2;
    }
    uVar4 = uVar4 + 1;
    uVar1 = uVar1 + 0x18;
  } while (uVar1 < 0x3c0);
  return 0;
}

