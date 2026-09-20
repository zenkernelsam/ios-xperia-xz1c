// -[DLWRuleManager batchStore:name:] @ 0x10008a04c
void __cdecl -[DLWRuleManager batchStore:name:](DLWRuleManager *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x20
  OS_dispatch_semaphore *v8; // x22
  OS_dispatch_semaphore *v9; // x21
  _QWORD v10[4]; // [xsp+8h] [xbp-58h] BYREF
  id v11; // [xsp+28h] [xbp-38h]
  DLWRuleManager *v12; // [xsp+30h] [xbp-30h]
  id v13; // [xsp+38h] [xbp-28h]

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  if ( objc_msgSend(v6, "count") )
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager lock](self, "lock"));
    dispatch_semaphore_wait((dispatch_semaphore_t)v8, 0xFFFFFFFFFFFFFFFFLL);
    objc_release(v8);
    v10[0] = _NSConcreteStackBlock;
    v10[1] = 3254779904LL;
    v10[2] = sub_10008A158;
    v10[3] = &unk_10071A198;
    v11 = objc_retain(v6);
    v12 = self;
    v13 = objc_retain(v7);
    -[DLWRuleManager queryWithName:block:](self, "queryWithName:block:", v13, v10);
    v9 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager lock](self, "lock"));
    dispatch_semaphore_signal((dispatch_semaphore_t)v9);
    objc_release(v9);
    objc_release(v13);
    objc_release(v11);
  }
  objc_release(v7);
  objc_release(v6);
}
