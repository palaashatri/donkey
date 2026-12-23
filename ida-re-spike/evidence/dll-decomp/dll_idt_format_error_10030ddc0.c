// requested: idt_format_error
// resolved: idt_format_error @ 10030ddc0


void idt_format_error(longlong param_1,undefined *param_2,int param_3)

{
  char *pcVar1;
  
                    /* 0x30ddc0  932  idt_format_error */
  if (param_1 != 0) {
    *(undefined8 *)(param_1 + 8) = 0;
    pcVar1 = (char *)func_0x0001003bf660(&UNK_1019bc5c0,6);
    if ((pcVar1 != (char *)0x0) && (*pcVar1 != '\0')) {
      if (param_2 == (undefined *)0x0) {
        param_2 = &UNK_1019bc680;
      }
      FUN_10002cc20(param_1,&UNK_101990938,param_2,pcVar1);
      if (param_3 == 2) {
        FUN_10002b590(param_1,&UNK_1019bc690,2);
      }
    }
  }
  return;
}

