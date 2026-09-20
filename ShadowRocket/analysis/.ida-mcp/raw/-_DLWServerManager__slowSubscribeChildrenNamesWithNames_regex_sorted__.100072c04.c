// -[DLWServerManager _slowSubscribeChildrenNamesWithNames:regex:sorted:] @ 0x100072c04
id __cdecl -[DLWServerManager _slowSubscribeChildrenNamesWithNames:regex:sorted:](
        DLWServerManager *self,
        SEL a2,
        id a3,
        id a4,
        bool a5)
{
  id v8; // x21
  id v9; // x20
  __int64 v10; // x1
  void *v11; // x23
  __int64 v12; // x1
  id v13; // x26
  void *v14; // x0
  void *v15; // x27
  __int64 v16; // x21
  void *i; // x22
  void *v18; // x19
  NSMutableDictionary *v19; // x20
  void *v20; // x28
  void *v21; // x19
  void *v22; // x23
  DLWServerIndexManager *v23; // x28
  id v24; // x20
  NSMutableDictionary *v25; // x26
  void *v26; // x19
  __int64 v27; // x1
  void *v28; // x28
  void *v29; // x24
  NSMutableArray *v30; // x25
  void *v31; // x0
  void *v32; // x26
  __int64 v33; // x21
  void *j; // x22
  void *v35; // x19
  void *v36; // x20
  int v37; // w27
  id v38; // x23
  void *v39; // x0
  void *v40; // x24
  __int64 v41; // x21
  void *k; // x22
  void *v43; // x20
  void *v44; // x19
  void *v45; // x0
  void *v46; // x20
  id v48; // [xsp+8h] [xbp-2C8h]
  id v49; // [xsp+10h] [xbp-2C0h]
  id v50; // [xsp+18h] [xbp-2B8h]
  DLWServerManager *v51; // [xsp+20h] [xbp-2B0h]
  id obj; // [xsp+28h] [xbp-2A8h]
  __int128 v53; // [xsp+30h] [xbp-2A0h] BYREF
  __int128 v54; // [xsp+40h] [xbp-290h]
  __int128 v55; // [xsp+50h] [xbp-280h]
  __int128 v56; // [xsp+60h] [xbp-270h]
  __int128 v57; // [xsp+70h] [xbp-260h] BYREF
  __int128 v58; // [xsp+80h] [xbp-250h]
  __int128 v59; // [xsp+90h] [xbp-240h]
  __int128 v60; // [xsp+A0h] [xbp-230h]
  __int128 v61; // [xsp+B0h] [xbp-220h] BYREF
  __int128 v62; // [xsp+C0h] [xbp-210h]
  __int128 v63; // [xsp+D0h] [xbp-200h]
  __int128 v64; // [xsp+E0h] [xbp-1F0h]
  _BYTE v65[128]; // [xsp+F0h] [xbp-1E0h] BYREF
  _BYTE v66[128]; // [xsp+170h] [xbp-160h] BYREF
  _BYTE v67[128]; // [xsp+1F0h] [xbp-E0h] BYREF

  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  os_unfair_lock_lock(&self->_lock);
  if ( a5 )
  {
    v51 = self;
    v49 = v9;
    v11 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableSet, v10);
    v13 = (id)objc_opt_new(&OBJC_CLASS___NSMutableArray, v12);
    v61 = 0u;
    v62 = 0u;
    v63 = 0u;
    v64 = 0u;
    v48 = v8;
    obj = objc_retain(v8);
    v14 = objc_msgSend(obj, "countByEnumeratingWithState:objects:count:", &v61, v67, 16);
    v50 = v11;
    if ( v14 )
    {
      v15 = v14;
      v16 = *(_QWORD *)v62;
      do
      {
        for ( i = 0; i != v15; i = (char *)i + 1 )
        {
          if ( *(_QWORD *)v62 != v16 )
            objc_enumerationMutation(obj);
          v18 = *(void **)(*((_QWORD *)&v61 + 1) + 8LL * (_QWORD)i);
          if ( (unsigned int)objc_msgSend(v18, "isEqualToString:", CFSTR("LOCAL-SERVERS")) )
          {
            objc_msgSend(v11, "addObject:", &stru_100735290);
          }
          else
          {
            v19 = objc_retainAutoreleasedReturnValue(-[DLWServerManager serversTable](v51, "serversTable"));
            v20 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v19, "objectForKeyedSubscript:", v18));
            objc_release(v19);
            if ( v20 )
            {
              if ( (unsigned int)objc_msgSend(v20, "isSubscribe") )
              {
                v21 = objc_retainAutoreleasedReturnValue(objc_msgSend(v20, "host"));
                objc_msgSend(v11, "addObject:", v21);
                objc_release(v21);
              }
              else
              {
                objc_msgSend(v13, "addObject:", v18);
              }
            }
            else
            {
              v22 = v13;
              v23 = objc_retainAutoreleasedReturnValue(-[DLWServerManager indexManager](v51, "indexManager"));
              v24 = objc_retainAutoreleasedReturnValue(-[DLWServerIndexManager uuidForTitle:](v23, "uuidForTitle:", v18));
              objc_release(v23);
              v25 = objc_retainAutoreleasedReturnValue(-[DLWServerManager serversTable](v51, "serversTable"));
              v20 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v25, "objectForKeyedSubscript:", v24));
              objc_release(v25);
              if ( v20 && (unsigned int)objc_msgSend(v20, "isSubscribe") )
              {
                v26 = objc_retainAutoreleasedReturnValue(objc_msgSend(v20, "host"));
                objc_msgSend(v50, "addObject:", v26);
                objc_release(v26);
                v13 = v22;
              }
              else
              {
                v13 = v22;
                objc_msgSend(v22, "addObject:", v18);
              }
              objc_release(v24);
              v11 = v50;
            }
            objc_release(v20);
          }
        }
        v15 = objc_msgSend(obj, "countByEnumeratingWithState:objects:count:", &v61, v67, 16);
      }
      while ( v15 );
    }
    objc_release(obj);
    if ( objc_msgSend(v11, "count") )
    {
      v28 = v13;
      v29 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableArray, v27);
      v57 = 0u;
      v58 = 0u;
      v59 = 0u;
      v60 = 0u;
      v30 = objc_retainAutoreleasedReturnValue(-[DLWServerManager servers](v51, "servers"));
      v31 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
              v30,
              "countByEnumeratingWithState:objects:count:",
              &v57,
              v66,
              16);
      if ( v31 )
      {
        v32 = v31;
        v33 = *(_QWORD *)v58;
        do
        {
          for ( j = 0; j != v32; j = (char *)j + 1 )
          {
            if ( *(_QWORD *)v58 != v33 )
              objc_enumerationMutation(v30);
            v35 = *(void **)(*((_QWORD *)&v57 + 1) + 8LL * (_QWORD)j);
            if ( ((unsigned int)objc_msgSend(v35, "isSubscribe") & 1) == 0 )
            {
              v36 = objc_retainAutoreleasedReturnValue(objc_msgSend(v35, "data"));
              if ( ((unsigned int)objc_msgSend(v11, "containsObject:", v36) & 1) != 0 )
              {
                v37 = sub_1000726E4((int)v35, v49);
                objc_release(v36);
                if ( v37 )
                  objc_msgSend(v29, "addObject:", v35);
              }
              else
              {
                objc_release(v36);
              }
            }
          }
          v32 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
                  v30,
                  "countByEnumeratingWithState:objects:count:",
                  &v57,
                  v66,
                  16);
        }
        while ( v32 );
      }
      objc_release(v30);
      os_unfair_lock_unlock(&v51->_lock);
      objc_msgSend(v29, "serversSortByPing");
      v55 = 0u;
      v56 = 0u;
      v53 = 0u;
      v54 = 0u;
      v38 = objc_retain(v29);
      v39 = objc_msgSend(v38, "countByEnumeratingWithState:objects:count:", &v53, v65, 16);
      v13 = v28;
      if ( v39 )
      {
        v40 = v39;
        v41 = *(_QWORD *)v54;
        do
        {
          for ( k = 0; k != v40; k = (char *)k + 1 )
          {
            if ( *(_QWORD *)v54 != v41 )
              objc_enumerationMutation(v38);
            v43 = *(void **)(*((_QWORD *)&v53 + 1) + 8LL * (_QWORD)k);
            v44 = objc_retainAutoreleasedReturnValue(objc_msgSend(v43, "title"));
            if ( objc_msgSend(v44, "length") )
              v45 = objc_retainAutoreleasedReturnValue(objc_msgSend(v44, "uppercaseString"));
            else
              v45 = objc_retainAutoreleasedReturnValue(objc_msgSend(v43, "uuid"));
            v46 = v45;
            objc_msgSend(v28, "addObject:", v45);
            objc_release(v46);
            objc_release(v44);
          }
          v40 = objc_msgSend(v38, "countByEnumeratingWithState:objects:count:", &v53, v65, 16);
        }
        while ( v40 );
      }
      objc_release(v38);
      objc_release(v38);
      v11 = v50;
    }
    else
    {
      os_unfair_lock_unlock(&v51->_lock);
    }
    objc_release(v11);
    v8 = v48;
    v9 = v49;
  }
  else
  {
    v13 = objc_retainAutoreleasedReturnValue(
            -[DLWServerManager _lockedOrderedSubscribeChildrenNamesWithNames:regex:](
              self,
              "_lockedOrderedSubscribeChildrenNamesWithNames:regex:",
              v8,
              v9));
    os_unfair_lock_unlock(&self->_lock);
  }
  objc_release(v9);
  objc_release(v8);
  return objc_autoreleaseReturnValue(v13);
}
