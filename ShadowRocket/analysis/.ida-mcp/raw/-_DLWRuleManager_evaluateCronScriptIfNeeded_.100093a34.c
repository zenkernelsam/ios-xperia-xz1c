// -[DLWRuleManager evaluateCronScriptIfNeeded] @ 0x100093a34
void __cdecl -[DLWRuleManager evaluateCronScriptIfNeeded](DLWRuleManager *self, SEL a2)
{
  NSDictionary *v3; // x20
  void *v4; // x19
  double v5; // d8
  double v6; // d0
  void *v7; // x21
  void *v8; // x20
  void *v9; // x21
  void *v10; // x23
  __int64 v11; // x26
  void *i; // x27
  void *v13; // x24
  id v14; // [xsp+8h] [xbp-1D8h]
  id v15; // [xsp+10h] [xbp-1D0h]
  id obj; // [xsp+18h] [xbp-1C8h]
  _QWORD v17[6]; // [xsp+20h] [xbp-1C0h] BYREF
  id v18[2]; // [xsp+50h] [xbp-190h] BYREF
  __int128 v19; // [xsp+60h] [xbp-180h] BYREF
  __int128 v20; // [xsp+70h] [xbp-170h]
  __int128 v21; // [xsp+80h] [xbp-160h]
  __int128 v22; // [xsp+90h] [xbp-150h]
  id location; // [xsp+A8h] [xbp-138h] BYREF
  _QWORD v24[4]; // [xsp+B0h] [xbp-130h] BYREF
  _QWORD v25[4]; // [xsp+D0h] [xbp-110h] BYREF
  _BYTE v26[128]; // [xsp+F0h] [xbp-F0h] BYREF

  if ( -[DLWRuleManager scriptingEnable](self, "scriptingEnable") )
  {
    v3 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager scripts](self, "scripts"));
    v15 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v3, "objectForKeyedSubscript:", CFSTR("cron")));
    objc_release(v3);
    v4 = v15;
    if ( v15 )
    {
      if ( !-[DLWRuleManager wakeCronEvaluationPending](self, "wakeCronEvaluationPending") )
      {
        v5 = (double)time(0);
        -[DLWRuleManager wakeCronNextActive](self, "wakeCronNextActive");
        if ( v6 <= v5 + 5.0 )
        {
          v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v15, "objectEnumerator"));
          v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "allObjects"));
          objc_release(v7);
          v8 = v14;
          if ( objc_msgSend(v14, "count") )
          {
            -[DLWRuleManager setWakeCronEvaluationPending:](self, "setWakeCronEvaluationPending:", 1);
            v9 = -[DLWRuleManager wakeCronGeneration](self, "wakeCronGeneration");
            v25[0] = 0;
            v25[1] = v25;
            v25[2] = 0x2020000000LL;
            v25[3] = objc_msgSend(v14, "count");
            v24[0] = 0;
            v24[1] = v24;
            v24[2] = 0x2020000000LL;
            v24[3] = 0;
            objc_initWeak(&location, self);
            v21 = 0u;
            v22 = 0u;
            v19 = 0u;
            v20 = 0u;
            obj = objc_retain(v14);
            v10 = objc_msgSend(obj, "countByEnumeratingWithState:objects:count:", &v19, v26, 16);
            if ( v10 )
            {
              v11 = *(_QWORD *)v20;
              do
              {
                for ( i = 0; i != v10; i = (char *)i + 1 )
                {
                  if ( *(_QWORD *)v20 != v11 )
                    objc_enumerationMutation(obj);
                  v13 = *(void **)(*((_QWORD *)&v19 + 1) + 8LL * (_QWORD)i);
                  v17[0] = _NSConcreteStackBlock;
                  v17[1] = 3254779904LL;
                  v17[2] = sub_100093D30;
                  v17[3] = &unk_10071A398;
                  objc_copyWeak(v18, &location);
                  v18[1] = v9;
                  v17[4] = v24;
                  v17[5] = v25;
                  objc_msgSend(v13, "startAfterWakeWithBlock:", v17);
                  objc_destroyWeak(v18);
                }
                v10 = objc_msgSend(obj, "countByEnumeratingWithState:objects:count:", &v19, v26, 16);
              }
              while ( v10 );
            }
            objc_release(obj);
            objc_destroyWeak(&location);
            _Block_object_dispose(v24, 8);
            _Block_object_dispose(v25, 8);
            v8 = v14;
          }
          else
          {
            -[DLWRuleManager setWakeCronNextActive:](self, "setWakeCronNextActive:", 0.0);
          }
          objc_release(v8);
          v4 = v15;
        }
      }
    }
    objc_release(v4);
  }
}
