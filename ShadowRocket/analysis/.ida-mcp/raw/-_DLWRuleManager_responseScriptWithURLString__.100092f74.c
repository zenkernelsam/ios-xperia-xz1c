// -[DLWRuleManager responseScriptWithURLString:] @ 0x100092f74
id __cdecl -[DLWRuleManager responseScriptWithURLString:](DLWRuleManager *self, SEL a2, id a3)
{
  id v4; // x19
  NSDictionary *v5; // x21
  id v6; // x20
  void *v7; // x21
  id v8; // x22
  __int64 v9; // x24
  void *i; // x25
  void *v11; // x23
  __int128 v13; // [xsp+0h] [xbp-110h] BYREF
  __int128 v14; // [xsp+10h] [xbp-100h]
  __int128 v15; // [xsp+20h] [xbp-F0h]
  __int128 v16; // [xsp+30h] [xbp-E0h]
  _BYTE v17[128]; // [xsp+48h] [xbp-C8h] BYREF

  v4 = objc_retain(a3);
  if ( -[DLWRuleManager scriptingEnable](self, "scriptingEnable") )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager scripts](self, "scripts"));
    v6 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v5, "objectForKeyedSubscript:", CFSTR("http-response")));
    objc_release(v5);
    if ( v6 )
    {
      v15 = 0u;
      v16 = 0u;
      v13 = 0u;
      v14 = 0u;
      v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "objectEnumerator", 0));
      v8 = objc_msgSend(v7, "countByEnumeratingWithState:objects:count:", &v13, v17, 16);
      if ( v8 )
      {
        v9 = *(_QWORD *)v14;
        while ( 2 )
        {
          for ( i = 0; i != v8; i = (char *)i + 1 )
          {
            if ( *(_QWORD *)v14 != v9 )
              objc_enumerationMutation(v7);
            v11 = *(void **)(*((_QWORD *)&v13 + 1) + 8LL * (_QWORD)i);
            if ( ((unsigned int)objc_msgSend(v11, "matchWithURLString:", v4) & 1) != 0 )
            {
              v8 = objc_retain(v11);
              goto LABEL_14;
            }
          }
          v8 = objc_msgSend(v7, "countByEnumeratingWithState:objects:count:", &v13, v17, 16);
          if ( v8 )
            continue;
          break;
        }
      }
LABEL_14:
      objc_release(v7);
    }
    else
    {
      v8 = 0;
    }
    objc_release(v6);
  }
  else
  {
    v8 = 0;
  }
  objc_release(v4);
  return objc_autoreleaseReturnValue(v8);
}
