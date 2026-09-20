// -[DLWRuleManager proxyNameAtIndex:host:group:] @ 0x100092880
id __cdecl -[DLWRuleManager proxyNameAtIndex:host:group:](DLWRuleManager *self, SEL a2, unsigned int a3, id a4, id *a5)
{
  id v8; // x19
  NSArray *v9; // x20
  NSUInteger v10; // x24
  __CFString *v11; // x20
  NSArray *v12; // x24
  __CFString *v13; // x23
  NSMutableDictionary *v14; // x24
  void *v15; // x25
  unsigned int v16; // w26
  NSMutableDictionary *v17; // x24
  void *v18; // x25
  id v19; // x0
  __CFString *v20; // x0
  __CFString *v21; // x0
  __CFString *v22; // x0
  __CFString *v23; // x24
  __CFString *v24; // x0
  __CFString *v25; // x0

  v8 = objc_retain(a4);
  if ( a3 == -1 )
  {
    v11 = CFSTR("PROXY");
  }
  else
  {
    v9 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager proxies](self, "proxies"));
    v10 = -[NSArray count](v9, "count");
    objc_release(v9);
    v11 = CFSTR("PROXY");
    if ( v10 > a3 )
    {
      v12 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager proxies](self, "proxies"));
      v13 = (__CFString *)objc_retainAutoreleasedReturnValue(-[NSArray objectAtIndexedSubscript:](v12, "objectAtIndexedSubscript:", a3));
      objc_release(v12);
      v14 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager policyGroups](self, "policyGroups"));
      v15 = -[NSMutableDictionary count](v14, "count");
      objc_release(v14);
      if ( v15 )
      {
        v16 = 6;
        while ( 1 )
        {
          v17 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager policyGroups](self, "policyGroups"));
          v18 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v17, "objectForKeyedSubscript:", v13));
          objc_release(v17);
          if ( !v18 )
            break;
          if ( a5 )
          {
            v19 = objc_retainAutorelease(v18);
            *a5 = v18;
            v20 = objc_retain(v13);
            v21 = objc_retainAutoreleasedReturnValue(objc_msgSend(v18, "policyWithHost:", v8));
          }
          else
          {
            v22 = objc_retain(v13);
            v21 = objc_retainAutoreleasedReturnValue(objc_msgSend(v18, "policy"));
          }
          v23 = v21;
          objc_release(v13);
          if ( !v23 || (unsigned int)-[__CFString isEqualToString:](v13, "isEqualToString:", v23) )
          {
            objc_release(v13);
            objc_release(v18);
            goto LABEL_17;
          }
          objc_release(v13);
          objc_release(v18);
          --v16;
          v13 = v23;
          if ( v16 <= 1 )
            goto LABEL_17;
        }
        v23 = v13;
LABEL_17:
        if ( v23 )
          v25 = v23;
        else
          v25 = CFSTR("PROXY");
        v24 = objc_retain(v25);
      }
      else
      {
        v24 = objc_retain(v13);
        v23 = v24;
      }
      v11 = v24;
      objc_release(v23);
    }
  }
  objc_release(v8);
  return objc_autoreleaseReturnValue(v11);
}
