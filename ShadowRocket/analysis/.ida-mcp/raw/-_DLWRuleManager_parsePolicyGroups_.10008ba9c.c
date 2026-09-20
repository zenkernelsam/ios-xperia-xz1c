// -[DLWRuleManager parsePolicyGroups] @ 0x10008ba9c
void __cdecl -[DLWRuleManager parsePolicyGroups](DLWRuleManager *self, SEL a2)
{
  id v3; // x19
  __int64 v4; // x1
  NSMutableDictionary *v5; // x21
  NSObject *v6; // x22
  __int64 v7; // x0
  void *v8; // x0
  void *v9; // x22
  _QWORD block[4]; // [xsp+8h] [xbp-48h] BYREF
  id v11; // [xsp+28h] [xbp-28h]

  v3 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager objectForKey:](self, "objectForKey:", CFSTR("policy-groups")));
  v5 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager policyGroups](self, "policyGroups"));
  if ( v5 )
  {
    v6 = objc_retainAutoreleasedReturnValue(dispatch_get_global_queue(-2, 0));
    block[0] = _NSConcreteStackBlock;
    block[1] = 3254779904LL;
    block[2] = sub_10008BBD0;
    block[3] = &unk_100718448;
    v11 = objc_retain(v5);
    dispatch_async(v6, block);
    objc_release(v6);
    objc_release(v11);
  }
  if ( v3
    && (v7 = objc_opt_class(&OBJC_CLASS___NSDictionary), (objc_opt_isKindOfClass(v3, v7) & 1) != 0)
    && objc_msgSend(v3, "count") )
  {
    v8 = objc_msgSend(v3, "mutableCopy");
  }
  else
  {
    v8 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableDictionary, v4);
  }
  v9 = v8;
  -[DLWRuleManager setPolicyGroups:](self, "setPolicyGroups:", v8);
  objc_release(v9);
  objc_release(v5);
  objc_release(v3);
}
