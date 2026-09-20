// -[DLWServerManager fetchWidgetServers:uuid:] @ 0x100074080
id __cdecl -[DLWServerManager fetchWidgetServers:uuid:](DLWServerManager *self, SEL a2, unsigned __int64 a3, id a4)
{
  id v6; // x22
  NSMutableArray *v7; // x20
  __int64 v8; // x1
  NSMutableArray *v9; // x24
  void *v10; // x21
  __int64 v11; // x1
  id v12; // x25
  void *v13; // x26
  id v14; // x25
  unsigned int v15; // w24
  id v16; // x25
  void *v17; // x19
  void *v18; // x23
  NSMutableArray *v19; // x28
  void *v20; // x0
  void *v21; // x26
  id v22; // x27
  __int64 v23; // x22
  void *i; // x19
  void *v25; // x25
  void *v26; // x24
  unsigned int v27; // w20
  void *v28; // x20
  unsigned int v29; // w24
  void *v30; // x23
  NSMutableArray *v31; // x28
  void *v32; // x0
  void *v33; // x26
  __int64 v34; // x22
  id v35; // x20
  void *j; // x19
  void *v37; // x25
  void *v38; // x0
  void *v39; // x20
  unsigned int v40; // w24
  void *v41; // x0
  unsigned __int64 v42; // x8
  unsigned __int64 v43; // x24
  NSMutableArray *v44; // x0
  unsigned int v46; // [xsp+4h] [xbp-20Ch]
  unsigned int v47; // [xsp+4h] [xbp-20Ch]
  void *v48; // [xsp+8h] [xbp-208h]
  void *v49; // [xsp+8h] [xbp-208h]
  unsigned __int64 v50; // [xsp+10h] [xbp-200h]
  unsigned __int64 v51; // [xsp+10h] [xbp-200h]
  NSMutableArray *v52; // [xsp+18h] [xbp-1F8h]
  NSMutableArray *v53; // [xsp+18h] [xbp-1F8h]
  id v54; // [xsp+20h] [xbp-1F0h]
  id v55; // [xsp+28h] [xbp-1E8h]
  id v56; // [xsp+28h] [xbp-1E8h]
  __int128 v57; // [xsp+30h] [xbp-1E0h] BYREF
  __int128 v58; // [xsp+40h] [xbp-1D0h]
  __int128 v59; // [xsp+50h] [xbp-1C0h]
  __int128 v60; // [xsp+60h] [xbp-1B0h]
  __int128 v61; // [xsp+70h] [xbp-1A0h] BYREF
  __int128 v62; // [xsp+80h] [xbp-190h]
  __int128 v63; // [xsp+90h] [xbp-180h]
  __int128 v64; // [xsp+A0h] [xbp-170h]
  _BYTE v65[128]; // [xsp+B0h] [xbp-160h] BYREF
  _BYTE v66[128]; // [xsp+130h] [xbp-E0h] BYREF

  v6 = objc_retain(a4);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWServerManager servers](self, "servers"));
  if ( (unsigned __int64)-[NSMutableArray count](v7, "count") <= 1 )
  {
    v9 = objc_retain(v7);
    goto LABEL_61;
  }
  v10 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableArray, v8);
  v54 = (id)objc_opt_new(&OBJC_CLASS___NSMutableArray, v11);
  v12 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
  v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "objectForKey:", CFSTR("DLWServerTodayDisplayedServerIds")));
  objc_release(v12);
  v14 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
  v15 = (unsigned int)objc_msgSend(v14, "boolForKey:", CFSTR("group.com.liguangming.TodayWidgetSortByPingValue"));
  objc_release(v14);
  v16 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
  v17 = objc_msgSend(v16, "integerForKey:", CFSTR("group.com.liguangming.TodayWidgetServerNumber"));
  objc_release(v16);
  if ( v6 )
  {
    if ( !v13 )
      goto LABEL_21;
  }
  else
  {
    v6 = objc_retain((id)qword_100801478);
    if ( !v13 )
      goto LABEL_21;
  }
  if ( objc_msgSend(v13, "count") )
  {
    v46 = v15;
    v48 = v17;
    v50 = a3;
    v18 = v13;
    v55 = v6;
    v63 = 0u;
    v64 = 0u;
    v61 = 0u;
    v62 = 0u;
    v52 = v7;
    v19 = objc_retain(v7);
    v20 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
            v19,
            "countByEnumeratingWithState:objects:count:",
            &v61,
            v66,
            16);
    if ( v20 )
    {
      v21 = v20;
      v22 = 0;
      v23 = *(_QWORD *)v62;
      do
      {
        for ( i = 0; i != v21; i = (char *)i + 1 )
        {
          if ( *(_QWORD *)v62 != v23 )
            objc_enumerationMutation(v19);
          v25 = *(void **)(*((_QWORD *)&v61 + 1) + 8LL * (_QWORD)i);
          if ( v22
            || (v26 = objc_retainAutoreleasedReturnValue(objc_msgSend(*(id *)(*((_QWORD *)&v61 + 1) + 8LL * (_QWORD)i), "uuid")),
                v27 = (unsigned int)objc_msgSend(v26, "isEqualToString:", v55),
                objc_release(v26),
                !v27) )
          {
            v28 = objc_retainAutoreleasedReturnValue(objc_msgSend(v25, "uuid"));
            v29 = (unsigned int)objc_msgSend(v18, "containsObject:", v28);
            objc_release(v28);
            if ( v29 )
              objc_msgSend(v10, "addObject:", v25);
          }
          else
          {
            v22 = objc_retain(v25);
          }
        }
        v21 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
                v19,
                "countByEnumeratingWithState:objects:count:",
                &v61,
                v66,
                16);
      }
      while ( v21 );
    }
    else
    {
      v22 = 0;
    }
    objc_release(v19);
    v6 = v55;
    v13 = v18;
    a3 = v50;
    v7 = v52;
    v17 = v48;
    v15 = v46;
    goto LABEL_24;
  }
LABEL_21:
  v22 = 0;
LABEL_24:
  if ( objc_msgSend(v10, "count") )
  {
    if ( v15 )
      goto LABEL_26;
LABEL_46:
    if ( !objc_msgSend(v13, "count") )
    {
      objc_msgSend(v10, "serversSortByWeight");
      objc_msgSend(v54, "serversSortByWeight");
      objc_msgSend(v10, "addObjectsFromArray:", v54);
    }
    goto LABEL_48;
  }
  if ( v22 )
    goto LABEL_59;
  v47 = v15;
  v49 = v17;
  v51 = a3;
  v30 = v13;
  v56 = v6;
  v59 = 0u;
  v60 = 0u;
  v57 = 0u;
  v58 = 0u;
  v53 = v7;
  v31 = objc_retain(v7);
  v32 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
          v31,
          "countByEnumeratingWithState:objects:count:",
          &v57,
          v65,
          16);
  if ( !v32 )
  {
    v22 = 0;
    goto LABEL_45;
  }
  v33 = v32;
  v22 = 0;
  v34 = *(_QWORD *)v58;
  v35 = v54;
  do
  {
    for ( j = 0; j != v33; j = (char *)j + 1 )
    {
      if ( *(_QWORD *)v58 != v34 )
        objc_enumerationMutation(v31);
      v37 = *(void **)(*((_QWORD *)&v57 + 1) + 8LL * (_QWORD)j);
      if ( ((unsigned int)objc_msgSend(v37, "isSubscribe") & 1) == 0 )
      {
        if ( (unsigned int)objc_msgSend(v37, "isSubscribeChild") )
        {
          v38 = v35;
        }
        else
        {
          if ( !v22 )
          {
            v39 = objc_retainAutoreleasedReturnValue(objc_msgSend(v37, "uuid"));
            v40 = (unsigned int)objc_msgSend(v39, "isEqualToString:", v56);
            v41 = v39;
            v35 = v54;
            objc_release(v41);
            if ( v40 )
            {
              v22 = objc_retain(v37);
              continue;
            }
          }
          v38 = v10;
        }
        objc_msgSend(v38, "addObject:", v37);
      }
    }
    v33 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
            v31,
            "countByEnumeratingWithState:objects:count:",
            &v57,
            v65,
            16);
  }
  while ( v33 );
LABEL_45:
  objc_release(v31);
  v6 = v56;
  v13 = v30;
  a3 = v51;
  v7 = v53;
  v17 = v49;
  if ( !v47 )
    goto LABEL_46;
LABEL_26:
  objc_msgSend(v10, "addObjectsFromArray:", v54);
  objc_msgSend(v10, "serversSortByPing");
LABEL_48:
  if ( v22 )
    objc_msgSend(v10, "insertObject:atIndex:", v22, 0);
  if ( (unsigned __int64)v17 >= a3 )
    v42 = a3;
  else
    v42 = (unsigned __int64)v17;
  if ( (__int64)v17 <= 0 )
    v43 = a3;
  else
    v43 = v42;
  if ( v43 && v43 < (unsigned __int64)objc_msgSend(v10, "count") )
  {
    v44 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "subarrayWithRange:", 0, v43));
    goto LABEL_60;
  }
LABEL_59:
  v44 = objc_retain(v10);
LABEL_60:
  v9 = v44;
  objc_release(v22);
  objc_release(v13);
  objc_release(v54);
  objc_release(v10);
LABEL_61:
  objc_release(v7);
  objc_release(v6);
  return objc_autoreleaseReturnValue(v9);
}
