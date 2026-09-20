// -[DLWRuleManager performWithSubjectName:identity:] @ 0x10016aa1c
void __cdecl -[DLWRuleManager performWithSubjectName:identity:](DLWRuleManager *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x20
  OS_dispatch_semaphore *v8; // x22
  NSMutableDictionary *v9; // x23
  void *v10; // x22
  NSMutableDictionary *v11; // x23
  OS_dispatch_semaphore *v12; // x21
  OS_dispatch_semaphore *v13; // x21

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager lock](self, "lock"));
  dispatch_semaphore_wait((dispatch_semaphore_t)v8, 0xFFFFFFFFFFFFFFFFLL);
  objc_release(v8);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager state](self, "state"));
  v10 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v9, "objectForKeyedSubscript:", v6));
  objc_release(v9);
  if ( v10 )
  {
    v11 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager state](self, "state"));
    -[NSMutableDictionary removeObjectForKey:](v11, "removeObjectForKey:", v6);
    objc_release(v11);
    v12 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager lock](self, "lock"));
    dispatch_semaphore_signal((dispatch_semaphore_t)v12);
    objc_release(v12);
    objc_msgSend(v10, "performWithCertIdentity:", v7);
  }
  else
  {
    v13 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager lock](self, "lock"));
    dispatch_semaphore_signal((dispatch_semaphore_t)v13);
    objc_release(v13);
  }
  objc_release(v10);
  objc_release(v7);
  objc_release(v6);
}
