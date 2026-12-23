// requested: choose_ioport_device
// resolved: choose_ioport_device @ 10193e640


void choose_ioport_device(undefined8 param_1,undefined8 param_2,longlong param_3)

{
  undefined **ppuVar1;
  undefined *puStack_18;
  longlong lStack_10;
  
                    /* 0x193e640  166  choose_ioport_device */
  puStack_18 = &UNK_101e28ce0;
  ppuVar1 = &puStack_18;
  if (param_3 == 0) {
    ppuVar1 = (undefined **)0x0;
  }
  lStack_10 = param_3;
  choose_ioport_device2(param_1,param_2,ppuVar1);
  return;
}

