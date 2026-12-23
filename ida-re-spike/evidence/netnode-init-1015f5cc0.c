{
  "function": {
    "name": "FUN_1015f5cc0",
    "address": "1015f5cc0"
  },
  "code": "\r\nundefined8 FUN_1015f5cc0(longlong param_1,undefined8 param_2,int param_3)\r\n\r\n{\r\n  char cVar1;\r\n  longlong lVar2;\r\n  undefined8 local_res20;\r\n  undefined8 local_28;\r\n  undefined8 local_20;\r\n  longlong local_18 [2];\r\n  \r\n  if (param_3 == 0) {\r\n    netnode_check(&local_20,\"$ original user\",0,0);\r\n    param_1 = param_1 + -0x10;\r\n    FUN_1015f3d80(param_1,local_20,0);\r\n    netnode_check(&local_res20,\"$ loader name\",0,0);\r\n    FUN_1015f3d80(param_1,local_res20,0);\r\n    FUN_1015f3d80(param_1,local_res20,1);\r\n    netnode_check(&local_28,&DAT_10198f3d0,0,0);\r\n    cVar1 = netnode_exist(&local_28);\r\n    if (cVar1 != '\\0') {\r\n      lVar2 = netnode_altval(local_28,0,0x41);\r\n      lVar2 = node2ea(lVar2 + -1);\r\n      if ((lVar2 + 1U & 0xfffffffeffffffff) != 0) {\r\n        local_28 = 0xffffffffffffffff;\r\n        netnode_check(&local_28,&DAT_10198f3d0,0,1);\r\n        local_18[0] = ea2node(lVar2);\r\n        local_18[0] = local_18[0] + 1;\r\n        netnode_supset(local_28,0,local_18,8,0x41);\r\n      }\r\n    }\r\n  }\r\n  return 1;\r\n}\r\n\r\n",
  "truncated": false
}