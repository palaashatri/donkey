{
  "function": {
    "name": "FUN_10007fd20",
    "address": "10007fd20"
  },
  "code": "\r\nundefined8 FUN_10007fd20(longlong *param_1)\r\n\r\n{\r\n  longlong lVar1;\r\n  undefined8 *puVar2;\r\n  longlong local_res18 [2];\r\n  \r\n  netnode_check(local_res18,\"$ segstrings\",0,0);\r\n  if (local_res18[0] == -1) {\r\n    return 1;\r\n  }\r\n  lVar1 = *(longlong *)(*param_1 + 0x6c0);\r\n  FUN_100082560(lVar1);\r\n  *(undefined1 *)(lVar1 + 0x88) = 1;\r\n  FUN_100082f70(*param_1);\r\n  for (puVar2 = (undefined8 *)FUN_10013a830(param_1 + 0xa7); puVar2 != (undefined8 *)0x0;\r\n      puVar2 = (undefined8 *)FUN_10013b240(param_1 + 0xa7,*puVar2)) {\r\n    if ((ulonglong)puVar2[2] < *(ulonglong *)(lVar1 + 0x78)) {\r\n      FUN_10007fae0(puVar2[2] * 0x38 + *(longlong *)(lVar1 + 0x70) + 0x18,*puVar2);\r\n    }\r\n  }\r\n  return 1;\r\n}\r\n\r\n",
  "truncated": false
}