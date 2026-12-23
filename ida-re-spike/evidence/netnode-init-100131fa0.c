{
  "function": {
    "name": "FUN_100131fa0",
    "address": "100131fa0"
  },
  "code": "\r\nvoid FUN_100131fa0(undefined8 param_1,longlong param_2,ulonglong *param_3,longlong param_4)\r\n\r\n{\r\n  longlong lVar1;\r\n  longlong lVar2;\r\n  undefined8 *puVar3;\r\n  ulonglong uVar4;\r\n  undefined1 local_res10 [8];\r\n  \r\n  lVar2 = *(longlong *)(param_2 + 0x5d0);\r\n  lVar1 = FUN_1001da070(**(undefined8 **)(param_2 + 0x668),0x1d);\r\n  uVar4 = lVar2 - lVar1;\r\n  if ((*param_3 <= uVar4) && (uVar4 < param_3[1])) {\r\n    lVar2 = FUN_1001da070(**(undefined8 **)(param_2 + 0x668),0x1d);\r\n    lVar2 = param_4 + uVar4 + lVar2;\r\n  }\r\n  *(longlong *)(param_2 + 0x5d0) = lVar2;\r\n  lVar2 = FUN_1001da070(param_2,0x5e);\r\n  lVar1 = FUN_1001da070(**(undefined8 **)(param_2 + 0x668),0x1d);\r\n  uVar4 = lVar2 - lVar1;\r\n  if ((*param_3 <= uVar4) && (uVar4 < param_3[1])) {\r\n    lVar2 = FUN_1001da070(**(undefined8 **)(param_2 + 0x668),0x1d);\r\n    lVar2 = param_4 + uVar4 + lVar2;\r\n  }\r\n  FUN_1001dea50(param_2,0x5e,lVar2);\r\n  puVar3 = (undefined8 *)FUN_1003637b0(local_res10,param_2,\"$ nmSerN\",0,0);\r\n  *(undefined8 *)(*(longlong *)(param_2 + 0x668) + 0x7a0) = *puVar3;\r\n  puVar3 = (undefined8 *)FUN_1003637b0(local_res10,param_2,\"$ nmSerEA\",0,0);\r\n  *(undefined8 *)(*(longlong *)(param_2 + 0x668) + 0x798) = *puVar3;\r\n  return;\r\n}\r\n\r\n",
  "truncated": false
}