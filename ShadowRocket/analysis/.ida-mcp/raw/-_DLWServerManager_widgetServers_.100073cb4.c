// -[DLWServerManager widgetServers] @ 0x100073cb4
id __cdecl -[DLWServerManager widgetServers](DLWServerManager *self, SEL a2)
{
  id v3; // x19
  __int64 v4; // x1
  id v5; // x23
  void *v6; // x20
  __int64 v7; // x1
  void *v8; // x21
  id v9; // x23
  void *v10; // x24
  id v11; // x23
  unsigned int v12; // w27
  id v13; // x26
  __int64 v14; // x28
  __int64 v15; // x0
  id v16; // x26
  void *v17; // x0
  void *v18; // x27
  __int64 v19; // x23
  void *i; // x22
  __int64 v21; // x28
  NSMutableDictionary *v22; // x24
  void *v23; // x28
  id v24; // x25
  void *v25; // x0
  void *v26; // x26
  __int64 v27; // x23
  void *j; // x22
  void *v29; // x27
  void *v30; // x0
  id v31; // x0
  __int64 v33; // [xsp+8h] [xbp-1F8h]
  void *v34; // [xsp+10h] [xbp-1F0h]
  unsigned int v35; // [xsp+1Ch] [xbp-1E4h]
  unsigned int v36; // [xsp+1Ch] [xbp-1E4h]
  __int128 v37; // [xsp+20h] [xbp-1E0h] BYREF
  __int128 v38; // [xsp+30h] [xbp-1D0h]
  __int128 v39; // [xsp+40h] [xbp-1C0h]
  __int128 v40; // [xsp+50h] [xbp-1B0h]
  __int128 v41; // [xsp+60h] [xbp-1A0h] BYREF
  __int128 v42; // [xsp+70h] [xbp-190h]
  __int128 v43; // [xsp+80h] [xbp-180h]
  __int128 v44; // [xsp+90h] [xbp-170h]
  _BYTE v45[128]; // [xsp+A0h] [xbp-160h] BYREF
  _BYTE v46[128]; // [xsp+120h] [xbp-E0h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWServerManager all](self, "all"));
  if ( (unsigned __int64)objc_msgSend(v3, "count") <= 1 )
  {
    v5 = objc_retain(v3);
    goto LABEL_38;
  }
  v6 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableArray, v4);
  v8 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableArray, v7);
  v9 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
  v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "objectForKey:", CFSTR("DLWServerTodayDisplayedServerIds")));
  objc_release(v9);
  v11 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
  v12 = (unsigned int)objc_msgSend(v11, "boolForKey:", CFSTR("group.com.liguangming.TodayWidgetSortByPingValue"));
  objc_release(v11);
  v13 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
  v14 = (__int64)objc_msgSend(v13, "integerForKey:", CFSTR("group.com.liguangming.TodayWidgetServerNumber"));
  objc_release(v13);
  v15 = objc_opt_class(&OBJC_CLASS___NSArray);
  if ( (objc_opt_isKindOfClass(v10, v15) & 1) != 0 && objc_msgSend(v10, "count") )
  {
    v35 = v12;
    v33 = v14;
    v34 = v10;
    v43 = 0u;
    v44 = 0u;
    v41 = 0u;
    v42 = 0u;
    v16 = objc_retain(v10);
    v17 = objc_msgSend(v16, "countByEnumeratingWithState:objects:count:", &v41, v46, 16);
    if ( v17 )
    {
      v18 = v17;
      v19 = *(_QWORD *)v42;
      do
      {
        for ( i = 0; i != v18; i = (char *)i + 1 )
        {
          if ( *(_QWORD *)v42 != v19 )
            objc_enumerationMutation(v16);
          v21 = *(_QWORD *)(*((_QWORD *)&v41 + 1) + 8LL * (_QWORD)i);
          v22 = objc_retainAutoreleasedReturnValue(-[DLWServerManager serversTable](self, "serversTable"));
          v23 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v22, "objectForKeyedSubscript:", v21));
          objc_release(v22);
          if ( v23 )
            objc_msgSend(v6, "addObject:", v23);
          objc_release(v23);
        }
        v18 = objc_msgSend(v16, "countByEnumeratingWithState:objects:count:", &v41, v46, 16);
      }
      while ( v18 );
    }
    objc_release(v16);
    v14 = v33;
    v10 = v34;
    v12 = v35;
  }
  if ( !objc_msgSend(v6, "count") )
  {
    v36 = v12;
    v39 = 0u;
    v40 = 0u;
    v37 = 0u;
    v38 = 0u;
    v24 = objc_retain(v3);
    v25 = objc_msgSend(v24, "countByEnumeratingWithState:objects:count:", &v37, v45, 16);
    if ( v25 )
    {
      v26 = v25;
      v27 = *(_QWORD *)v38;
      do
      {
        for ( j = 0; j != v26; j = (char *)j + 1 )
        {
          if ( *(_QWORD *)v38 != v27 )
            objc_enumerationMutation(v24);
          v29 = *(void **)(*((_QWORD *)&v37 + 1) + 8LL * (_QWORD)j);
          if ( ((unsigned int)objc_msgSend(v29, "isSubscribe") & 1) == 0 )
          {
            if ( (unsigned int)objc_msgSend(v29, "isSubscribeChild") )
              v30 = v8;
            else
              v30 = v6;
            objc_msgSend(v30, "addObject:", v29);
          }
        }
        v26 = objc_msgSend(v24, "countByEnumeratingWithState:objects:count:", &v37, v45, 16);
      }
      while ( v26 );
    }
    objc_release(v24);
    if ( v36 )
      goto LABEL_17;
LABEL_31:
    if ( !objc_msgSend(v10, "count") )
    {
      objc_msgSend(v6, "serversSortByWeight");
      objc_msgSend(v8, "serversSortByWeight");
      objc_msgSend(v6, "addObjectsFromArray:", v8);
    }
    goto LABEL_33;
  }
  if ( !v12 )
    goto LABEL_31;
LABEL_17:
  objc_msgSend(v6, "addObjectsFromArray:", v8);
  objc_msgSend(v6, "serversSortByPing");
LABEL_33:
  if ( v14 < 1 || v14 >= (unsigned __int64)objc_msgSend(v6, "count") )
    v31 = objc_retain(v6);
  else
    v31 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "subarrayWithRange:", 0, v14));
  v5 = v31;
  objc_release(v10);
  objc_release(v8);
  objc_release(v6);
LABEL_38:
  objc_release(v3);
  return objc_autoreleaseReturnValue(v5);
}
