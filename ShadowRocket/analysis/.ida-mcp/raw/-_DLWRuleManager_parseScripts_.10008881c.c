// -[DLWRuleManager parseScripts] @ 0x10008881c
void __cdecl -[DLWRuleManager parseScripts](DLWRuleManager *self, SEL a2)
{
  void *v3; // x19
  id v4; // x22
  NSDictionary *v5; // x21
  NSObject *v6; // x20
  void *v7; // x0
  void *v8; // x23
  __int64 v9; // x22
  void *i; // x27
  id v11; // x24
  void *v12; // x20
  void *v13; // x20
  DLWScriptItemGroup *v14; // x21
  __int64 v15; // x20
  void *v16; // x20
  __int64 v17; // x1
  void *v18; // x25
  id v19; // x20
  void *v20; // x23
  id v21; // x26
  void *v22; // x0
  void *v23; // x27
  __int64 v24; // x24
  void *j; // x19
  void *v26; // x20
  void *v27; // x28
  void *v28; // x21
  __int64 v29; // x1
  void *v30; // x25
  void *v31; // x22
  void *v32; // x20
  void *v33; // x0
  void *v34; // x26
  __int64 v35; // x24
  void *k; // x23
  void *v37; // x27
  void *v38; // x22
  void *v39; // x28
  DLWLogicalRule *v40; // x21
  void *v41; // x20
  void *v42; // x2
  void *v43; // [xsp+0h] [xbp-300h]
  void *v44; // [xsp+8h] [xbp-2F8h]
  DLWRuleManager *v45; // [xsp+10h] [xbp-2F0h]
  id v46; // [xsp+18h] [xbp-2E8h]
  id v47; // [xsp+20h] [xbp-2E0h]
  id v48; // [xsp+20h] [xbp-2E0h]
  id obj; // [xsp+28h] [xbp-2D8h]
  __int128 v50; // [xsp+30h] [xbp-2D0h] BYREF
  __int128 v51; // [xsp+40h] [xbp-2C0h]
  __int128 v52; // [xsp+50h] [xbp-2B0h]
  __int128 v53; // [xsp+60h] [xbp-2A0h]
  __int128 v54; // [xsp+70h] [xbp-290h] BYREF
  __int128 v55; // [xsp+80h] [xbp-280h]
  __int128 v56; // [xsp+90h] [xbp-270h]
  __int128 v57; // [xsp+A0h] [xbp-260h]
  __int128 v58; // [xsp+B0h] [xbp-250h] BYREF
  __int128 v59; // [xsp+C0h] [xbp-240h]
  __int128 v60; // [xsp+D0h] [xbp-230h]
  __int128 v61; // [xsp+E0h] [xbp-220h]
  _QWORD block[4]; // [xsp+F8h] [xbp-208h] BYREF
  id v63; // [xsp+118h] [xbp-1E8h]
  _BYTE v64[128]; // [xsp+120h] [xbp-1E0h] BYREF
  _BYTE v65[128]; // [xsp+1A0h] [xbp-160h] BYREF
  _BYTE v66[128]; // [xsp+220h] [xbp-E0h] BYREF

  v3 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableDictionary, a2);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager objectForKey:](self, "objectForKey:", CFSTR("scripts")));
  v45 = self;
  v5 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager scripts](self, "scripts"));
  if ( v5 )
  {
    v6 = objc_retainAutoreleasedReturnValue(dispatch_get_global_queue(-2, 0));
    block[0] = _NSConcreteStackBlock;
    block[1] = 3254779904LL;
    block[2] = sub_100088E40;
    block[3] = &unk_100718448;
    v63 = objc_retain(v5);
    dispatch_async(v6, block);
    objc_release(v6);
    objc_release(v63);
  }
  -[DLWRuleManager setWakeCronNextActive:](v45, "setWakeCronNextActive:", 0.0, v5);
  -[DLWRuleManager setWakeCronEvaluationPending:](v45, "setWakeCronEvaluationPending:", 0);
  -[DLWRuleManager setWakeCronGeneration:](
    v45,
    "setWakeCronGeneration:",
    (char *)-[DLWRuleManager wakeCronGeneration](v45, "wakeCronGeneration") + 1);
  -[DLWRuleManager setScripts:](v45, "setScripts:", v3);
  v60 = 0u;
  v61 = 0u;
  v58 = 0u;
  v59 = 0u;
  obj = objc_retain(v4);
  v7 = objc_msgSend(obj, "countByEnumeratingWithState:objects:count:", &v58, v66, 16);
  if ( v7 )
  {
    v8 = v7;
    v9 = *(_QWORD *)v59;
    do
    {
      for ( i = 0; i != v8; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v59 != v9 )
          objc_enumerationMutation(obj);
        v11 = objc_retainAutoreleasedReturnValue(
                +[DLWScriptItem fromDictionary:](
                  &OBJC_CLASS___DLWScriptItem,
                  "fromDictionary:",
                  *(_QWORD *)(*((_QWORD *)&v58 + 1) + 8LL * (_QWORD)i)));
        v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "type"));
        objc_release(v12);
        if ( v12 )
        {
          v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "type"));
          v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", v13));
          objc_release(v13);
          if ( !v14 )
          {
            if ( ((unsigned int)objc_msgSend(v11, "isHTTPRequest") & 1) != 0 )
              v15 = 1;
            else
              v15 = (__int64)objc_msgSend(v11, "isHTTPResponse");
            v14 = -[DLWScriptItemGroup initWithIsHTTP:](
                    objc_alloc(&OBJC_CLASS___DLWScriptItemGroup),
                    "initWithIsHTTP:",
                    v15);
            v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "type"));
            objc_msgSend(v3, "setObject:forKeyedSubscript:", v14, v16);
            objc_release(v16);
          }
          -[DLWScriptItemGroup addScript:](v14, "addScript:", v11);
          objc_release(v14);
        }
        objc_release(v11);
      }
      v8 = objc_msgSend(obj, "countByEnumeratingWithState:objects:count:", &v58, v66, 16);
    }
    while ( v8 );
  }
  objc_release(obj);
  v18 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableArray, v17);
  v46 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("rule")));
  v44 = v3;
  if ( objc_msgSend(v46, "count") )
  {
    v19 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager objectForKey:](v45, "objectForKey:", CFSTR("script-rules")));
    if ( objc_msgSend(v19, "count") )
    {
      v20 = v18;
      v56 = 0u;
      v57 = 0u;
      v54 = 0u;
      v55 = 0u;
      v47 = v19;
      v21 = objc_retain(v19);
      v22 = objc_msgSend(v21, "countByEnumeratingWithState:objects:count:", &v54, v65, 16);
      if ( v22 )
      {
        v23 = v22;
        v24 = *(_QWORD *)v55;
        do
        {
          for ( j = 0; j != v23; j = (char *)j + 1 )
          {
            if ( *(_QWORD *)v55 != v24 )
              objc_enumerationMutation(v21);
            v26 = *(void **)(*((_QWORD *)&v54 + 1) + 8LL * (_QWORD)j);
            v27 = objc_autoreleasePoolPush();
            v28 = objc_retainAutoreleasedReturnValue(objc_msgSend(v26, "firstObject"));
            v30 = objc_retainAutoreleasedReturnValue(objc_msgSend(v46, "objectForKeyedSubscript:", v28));
            if ( v30 )
            {
              v31 = (void *)objc_opt_new(&OBJC_CLASS___DLWLogicalRule, v29);
              objc_msgSend(v31, "setScript:", v30);
              v32 = objc_retainAutoreleasedReturnValue(objc_msgSend(v26, "lastObject"));
              objc_msgSend(v31, "setValue:", objc_msgSend(v32, "longLongValue"));
              objc_release(v32);
              objc_msgSend(v20, "addObject:", v31);
              objc_release(v31);
            }
            objc_release(v30);
            objc_release(v28);
            objc_autoreleasePoolPop(v27);
          }
          v23 = objc_msgSend(v21, "countByEnumeratingWithState:objects:count:", &v54, v65, 16);
        }
        while ( v23 );
      }
      objc_release(v21);
      v18 = v20;
      v19 = v47;
    }
    objc_release(v19);
  }
  v50 = 0u;
  v51 = 0u;
  v52 = 0u;
  v53 = 0u;
  v48 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager objectForKey:](v45, "objectForKey:", CFSTR("logical-rules")));
  v33 = objc_msgSend(v48, "countByEnumeratingWithState:objects:count:", &v50, v64, 16);
  if ( v33 )
  {
    v34 = v33;
    v35 = *(_QWORD *)v51;
    do
    {
      for ( k = 0; k != v34; k = (char *)k + 1 )
      {
        if ( *(_QWORD *)v51 != v35 )
          objc_enumerationMutation(v48);
        v37 = *(void **)(*((_QWORD *)&v50 + 1) + 8LL * (_QWORD)k);
        v38 = objc_retainAutoreleasedReturnValue(objc_msgSend(v37, "objectAtIndexedSubscript:", 0));
        v39 = objc_retainAutoreleasedReturnValue(objc_msgSend(v37, "objectAtIndexedSubscript:", 1));
        v40 = objc_retainAutoreleasedReturnValue(
                +[DLWLogicalRule ruleWithOperator:argument:](
                  &OBJC_CLASS___DLWLogicalRule,
                  "ruleWithOperator:argument:",
                  v38,
                  v39));
        objc_release(v39);
        objc_release(v38);
        if ( v40 )
        {
          v41 = objc_retainAutoreleasedReturnValue(objc_msgSend(v37, "objectAtIndexedSubscript:", 2));
          -[DLWLogicalRule setValue:](v40, "setValue:", objc_msgSend(v41, "longLongValue"));
          objc_release(v41);
          objc_msgSend(v18, "addObject:", v40);
        }
        objc_release(v40);
      }
      v34 = objc_msgSend(v48, "countByEnumeratingWithState:objects:count:", &v50, v64, 16);
    }
    while ( v34 );
  }
  if ( objc_msgSend(v18, "count") )
  {
    objc_msgSend(v18, "sortUsingComparator:", &stru_10071A148);
    v42 = v18;
  }
  else
  {
    v42 = 0;
  }
  -[DLWRuleManager setLogicalRules:](v45, "setLogicalRules:", v42);
  objc_release(v48);
  objc_release(v46);
  objc_release(v18);
  objc_release(v43);
  objc_release(obj);
  objc_release(v44);
}
