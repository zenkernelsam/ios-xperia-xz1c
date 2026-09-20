// -[DLWRuleManager lookupMatchedPolicy:group:] @ 0x10009216c
id __cdecl -[DLWRuleManager lookupMatchedPolicy:group:](DLWRuleManager *self, SEL a2, id a3, id *a4)
{
  id v6; // x19
  void *v7; // x22
  unsigned int v8; // w23
  __CFString *v9; // x22
  NSMutableDictionary *v10; // x22
  void *v11; // x23
  __CFString *v12; // x0
  int v13; // w26
  __CFString *v14; // x24
  NSMutableDictionary *v15; // x23
  void *v16; // x25
  __CFString *v17; // x23
  id v18; // x0
  bool v19; // cf
  __CFString *v20; // x0

  v6 = objc_retain(a3);
  v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "uppercaseString"));
  v8 = (unsigned int)objc_msgSend(v7, "isEqualToString:", CFSTR("TAILSCALE"));
  objc_release(v7);
  if ( v8 )
  {
    if ( a4 )
      *a4 = 0;
    v9 = CFSTR("TAILSCALE");
  }
  else
  {
    v10 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager policyGroups](self, "policyGroups"));
    v11 = -[NSMutableDictionary count](v10, "count");
    objc_release(v10);
    v12 = (__CFString *)objc_retain(v6);
    v9 = v12;
    if ( v11 )
    {
      v13 = 5;
      v14 = v12;
      while ( 1 )
      {
        v15 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager policyGroups](self, "policyGroups"));
        v16 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v15, "objectForKeyedSubscript:", v14));
        objc_release(v15);
        if ( !v16 )
          break;
        v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v16, "policy"));
        objc_release(v14);
        if ( a4 )
        {
          v18 = objc_retainAutorelease(v16);
          *a4 = v16;
        }
        objc_release(v16);
        v19 = v13-- != 0;
        if ( v17 )
        {
          v14 = v17;
          if ( v13 != 0 && v19 )
            continue;
        }
        goto LABEL_14;
      }
      v17 = v14;
LABEL_14:
      if ( v17 )
        v20 = v17;
      else
        v20 = v9;
      v9 = objc_retain(v20);
      objc_release(v17);
    }
  }
  objc_release(v6);
  return objc_autoreleaseReturnValue(v9);
}
