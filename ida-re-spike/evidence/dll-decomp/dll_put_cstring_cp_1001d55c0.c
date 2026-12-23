// requested: put_cstring_cp
// resolved: put_cstring_cp @ 1001d55c0


longlong put_cstring_cp(longlong *param_1,uint param_2,char *param_3,longlong param_4,uint param_5)

{
  char cVar1;
  longlong lVar2;
  char *pcVar3;
  longlong lVar4;
  undefined8 uVar5;
  ulonglong uVar6;
  longlong lVar7;
  
                    /* 0x1d55c0  1328  put_cstring_cp */
  uVar6 = param_1[1] + 0xf;
  if (param_1[1] == 0) {
    uVar6 = 0x10;
  }
  if ((ulonglong)param_1[2] < uVar6) {
    lVar2 = qvector_reserve(param_1,*param_1,uVar6,1);
    *param_1 = lVar2;
  }
  lVar2 = 0;
  switch(param_2) {
  case 7:
    FUN_10002e830(param_1,0x5c);
    uVar5 = 0x61;
    break;
  case 8:
    FUN_10002e830(param_1,0x5c);
    uVar5 = 0x62;
    break;
  case 9:
    FUN_10002e830(param_1,0x5c);
    uVar5 = 0x74;
    break;
  case 10:
    FUN_10002e830(param_1,0x5c);
    uVar5 = 0x6e;
    break;
  case 0xb:
    FUN_10002e830(param_1,0x5c);
    uVar5 = 0x76;
    break;
  case 0xc:
    FUN_10002e830(param_1,0x5c);
    uVar5 = 0x66;
    break;
  case 0xd:
    FUN_10002e830(param_1,0x5c);
    uVar5 = 0x72;
    break;
  default:
    if (param_2 == 0xffffffff) {
      if (param_4 == -1) {
        pcVar3 = (char *)func_0x0001015f0dd2(param_3,0);
      }
      else {
        pcVar3 = param_3 + param_4;
      }
      while( true ) {
        if (pcVar3 <= param_3) {
          return lVar2;
        }
        if (*param_3 == '\0') break;
        if ((param_5 & 1) == 0) {
          FUN_10002b590(param_1,&UNK_10198c244,*param_3);
          lVar7 = 4;
        }
        else {
          lVar7 = param_1[1] + -1;
          if (param_1[1] == 0) {
            lVar7 = 0;
          }
          uVar6 = lVar7 + 4;
          if ((ulonglong)param_1[2] < uVar6) {
            lVar4 = qvector_reserve(param_1,*param_1,uVar6,1);
            *param_1 = lVar4;
          }
          param_1[1] = uVar6;
          *(undefined1 *)(*param_1 + 3 + lVar7) = 0;
          func_0x0001015f0dc6(*param_1 + lVar7,&UNK_101995e6c,3);
          lVar7 = 1;
        }
        param_3 = param_3 + 1;
        lVar2 = lVar2 + lVar7;
      }
      return lVar2;
    }
    if ((0x1f < param_2) &&
       ((((param_5 & 2) == 0 || (param_2 != 0xff)) &&
        (cVar1 = is_cp_graphical(param_2), cVar1 != '\0')))) {
      if (param_4 == -1) {
        if (param_3 == (char *)0x0) {
          return 1;
        }
        param_4 = func_0x0001015f0e20(param_3);
      }
      FUN_10002b430(param_1,param_3,param_4);
      return 1;
    }
    if ((param_5 & 1) != 0) {
      lVar2 = param_1[1] + -1;
      if (param_1[1] == 0) {
        lVar2 = 0;
      }
      uVar6 = lVar2 + 4;
      if ((ulonglong)param_1[2] < uVar6) {
        lVar7 = qvector_reserve(param_1,*param_1,uVar6,1);
        *param_1 = lVar7;
      }
      param_1[1] = uVar6;
      *(undefined1 *)(*param_1 + 3 + lVar2) = 0;
      func_0x0001015f0dc6(*param_1 + lVar2,&UNK_101995e6c,3);
      return 1;
    }
    if ((param_2 < 0x80) || (param_2 == 0xff)) {
      FUN_10002b590(param_1,&UNK_10198c244,(char)param_2);
      return 4;
    }
    FUN_10002b590(param_1,&UNK_1019a4ec0,param_2);
    return 6;
  case 0x22:
    FUN_10002e830(param_1,0x5c);
    uVar5 = 0x22;
    break;
  case 0x5c:
    FUN_10002e830(param_1,0x5c);
    uVar5 = 0x5c;
  }
  FUN_10002e830(param_1,uVar5);
  return 2;
}

