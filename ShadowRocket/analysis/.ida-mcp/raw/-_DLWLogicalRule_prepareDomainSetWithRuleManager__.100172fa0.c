// -[DLWLogicalRule prepareDomainSetWithRuleManager:] @ 0x100172fa0
void __cdecl -[DLWLogicalRule prepareDomainSetWithRuleManager:](DLWLogicalRule *self, SEL a2, id a3)
{
  id v4; // x21
  id v5; // x22
  void *v6; // x20
  __int64 v7; // x1
  id v8; // x21
  NSArray *v9; // x22
  _QWORD v10[4]; // [xsp+8h] [xbp-48h] BYREF
  id v11; // [xsp+28h] [xbp-28h]

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWLogicalRule first](self, "first"));
  v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "ruleSetForUrl:", v5));
  objc_release(v4);
  objc_release(v5);
  v10[0] = _NSConcreteStackBlock;
  v10[1] = 3254779904LL;
  v10[2] = sub_1001730B0;
  v10[3] = &unk_10071CEC0;
  v11 = (id)objc_opt_new(&OBJC_CLASS___NSMutableArray, v7);
  v8 = objc_retain(v11);
  objc_msgSend(v6, "enumerateLinesUsingBlock:", v10);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWLogicalRule arguments](self, "arguments"));
  -[DLWLogicalRule setOriginArguments:](self, "setOriginArguments:", v9);
  objc_release(v9);
  -[DLWLogicalRule setArguments:](self, "setArguments:", v8);
  objc_release(v11);
  objc_release(v8);
  objc_release(v6);
}
