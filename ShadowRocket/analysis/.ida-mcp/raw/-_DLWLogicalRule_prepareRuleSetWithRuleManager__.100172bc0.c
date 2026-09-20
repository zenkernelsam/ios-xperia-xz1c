// -[DLWLogicalRule prepareRuleSetWithRuleManager:] @ 0x100172bc0
void __cdecl -[DLWLogicalRule prepareRuleSetWithRuleManager:](DLWLogicalRule *self, SEL a2, id a3)
{
  id v4; // x19
  id v5; // x22
  void *v6; // x20
  __int64 v7; // x1
  id v8; // x22
  NSArray *v9; // x23
  void **v10; // [xsp+0h] [xbp-80h] BYREF
  __int64 v11; // [xsp+8h] [xbp-78h]
  __int64 (__fastcall *v12)(); // [xsp+10h] [xbp-70h]
  void *v13; // [xsp+18h] [xbp-68h]
  id v14; // [xsp+20h] [xbp-60h]
  _QWORD *v15; // [xsp+28h] [xbp-58h]
  _QWORD v16[3]; // [xsp+30h] [xbp-50h] BYREF
  char v17; // [xsp+48h] [xbp-38h]

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWLogicalRule first](self, "first"));
  v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "ruleSetForUrl:", v5));
  objc_release(v5);
  v16[0] = 0;
  v16[1] = v16;
  v16[2] = 0x2020000000LL;
  v17 = 0;
  v10 = _NSConcreteStackBlock;
  v11 = 3254779904LL;
  v12 = sub_100172D14;
  v13 = &unk_10071CE90;
  v8 = objc_retain((id)objc_opt_new(&OBJC_CLASS___NSMutableArray, v7));
  v14 = v8;
  v15 = v16;
  objc_msgSend(v6, "enumerateLinesUsingBlock:", &v10);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWLogicalRule arguments](self, "arguments", v10, v11, v12, v13));
  -[DLWLogicalRule setOriginArguments:](self, "setOriginArguments:", v9);
  objc_release(v9);
  -[DLWLogicalRule setArguments:](self, "setArguments:", v8);
  objc_release(v14);
  _Block_object_dispose(v16, 8);
  objc_release(v8);
  objc_release(v6);
  objc_release(v4);
}
