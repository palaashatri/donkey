// requested: node_iterator_goup
// resolved: node_iterator_goup @ 10024bb50


undefined8 * node_iterator_goup(undefined8 *param_1)

{
  int iVar1;
  char cVar2;
  int iVar3;
  
                    /* 0x24bb50  1238  node_iterator_goup */
  iVar3 = (**(code **)(*(longlong *)*param_1 + 0x30))();
  iVar1 = *(int *)(param_1 + 1);
  while ((iVar1 < iVar3 && (cVar2 = (**(code **)(*(longlong *)*param_1 + 0x40))(), cVar2 == '\0')))
  {
    *(int *)(param_1 + 1) = *(int *)(param_1 + 1) + 1;
    iVar1 = *(int *)(param_1 + 1);
  }
  return param_1;
}

