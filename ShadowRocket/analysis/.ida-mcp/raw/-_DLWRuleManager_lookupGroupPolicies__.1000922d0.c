// -[DLWRuleManager lookupGroupPolicies:] @ 0x1000922d0
id __cdecl -[DLWRuleManager lookupGroupPolicies:](DLWRuleManager *self, SEL a2, id a3)
{
  id v4; // x19
  NSMutableDictionary *v5; // x21
  void *v6; // x22
  __int64 v7; // x1
  id v8; // x21
  id v9; // x22
  void *v10; // x0
  void *v11; // x23
  __int64 v12; // x27
  void *v13; // x28
  id v14; // x24
  unsigned int v15; // w19
  NSMutableDictionary *v16; // x25
  void *v17; // x26
  void *v18; // x25
  id v20; // [xsp+8h] [xbp-128h]
  __int128 v21; // [xsp+10h] [xbp-120h] BYREF
  __int128 v22; // [xsp+20h] [xbp-110h]
  __int128 v23; // [xsp+30h] [xbp-100h]
  __int128 v24; // [xsp+40h] [xbp-F0h]
  _BYTE v25[128]; // [xsp+50h] [xbp-E0h] BYREF

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager policyGroups](self, "policyGroups"));
  v6 = -[NSMutableDictionary count](v5, "count");
  objc_release(v5);
  if ( v6 )
  {
    v8 = (id)objc_opt_new(&OBJC_CLASS___NSMutableArray, v7);
    v21 = 0u;
    v22 = 0u;
    v23 = 0u;
    v24 = 0u;
    v20 = v4;
    v9 = objc_retain(v4);
    v10 = objc_msgSend(v9, "countByEnumeratingWithState:objects:count:", &v21, v25, 16);
    if ( v10 )
    {
      v11 = v10;
      v12 = *(_QWORD *)v22;
      do
      {
        v13 = 0;
        do
        {
          if ( *(_QWORD *)v22 != v12 )
            objc_enumerationMutation(v9);
          v14 = objc_retain(*(id *)(*((_QWORD *)&v21 + 1) + 8LL * (_QWORD)v13));
          v15 = 6;
          while ( 1 )
          {
            v16 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager policyGroups](self, "policyGroups"));
            v17 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v16, "objectForKeyedSubscript:", v14));
            objc_release(v16);
            if ( !v17 )
              break;
            v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v17, "policy"));
            objc_release(v14);
            objc_release(v17);
            if ( !v18 )
              goto LABEL_14;
            --v15;
            v14 = v18;
            if ( v15 <= 1 )
              goto LABEL_13;
          }
          v18 = v14;
          if ( !v14 )
            goto LABEL_14;
LABEL_13:
          objc_msgSend(v8, "addObject:", v18);
          objc_release(v18);
LABEL_14:
          v13 = (char *)v13 + 1;
        }
        while ( v13 != v11 );
        v11 = objc_msgSend(v9, "countByEnumeratingWithState:objects:count:", &v21, v25, 16);
      }
      while ( v11 );
    }
    objc_release(v9);
    v4 = v20;
  }
  else
  {
    v8 = objc_retain(__NSArray0__);
  }
  objc_release(v4);
  return objc_autoreleaseReturnValue(v8);
}
