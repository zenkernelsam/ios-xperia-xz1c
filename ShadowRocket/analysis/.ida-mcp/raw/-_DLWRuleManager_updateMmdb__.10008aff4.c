// -[DLWRuleManager updateMmdb:] @ 0x10008aff4
void __cdecl -[DLWRuleManager updateMmdb:](DLWRuleManager *self, SEL a2, id a3)
{
  id v3; // x22
  __int64 v4; // x1
  id v5; // x19
  NSObject *v6; // x20
  void *v7; // x20
  unsigned int v8; // w23
  MMDB *v9; // x21
  NSObject *v10; // x21

  v3 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue((id)sub_100086B80(v3, v4));
  v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "reloadLock"));
  dispatch_semaphore_wait(v6, 0xFFFFFFFFFFFFFFFFLL);
  objc_release(v6);
  v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "currentManager"));
  v8 = (unsigned int)objc_msgSend(v3, "isEqualToString:", CFSTR("GeoLite2-Country.mmdb"));
  v9 = objc_retainAutoreleasedReturnValue(+[MMDB mmdbWithName:](&OBJC_CLASS___MMDB, "mmdbWithName:", v3));
  objc_release(v3);
  if ( v8 )
    objc_msgSend(v7, "setMmdb:", v9);
  else
    objc_msgSend(v7, "setAsnMmdb:", v9);
  objc_release(v9);
  objc_msgSend(v7, "prepareLogicalRules");
  v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "reloadLock"));
  dispatch_semaphore_signal(v10);
  objc_release(v10);
  objc_release(v7);
  objc_release(v5);
}
