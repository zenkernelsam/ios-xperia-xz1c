// -[DLWRuleManager ruleOfUserAgent:] @ 0x100091150
id __cdecl -[DLWRuleManager ruleOfUserAgent:](DLWRuleManager *self, SEL a2, id a3)
{
  id v4; // x20
  id v5; // x19
  NSArray *v6; // x21
  void *v7; // x0
  void *v8; // x23
  __int64 v9; // x27
  void *i; // x28
  void *v11; // x25
  void *v12; // x24
  void *v13; // x22
  void *v14; // x23
  __int128 v16; // [xsp+0h] [xbp-120h] BYREF
  __int128 v17; // [xsp+10h] [xbp-110h]
  __int128 v18; // [xsp+20h] [xbp-100h]
  __int128 v19; // [xsp+30h] [xbp-F0h]
  _BYTE v20[128]; // [xsp+40h] [xbp-E0h] BYREF

  v4 = objc_retain(a3);
  v5 = -[DLWRuleManager newRuleResult](self, "newRuleResult");
  v16 = 0u;
  v17 = 0u;
  v18 = 0u;
  v19 = 0u;
  v6 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager userAgents](self, "userAgents", 0));
  v7 = -[NSArray countByEnumeratingWithState:objects:count:](
         v6,
         "countByEnumeratingWithState:objects:count:",
         &v16,
         v20,
         16);
  if ( v7 )
  {
    v8 = v7;
    v9 = *(_QWORD *)v17;
    while ( 2 )
    {
      for ( i = 0; i != v8; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v17 != v9 )
          objc_enumerationMutation(v6);
        v11 = *(void **)(*((_QWORD *)&v16 + 1) + 8LL * (_QWORD)i);
        v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "firstObject"));
        if ( (sub_100090B50(
                objc_msgSend(objc_retainAutorelease(v12), "UTF8String"),
                objc_msgSend(objc_retainAutorelease(v4), "UTF8String"))
            & 1) != 0 )
        {
          v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "lastObject"));
          v14 = objc_msgSend(v13, "longLongValue");
          objc_release(v13);
          objc_msgSend(v5, "setValue:", v14);
          objc_msgSend(v5, "setQuery:", v12);
          objc_release(v12);
          objc_release(v6);
          goto LABEL_11;
        }
        objc_release(v12);
      }
      v8 = -[NSArray countByEnumeratingWithState:objects:count:](
             v6,
             "countByEnumeratingWithState:objects:count:",
             &v16,
             v20,
             16);
      if ( v8 )
        continue;
      break;
    }
  }
  objc_release(v6);
  objc_msgSend(v5, "setValue:", -[DLWRuleManager finalValue](self, "finalValue"));
  objc_msgSend(v5, "setQuery:", v4);
LABEL_11:
  objc_release(v4);
  return objc_autoreleaseReturnValue(v5);
}
