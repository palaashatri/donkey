// requested: cfgopt_t__apply3
// resolved: cfgopt_t__apply3 @ 1003186e0


undefined8
cfgopt_t__apply3(longlong param_1,undefined8 param_2,uint param_3,int *param_4,longlong param_5)

{
  int iVar1;
  code *pcVar2;
  longlong lVar3;
  undefined8 uVar4;
  code *pcVar5;
  uint uVar6;
  uint uVar7;
  
                    /* 0x3186e0  158  cfgopt_t__apply3 */
  uVar6 = *(uint *)(param_1 + 0x10);
  if (param_3 != (uVar6 & 0xf)) goto code_r0x0001003188ed;
  uVar7 = uVar6 & 0x40000;
  if ((uVar7 != 0) && (param_5 == 0)) {
    return 1;
  }
  pcVar2 = *(code **)(param_1 + 8);
  pcVar5 = pcVar2 + param_5;
  if (uVar7 == 0) {
    pcVar5 = pcVar2;
  }
  switch(param_3) {
  case 1:
    if ((uVar6 >> 0x18 & 1) == 0) {
      uVar4 = *(undefined8 *)(param_1 + 0x18);
      FUN_100316a30(uVar4,param_4,param_2);
      qstrncpy(pcVar5,param_4,uVar4);
      uVar4 = 0;
    }
    else if ((param_4 == (int *)0x0) || (lVar3 = func_0x0001015f0e20(param_4), lVar3 == 0)) {
      *(undefined8 *)(pcVar5 + 8) = 0;
      uVar4 = 0;
    }
    else {
      FUN_10002b4d0(pcVar5,param_4,lVar3);
      uVar4 = 0;
    }
    break;
  case 2:
    uVar7 = (uint)*(undefined8 *)param_4;
    uVar6 = uVar6 & 0x3000000;
    if (uVar6 == 0) {
code_r0x00010031888c:
      *(uint *)pcVar5 = uVar7;
      return 0;
    }
    if (uVar6 == 0x1000000) {
code_r0x000100318823:
      *pcVar5 = SUB41(uVar7,0);
      return 0;
    }
    if (uVar6 == 0x2000000) {
      *(ushort *)pcVar5 = (ushort)*(undefined8 *)param_4;
      return 0;
    }
  default:
code_r0x0001003188ed:
    uVar4 = 2;
    break;
  case 3:
    iVar1 = *param_4;
    uVar6 = uVar6 & 0xf000000;
    if (uVar6 == 0) {
      if (iVar1 != 0) {
        *(uint *)pcVar5 = *(uint *)pcVar5 | *(uint *)(param_1 + 0x18);
        return 0;
      }
      uVar7 = ~*(uint *)(param_1 + 0x18) & *(uint *)pcVar5;
      goto code_r0x00010031888c;
    }
    if (uVar6 == 0x1000000) {
      if (iVar1 == 0) {
        *pcVar5 = (code)((byte)*pcVar5 & ~*(byte *)(param_1 + 0x18));
        return 0;
      }
      *pcVar5 = (code)((byte)*pcVar5 | *(byte *)(param_1 + 0x18));
      return 0;
    }
    if (uVar6 == 0x2000000) {
      if (iVar1 == 0) {
        *(ushort *)pcVar5 = *(ushort *)pcVar5 & ~*(ushort *)(param_1 + 0x18);
        return 0;
      }
      *(ushort *)pcVar5 = *(ushort *)pcVar5 | *(ushort *)(param_1 + 0x18);
      return 0;
    }
    if (uVar6 == 0x3000000) {
      uVar7 = (uint)(iVar1 != 0);
      goto code_r0x000100318823;
    }
    goto code_r0x0001003188ed;
  case 5:
    *(undefined8 *)pcVar5 = *(undefined8 *)param_4;
    uVar4 = 0;
    break;
  case 6:
    if (uVar7 == 0) {
      if ((uVar6 >> 0x18 & 1) == 0) {
        uVar4 = (*pcVar2)(*(undefined8 *)param_4,param_4 + 2,param_4 + 0x12);
      }
      else {
        uVar4 = (*pcVar2)();
      }
    }
    else {
      uVar4 = (*pcVar2)();
    }
    break;
  case 7:
    jvalue_t_copy(pcVar5,param_4);
    uVar4 = 0;
  }
  return uVar4;
}

