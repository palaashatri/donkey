// requested: qfsize
// resolved: qfsize @ 1003bbd30


undefined8 qfsize(longlong param_1)

{
  code *pcVar1;
  undefined8 uVar2;
  undefined8 uVar3;
  
                    /* 0x3bbd30  1370  qfsize */
  if (param_1 != 0) {
    uVar2 = qftell();
    qfseek(param_1,0,2);
    uVar3 = qftell(param_1);
    qfseek(param_1,uVar2,0);
    return uVar3;
  }
  if (under_debugger == '\0') {
    interr(0x228);
    pcVar1 = (code *)swi(3);
    uVar2 = (*pcVar1)();
    return uVar2;
  }
  pcVar1 = (code *)swi(3);
  uVar2 = (*pcVar1)();
  return uVar2;
}

