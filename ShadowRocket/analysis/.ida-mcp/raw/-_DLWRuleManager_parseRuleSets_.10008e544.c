// -[DLWRuleManager parseRuleSets] @ 0x10008e544
void __cdecl -[DLWRuleManager parseRuleSets](DLWRuleManager *self, SEL a2)
{
  id v2; // x19
  __int64 v3; // x0
  id v4; // x20
  void *v5; // x0
  void *v6; // x22
  __int64 v7; // x19
  void *i; // x24
  void *v9; // x28
  void *v10; // x0
  void *v11; // x26
  DLWLogger *v12; // x27
  void *v13; // x28
  __int64 v14; // [xsp+8h] [xbp-138h]
  id v15; // [xsp+18h] [xbp-128h]
  __int128 v16; // [xsp+20h] [xbp-120h] BYREF
  __int128 v17; // [xsp+30h] [xbp-110h]
  __int128 v18; // [xsp+40h] [xbp-100h]
  __int128 v19; // [xsp+50h] [xbp-F0h]
  _BYTE v20[128]; // [xsp+60h] [xbp-E0h] BYREF

  v2 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager objectForKey:](self, "objectForKey:", CFSTR("rule-set-url-result")));
  if ( v2 )
  {
    v3 = objc_opt_class(&OBJC_CLASS___NSArray);
    if ( (objc_opt_isKindOfClass(v2, v3) & 1) != 0 )
    {
      if ( objc_msgSend(v2, "count") )
      {
        v18 = 0u;
        v19 = 0u;
        v16 = 0u;
        v17 = 0u;
        v15 = v2;
        v4 = objc_retain(v2);
        v5 = objc_msgSend(v4, "countByEnumeratingWithState:objects:count:", &v16, v20, 16);
        if ( !v5 )
          goto LABEL_18;
        v6 = v5;
        v7 = *(_QWORD *)v17;
        while ( 1 )
        {
          for ( i = 0; i != v6; i = (char *)i + 1 )
          {
            if ( *(_QWORD *)v17 != v7 )
              objc_enumerationMutation(v4);
            v9 = *(void **)(*((_QWORD *)&v16 + 1) + 8LL * (_QWORD)i);
            v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "objectForKeyedSubscript:", CFSTR("error")));
            v11 = v10;
            if ( v10 && objc_msgSend(v10, "length") )
            {
              if ( byte_100804E10 != 1 )
                goto LABEL_16;
              v12 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
              v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "objectForKeyedSubscript:", CFSTR("url")));
              -[DLWLogger log:format:](
                v12,
                "log:format:",
                3,
                CFSTR("rule manager rule-set url %@ => error => %@"),
                v13,
                v11);
            }
            else
            {
              if ( byte_100804E10 != 1 )
                goto LABEL_16;
              v12 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
              v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "objectForKeyedSubscript:", CFSTR("url")));
              -[DLWLogger log:format:](
                v12,
                "log:format:",
                3,
                CFSTR("rule manager rule-set url %@ => success"),
                v13,
                v14);
            }
            objc_release(v13);
            objc_release(v12);
LABEL_16:
            objc_release(v11);
          }
          v6 = objc_msgSend(v4, "countByEnumeratingWithState:objects:count:", &v16, v20, 16);
          if ( !v6 )
          {
LABEL_18:
            objc_release(v4);
            v2 = v15;
            break;
          }
        }
      }
    }
  }
  objc_release(v2);
}
