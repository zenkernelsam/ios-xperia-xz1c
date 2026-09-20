// -[DLWRuleManager ruleOfDomain:] @ 0x1000908a8
id __cdecl -[DLWRuleManager ruleOfDomain:](DLWRuleManager *self, SEL a2, id a3)
{
  id v4; // x19
  id v5; // x20
  DLWTrieRule *v6; // x20
  void *v7; // x22
  id v8; // x21
  id v9; // x0
  NSArray *v10; // x23
  void *v11; // x0
  void *v12; // x24
  __int64 v13; // x28
  __int64 v14; // x21
  void *v15; // x26
  void *v16; // x25
  void *v17; // x26
  void *v18; // x24
  id v20; // [xsp+8h] [xbp-138h]
  __int128 v21; // [xsp+10h] [xbp-130h] BYREF
  __int128 v22; // [xsp+20h] [xbp-120h]
  __int128 v23; // [xsp+30h] [xbp-110h]
  __int128 v24; // [xsp+40h] [xbp-100h]
  id v25; // [xsp+58h] [xbp-E8h] BYREF
  _BYTE v26[128]; // [xsp+60h] [xbp-E0h] BYREF

  v4 = objc_retain(a3);
  if ( ((unsigned int)objc_msgSend(v4, "hasSuffix:", CFSTR(".local")) & 1) != 0
    || (unsigned int)objc_msgSend(v4, "hasSuffix:", CFSTR(".local.")) )
  {
    v5 = -[DLWRuleManager newRuleResult](self, "newRuleResult");
    objc_msgSend(v5, "setValue:", 66);
    objc_msgSend(v5, "setQuery:", CFSTR("local"));
  }
  else
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager trieRule](self, "trieRule"));
    v25 = 0;
    v7 = -[DLWTrieRule lookup:range:](v6, "lookup:range:", v4, &v25);
    v8 = objc_retain(v25);
    objc_release(v6);
    v9 = -[DLWRuleManager newRuleResult](self, "newRuleResult");
    v5 = v9;
    v20 = v8;
    if ( v7 )
      objc_msgSend(v9, "setQuery:", v8);
    else
      v7 = -[DLWRuleManager finalValue](self, "finalValue");
    objc_msgSend(v5, "setFlags:", (unsigned int)objc_msgSend(v5, "flags") | 2);
    v23 = 0u;
    v24 = 0u;
    v21 = 0u;
    v22 = 0u;
    v10 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager domainWildcards](self, "domainWildcards"));
    v11 = -[NSArray countByEnumeratingWithState:objects:count:](
            v10,
            "countByEnumeratingWithState:objects:count:",
            &v21,
            v26,
            16);
    if ( v11 )
    {
      v12 = v11;
      v13 = *(_QWORD *)v22;
LABEL_9:
      v14 = 0;
      while ( 1 )
      {
        if ( *(_QWORD *)v22 != v13 )
          objc_enumerationMutation(v10);
        v15 = *(void **)(*((_QWORD *)&v21 + 1) + 8 * v14);
        v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v15, "firstObject"));
        if ( (unsigned int)sub_100090B50(
                             objc_msgSend(objc_retainAutorelease(v16), "UTF8String"),
                             objc_msgSend(objc_retainAutorelease(v4), "UTF8String")) )
          break;
        objc_release(v16);
        if ( v12 == (void *)++v14 )
        {
          v12 = -[NSArray countByEnumeratingWithState:objects:count:](
                  v10,
                  "countByEnumeratingWithState:objects:count:",
                  &v21,
                  v26,
                  16);
          if ( v12 )
            goto LABEL_9;
          goto LABEL_19;
        }
      }
      v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v15, "lastObject"));
      v18 = objc_msgSend(v17, "longLongValue");
      objc_release(v17);
      if ( WORD1(v18) < (unsigned int)v7 >> 16 )
      {
        objc_msgSend(v5, "setValue:", v18);
        objc_msgSend(v5, "setQuery:", v16);
        objc_release(v16);
        objc_release(v10);
        goto LABEL_20;
      }
      objc_release(v16);
    }
LABEL_19:
    objc_release(v10);
    objc_msgSend(v5, "setValue:", v7);
LABEL_20:
    objc_release(v20);
  }
  objc_release(v4);
  return objc_autoreleaseReturnValue(v5);
}
