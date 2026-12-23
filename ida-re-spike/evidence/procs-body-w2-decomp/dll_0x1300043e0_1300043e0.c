// requested: 0x1300043e0
// resolved: FUN_1300043e0 @ 1300043e0


ulonglong FUN_1300043e0(longlong param_1,undefined8 param_2,longlong *param_3)

{
  undefined4 *puVar1;
  undefined4 uVar2;
  undefined8 uVar3;
  ulonglong uVar4;
  
  switch(param_2) {
  case 0:
    FUN_1300045a0(param_1);
    break;
  case 1:
    FUN_1300045d0(param_1);
    return 0;
  case 4:
    uVar2 = add_encoding("UTF-32BE");
    set_default_encoding_idx(4,uVar2);
    return 0;
  case 10:
    uVar4 = FUN_130001040(*param_3);
    return (longlong)(int)uVar4;
  case 0xb:
    uVar3 = FUN_130002650(param_1,*param_3,param_3,&IMAGE_DOS_HEADER_130000000);
    uVar4 = 0xffffffffffffffff;
    if ((int)uVar3 != 0) {
      uVar4 = 1;
    }
    return uVar4;
  case 0x11:
    thunk_FUN_130003df0((longlong *)*param_3);
    return 1;
  case 0x13:
    uVar4 = thunk_FUN_130003fd0((longlong *)*param_3,(undefined1 *)param_3[1],param_3,
                                &IMAGE_DOS_HEADER_130000000);
    return (uVar4 & 0xff) * 2 - 1;
  case 0x24:
    uVar3 = FUN_130003a70(*param_3);
    return (longlong)(int)uVar3;
  case 0x28:
    uVar4 = FUN_130003c40(*param_3,param_3[1]);
    return (uVar4 & 0xff) * 2 - 1;
  case 0x2b:
    uVar3 = FUN_130003d70(*param_3);
    return (longlong)(int)uVar3;
  case 0x2e:
    puVar1 = (undefined4 *)*param_3;
    uVar3 = FUN_130003140(param_3[1],param_3[2]);
    *puVar1 = (int)uVar3;
    return 1;
  case 0x37:
    uVar3 = FUN_130002ce0((longlong *)*param_3,(undefined8 *)param_3[1]);
    return (longlong)(int)uVar3;
  case 0x3b:
    uVar4 = FUN_130002450(param_1,(undefined8 *)*param_3);
    return uVar4 & 0xff;
  }
  return 0;
}

