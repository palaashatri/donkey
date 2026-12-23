// requested: linearray_t_up
// resolved: linearray_t_up @ 100138ce0


longlong linearray_t_up(longlong *param_1)

{
  int iVar1;
  longlong *plVar2;
  char cVar3;
  
                    /* 0x138ce0  1069  linearray_t_up */
  *(int *)(param_1[3] + 8) = *(int *)(param_1[3] + 8) + -1;
  plVar2 = (longlong *)param_1[3];
  iVar1 = (int)plVar2[1];
  while( true ) {
    if (-1 < iVar1) {
      return *param_1 + (longlong)(int)plVar2[1] * 0x18;
    }
    cVar3 = (**(code **)(*plVar2 + 0x48))(plVar2,param_1[4]);
    if ((cVar3 != '\0') ||
       (cVar3 = (**(code **)(*(longlong *)param_1[3] + 0x38))((longlong *)param_1[3],param_1[4]),
       cVar3 == '\0')) break;
    FUN_1001389e0(param_1);
    *(int *)(param_1[3] + 8) = (int)(short)((short)param_1[1] + -1);
    plVar2 = (longlong *)param_1[3];
    iVar1 = (int)plVar2[1];
  }
  *(int *)(param_1[3] + 8) = *(int *)(param_1[3] + 8) + 1;
  return 0;
}

