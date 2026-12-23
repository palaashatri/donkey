// requested: last_idcv_attr
// resolved: last_idcv_attr @ 1003471a0


undefined * last_idcv_attr(char *param_1)

{
  char cVar1;
  longlong *plVar2;
  longlong *plVar3;
  
                    /* 0x3471a0  1047  last_idcv_attr */
  if ((param_1 != (char *)0x0) && (*param_1 == '\x05')) {
    plVar2 = (longlong *)**(longlong **)(param_1 + 8);
    plVar3 = (longlong *)*plVar2;
    if (plVar2 != plVar3) {
      if (*(char *)((longlong)plVar2 + 0x19) == '\0') {
        if (*(char *)((longlong)plVar3 + 0x19) == '\0') {
          cVar1 = *(char *)(plVar3[2] + 0x19);
          plVar2 = (longlong *)plVar3[2];
          while (cVar1 == '\0') {
            cVar1 = *(char *)(plVar2[2] + 0x19);
            plVar3 = plVar2;
            plVar2 = (longlong *)plVar2[2];
          }
        }
        else {
          cVar1 = *(char *)(plVar2[1] + 0x19);
          plVar3 = (longlong *)plVar2[1];
          while ((cVar1 == '\0' && (plVar2 == (longlong *)*plVar3))) {
            cVar1 = *(char *)(plVar3[1] + 0x19);
            plVar2 = plVar3;
            plVar3 = (longlong *)plVar3[1];
          }
          if (*(char *)((longlong)plVar2 + 0x19) != '\0') {
            plVar3 = plVar2;
          }
        }
      }
      else {
        plVar3 = (longlong *)plVar2[2];
      }
      if (plVar3[5] == 0) {
        return &UNK_10198c24b;
      }
      return (undefined *)plVar3[4];
    }
  }
  return (undefined *)0x0;
}

