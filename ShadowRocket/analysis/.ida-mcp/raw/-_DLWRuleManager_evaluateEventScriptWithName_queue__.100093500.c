// -[DLWRuleManager evaluateEventScriptWithName:queue:] @ 0x100093500
void __cdecl -[DLWRuleManager evaluateEventScriptWithName:queue:](DLWRuleManager *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x20
  NSDictionary *v8; // x22
  id v9; // x21
  void *v10; // x22
  void *v11; // x0
  void *v12; // x24
  __int64 v13; // x28
  void *i; // x21
  void *v15; // x25
  void *v16; // x26
  unsigned int v17; // w27
  DLWScriptMessage *v18; // x26
  id v19; // x0
  void *v20; // [xsp+8h] [xbp-128h]
  __int128 v21; // [xsp+10h] [xbp-120h] BYREF
  __int128 v22; // [xsp+20h] [xbp-110h]
  __int128 v23; // [xsp+30h] [xbp-100h]
  __int128 v24; // [xsp+40h] [xbp-F0h]
  _BYTE v25[128]; // [xsp+50h] [xbp-E0h] BYREF

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  if ( -[DLWRuleManager scriptingEnable](self, "scriptingEnable") )
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager scripts](self, "scripts"));
    v9 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v8, "objectForKeyedSubscript:", CFSTR("event")));
    objc_release(v8);
    if ( v9 )
    {
      v23 = 0u;
      v24 = 0u;
      v21 = 0u;
      v22 = 0u;
      v20 = v9;
      v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "objectEnumerator"));
      v11 = objc_msgSend(v10, "countByEnumeratingWithState:objects:count:", &v21, v25, 16);
      if ( v11 )
      {
        v12 = v11;
        v13 = *(_QWORD *)v22;
        do
        {
          for ( i = 0; i != v12; i = (char *)i + 1 )
          {
            if ( *(_QWORD *)v22 != v13 )
              objc_enumerationMutation(v10);
            v15 = *(void **)(*((_QWORD *)&v21 + 1) + 8LL * (_QWORD)i);
            v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v15, "eventName"));
            v17 = (unsigned int)objc_msgSend(v16, "isEqualToString:", v6);
            objc_release(v16);
            if ( v17 )
            {
              v18 = objc_retainAutoreleasedReturnValue(+[DLWScriptMessage messageWithName:](&OBJC_CLASS___DLWScriptMessage, "messageWithName:", v6));
              v19 = objc_unsafeClaimAutoreleasedReturnValue(objc_msgSend(v15, "evaluateWithQueue:request:done:", v7, v18, &stru_10071A378));
              objc_release(v18);
            }
          }
          v12 = objc_msgSend(v10, "countByEnumeratingWithState:objects:count:", &v21, v25, 16);
        }
        while ( v12 );
      }
      objc_release(v10);
      v9 = v20;
    }
    objc_release(v9);
  }
  objc_release(v7);
  objc_release(v6);
}
