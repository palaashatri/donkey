// requested: openM
// resolved: openM @ 1003bad80


void openM(undefined8 param_1)

{
  code *pcVar1;
  longlong lVar2;
  undefined8 uVar3;
  
                    /* 0x3bad80  1254  openM */
  lVar2 = FUN_1003ba9c0(param_1,&UNK_1019c8358,0x20);
  if (lVar2 == 0) {
    func_0x0001003b4090(1);
    uVar3 = qerrstr(0xffffffff);
    FUN_10004a6a0(&UNK_1019c8370,param_1,uVar3);
    pcVar1 = (code *)swi(3);
    (*pcVar1)();
    return;
  }
  return;
}

