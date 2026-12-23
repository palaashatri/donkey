// requested: dirtree_link
// resolved: dirtree_link @ 10033bf10


char dirtree_link(longlong param_1,char *param_2,undefined1 param_3)

{
  char *pcVar1;
  char cVar2;
  longlong lVar3;
  longlong lVar4;
  char *pcStackX_10;
  longlong alStack_38 [4];
  
                    /* 0x33bf10  357  dirtree_link */
  pcStackX_10 = param_2;
  lVar3 = FUN_1003394f0(param_1,&pcStackX_10);
  pcVar1 = pcStackX_10;
  if (((lVar3 == -1) || (*pcStackX_10 == '\0')) ||
     (lVar4 = func_0x0001015f0dd2(pcStackX_10,0x2f), lVar4 != 0)) {
    return '\x05';
  }
  FUN_100336f30(param_1,alStack_38,lVar3,1);
  lVar4 = (**(code **)(**(longlong **)(param_1 + 0x28) + 0x10))
                    (*(longlong **)(param_1 + 0x28),alStack_38[0],pcVar1);
  if (lVar4 == -1) {
    if (alStack_38[0] != 0) {
      alStack_38[1] = 0;
      func_0x0001003afc60();
    }
    return '\x02';
  }
  cVar2 = FUN_100337860(param_1,lVar3,lVar4,param_3);
  if (cVar2 == '\0') {
    FUN_10006c370(0x43,*(undefined8 *)(param_1 + 0x20),param_2,param_3);
    FUN_100336330(param_1,0x43,param_2,param_3);
  }
  if (alStack_38[0] != 0) {
    alStack_38[1] = 0;
    func_0x0001003afc60();
  }
  return cVar2;
}

