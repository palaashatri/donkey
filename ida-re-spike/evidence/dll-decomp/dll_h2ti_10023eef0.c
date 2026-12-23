// requested: h2ti
// resolved: h2ti @ 10023eef0


undefined4
h2ti(longlong param_1,undefined8 param_2,longlong param_3,undefined4 param_4,undefined8 param_5,
    undefined8 param_6,undefined8 param_7,undefined8 param_8,undefined4 param_9)

{
  undefined4 uVar1;
  undefined1 auStack_2b8 [688];
  
                    /* 0x23eef0  862  h2ti */
  if (param_1 == 0) {
    param_1 = (*(undefined8 **)(lRam0000000101fddb40 + 0x668))[1];
  }
  if (param_3 == 0) {
    return 0xfffffffb;
  }
  FUN_100230c50(auStack_2b8,**(undefined8 **)(lRam0000000101fddb40 + 0x668),&UNK_1019affe0,
                &UNK_1019ae630,FUN_100239280,param_1,param_2,param_4,param_5,param_6,param_7,param_8
               );
  uVar1 = FUN_100239c50(auStack_2b8,param_3,param_9);
  FUN_1002312f0(auStack_2b8);
  return uVar1;
}

