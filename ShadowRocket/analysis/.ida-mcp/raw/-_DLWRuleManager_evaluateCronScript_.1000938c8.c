// -[DLWRuleManager evaluateCronScript] @ 0x1000938c8
void __cdecl -[DLWRuleManager evaluateCronScript](DLWRuleManager *self, SEL a2)
{
  NSDictionary *v3; // x21
  id v4; // x19
  void *v5; // x20
  void *v6; // x0
  void *v7; // x21
  __int64 v8; // x22
  void *v9; // x23
  __int128 v10; // [xsp+0h] [xbp-100h] BYREF
  __int128 v11; // [xsp+10h] [xbp-F0h]
  __int128 v12; // [xsp+20h] [xbp-E0h]
  __int128 v13; // [xsp+30h] [xbp-D0h]
  _BYTE v14[128]; // [xsp+48h] [xbp-B8h] BYREF

  if ( -[DLWRuleManager scriptingEnable](self, "scriptingEnable") )
  {
    v3 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager scripts](self, "scripts"));
    v4 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v3, "objectForKeyedSubscript:", CFSTR("cron")));
    objc_release(v3);
    if ( v4 )
    {
      -[DLWRuleManager setWakeCronNextActive:](self, "setWakeCronNextActive:", 0.0);
      -[DLWRuleManager setWakeCronEvaluationPending:](self, "setWakeCronEvaluationPending:", 0);
      -[DLWRuleManager setWakeCronGeneration:](
        self,
        "setWakeCronGeneration:",
        (char *)-[DLWRuleManager wakeCronGeneration](self, "wakeCronGeneration") + 1);
      v12 = 0u;
      v13 = 0u;
      v10 = 0u;
      v11 = 0u;
      v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectEnumerator", 0));
      v6 = objc_msgSend(v5, "countByEnumeratingWithState:objects:count:", &v10, v14, 16);
      if ( v6 )
      {
        v7 = v6;
        v8 = *(_QWORD *)v11;
        do
        {
          v9 = 0;
          do
          {
            if ( *(_QWORD *)v11 != v8 )
              objc_enumerationMutation(v5);
            objc_msgSend(*(id *)(*((_QWORD *)&v10 + 1) + 8LL * (_QWORD)v9), "start");
            v9 = (char *)v9 + 1;
          }
          while ( v7 != v9 );
          v7 = objc_msgSend(v5, "countByEnumeratingWithState:objects:count:", &v10, v14, 16);
        }
        while ( v7 );
      }
      objc_release(v5);
    }
    objc_release(v4);
  }
}
