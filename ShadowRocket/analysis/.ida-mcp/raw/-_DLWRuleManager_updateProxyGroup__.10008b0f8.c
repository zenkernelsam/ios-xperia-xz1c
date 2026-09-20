// -[DLWRuleManager updateProxyGroup:] @ 0x10008b0f8
void __cdecl -[DLWRuleManager updateProxyGroup:](DLWRuleManager *self, SEL a2, id a3)
{
  id v3; // x19
  __int64 v4; // x1
  id v5; // x20
  NSObject *v6; // x21
  void *v7; // x21
  void *v8; // x22
  void *v9; // x23
  unsigned __int8 v10; // w24
  void *v11; // x23
  void *v12; // x0
  __int64 v13; // x1
  void *v14; // x24
  NSObject *v15; // x0
  DLWLogger *v16; // x22
  void *v17; // x23
  NSObject *v18; // x22
  void *v19; // x24
  void *v20; // x23
  void *v21; // x24
  void *v22; // x25
  DLWLogger *v23; // x26
  DLWLogger *v24; // x27
  void *v25; // x0
  void *v26; // x26
  NSObject *v27; // x26
  void *v28; // x27
  void *v29; // x28

  v3 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue((id)sub_100086B80(v3, v4));
  v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "reloadLock"));
  dispatch_semaphore_wait(v6, 0xFFFFFFFFFFFFFFFFLL);
  objc_release(v6);
  v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "currentManager"));
  v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "fileName"));
  v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("filename")));
  v10 = (unsigned __int8)objc_msgSend(v8, "isEqualToString:", v9);
  objc_release(v9);
  objc_release(v8);
  if ( (v10 & 1) != 0 )
  {
    v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "policyGroups"));
    v12 = objc_msgSend(v11, "mutableCopy");
    v14 = v12;
    if ( v12 )
      v15 = objc_retain(v12);
    else
      v15 = (NSObject *)objc_opt_new(&OBJC_CLASS___NSMutableDictionary, v13);
    v18 = v15;
    objc_release(v14);
    objc_release(v11);
    v19 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("name")));
    v20 = objc_retainAutoreleasedReturnValue(objc_msgSend(v19, "uppercaseString"));
    objc_release(v19);
    v21 = objc_retainAutoreleasedReturnValue(-[NSObject objectForKeyedSubscript:](v18, "objectForKeyedSubscript:", v20));
    v22 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("subaction")));
    if ( (unsigned int)objc_msgSend(v22, "isEqualToString:", CFSTR("delete")) )
    {
      -[NSObject removeObjectForKey:](v18, "removeObjectForKey:", v20);
      if ( byte_100804E10 == 1 )
      {
        v23 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v24 = objc_retainAutoreleasedReturnValue(objc_msgSend(v21, "toString"));
        -[DLWLogger log:format:](v23, "log:format:", 3, CFSTR("rule manager group delete parameters %@"), v24);
        goto LABEL_14;
      }
    }
    else
    {
      v25 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("group")));
      v26 = v25;
      if ( !v21 )
      {
        objc_release(v25);
        if ( !v26 )
        {
          if ( byte_100804E10 != 1 )
            goto LABEL_16;
          v23 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          -[DLWLogger log:format:](v23, "log:format:", 3, CFSTR("rule manager group is not found %@ => %@"), v18, v3);
          goto LABEL_15;
        }
        v23 = objc_alloc_init(&OBJC_CLASS___DLWPolicyGroup);
        -[NSObject setObject:forKeyedSubscript:](v18, "setObject:forKeyedSubscript:", v23, v20);
        v28 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("group")));
        -[DLWLogger updateDictionary:](v23, "updateDictionary:", v28);
        objc_release(v28);
        if ( byte_100804E10 != 1 )
        {
LABEL_15:
          objc_release(v23);
          goto LABEL_16;
        }
        v24 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v29 = objc_retainAutoreleasedReturnValue(-[DLWLogger toString](v23, "toString"));
        -[DLWLogger log:format:](v24, "log:format:", 3, CFSTR("rule manager group add parameters %@"), v29);
        objc_release(v29);
LABEL_14:
        objc_release(v24);
        goto LABEL_15;
      }
      objc_msgSend(v21, "updateDictionary:", v25);
      objc_release(v26);
      if ( byte_100804E10 == 1 )
      {
        v23 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v24 = objc_retainAutoreleasedReturnValue(objc_msgSend(v21, "toString"));
        -[DLWLogger log:format:](v23, "log:format:", 3, CFSTR("rule manager group update parameters %@"), v24);
        goto LABEL_14;
      }
    }
LABEL_16:
    objc_msgSend(v7, "setPolicyGroups:", v18);
    v27 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "reloadLock"));
    dispatch_semaphore_signal(v27);
    objc_release(v27);
    objc_release(v22);
    objc_release(v21);
    objc_release(v20);
    goto LABEL_17;
  }
  if ( byte_100804E10 == 1 )
  {
    v16 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "fileName"));
    -[DLWLogger log:format:](v16, "log:format:", 3, CFSTR("rule manager group is not found %@ => %@"), v17, v3);
    objc_release(v17);
    objc_release(v16);
  }
  v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "reloadLock"));
  dispatch_semaphore_signal(v18);
LABEL_17:
  objc_release(v18);
  objc_release(v7);
  objc_release(v5);
  objc_release(v3);
}
