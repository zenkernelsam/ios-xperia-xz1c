// -[DLWServerManager groupServersWithFolded:] @ 0x1000748f0
id __cdecl -[DLWServerManager groupServersWithFolded:](DLWServerManager *self, SEL a2, bool a3)
{
  DLWServerManager *v3; // x27
  NSMutableArray *v4; // x20
  void *v5; // x21
  NSUserDefaults *v6; // x20
  __int64 v7; // x1
  void *v8; // x21
  __int64 v9; // x1
  void *v10; // x22
  __int64 v11; // x1
  __int64 v12; // x1
  void *v13; // x23
  NSMutableArray *v14; // x26
  id v15; // x21
  NSMutableArray *v16; // x26
  id v17; // x19
  id v18; // x20
  void *v19; // x24
  void *v20; // x26
  void *v21; // x0
  void *v22; // x27
  __int64 v23; // x20
  void *i; // x22
  void *v25; // x28
  void *v26; // x21
  __int64 v27; // x1
  void *v28; // x23
  void *v29; // x19
  NSArray *v30; // x19
  __int64 v31; // x1
  DLWServer *v32; // x19
  NSBundle *v33; // x23
  NSString *v34; // x21
  NSDictionary *v35; // x26
  id v36; // x28
  void *v37; // x0
  void *v38; // x21
  char v39; // w25
  __int64 v40; // x20
  void *j; // x22
  void *v42; // x26
  void *v43; // x19
  void *v44; // x27
  void *v45; // x19
  NSArray *v46; // x19
  void *v47; // x21
  DLWServer *v49; // [xsp+8h] [xbp-2D8h]
  void *v50; // [xsp+10h] [xbp-2D0h]
  id v51; // [xsp+18h] [xbp-2C8h]
  id v52; // [xsp+20h] [xbp-2C0h]
  DLWServerManager *v53; // [xsp+28h] [xbp-2B8h]
  unsigned int v54; // [xsp+30h] [xbp-2B0h]
  _BOOL4 v55; // [xsp+34h] [xbp-2ACh]
  id v56; // [xsp+38h] [xbp-2A8h]
  __int128 v57; // [xsp+40h] [xbp-2A0h] BYREF
  __int128 v58; // [xsp+50h] [xbp-290h]
  __int128 v59; // [xsp+60h] [xbp-280h]
  __int128 v60; // [xsp+70h] [xbp-270h]
  __int128 v61; // [xsp+80h] [xbp-260h] BYREF
  __int128 v62; // [xsp+90h] [xbp-250h]
  __int128 v63; // [xsp+A0h] [xbp-240h]
  __int128 v64; // [xsp+B0h] [xbp-230h]
  _QWORD v65[4]; // [xsp+C0h] [xbp-220h] BYREF
  id v66; // [xsp+E0h] [xbp-200h]
  id v67; // [xsp+E8h] [xbp-1F8h]
  _QWORD v68[4]; // [xsp+F0h] [xbp-1F0h] BYREF
  id v69; // [xsp+110h] [xbp-1D0h]
  id v70; // [xsp+118h] [xbp-1C8h]
  DLWServer *v71; // [xsp+120h] [xbp-1C0h] BYREF
  _BYTE v72[128]; // [xsp+128h] [xbp-1B8h] BYREF
  _QWORD v73[4]; // [xsp+1A8h] [xbp-138h] BYREF
  _QWORD v74[4]; // [xsp+1C8h] [xbp-118h] BYREF
  void *v75; // [xsp+1E8h] [xbp-F8h] BYREF
  _BYTE v76[128]; // [xsp+1F0h] [xbp-F0h] BYREF

  v55 = a3;
  v3 = self;
  os_unfair_lock_lock(&self->_lock);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWServerManager servers](v3, "servers"));
  v5 = -[NSMutableArray count](v4, "count");
  objc_release(v4);
  if ( v5 )
  {
    v6 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults standardUserDefaults](&OBJC_CLASS___NSUserDefaults, "standardUserDefaults"));
    v54 = -[NSUserDefaults boolForKey:](v6, "boolForKey:", CFSTR("DLWSubscribeSortByPingKey"));
    objc_release(v6);
    v8 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableDictionary, v7);
    v10 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableIndexSet, v9);
    v56 = (id)objc_opt_new(&OBJC_CLASS___NSMutableArray, v11);
    v13 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableArray, v12);
    v14 = objc_retainAutoreleasedReturnValue(-[DLWServerManager servers](v3, "servers"));
    v68[0] = _NSConcreteStackBlock;
    v68[1] = 3254779904LL;
    v68[2] = sub_100074FF4;
    v68[3] = &unk_100719E98;
    v15 = objc_retain(v8);
    v69 = v15;
    v51 = objc_retain(v10);
    v70 = v51;
    -[NSMutableArray enumerateObjectsUsingBlock:](v14, "enumerateObjectsUsingBlock:", v68);
    objc_release(v14);
    v16 = objc_retainAutoreleasedReturnValue(-[DLWServerManager servers](v3, "servers"));
    v65[0] = _NSConcreteStackBlock;
    v65[1] = 3254779904LL;
    v65[2] = sub_1000750E0;
    v65[3] = &unk_100719E98;
    v17 = objc_retain(v15);
    v66 = v17;
    v18 = objc_retain(v13);
    v67 = v18;
    -[NSMutableArray enumerateObjectsUsingBlock:](v16, "enumerateObjectsUsingBlock:", v65);
    objc_release(v16);
    v19 = v17;
    v52 = v18;
    v53 = v3;
    if ( objc_msgSend(v17, "count") )
    {
      v63 = 0u;
      v64 = 0u;
      v61 = 0u;
      v62 = 0u;
      v20 = objc_retainAutoreleasedReturnValue(objc_msgSend(v17, "allKeys"));
      v21 = objc_msgSend(v20, "countByEnumeratingWithState:objects:count:", &v61, v76, 16);
      if ( v21 )
      {
        v22 = v21;
        v23 = *(_QWORD *)v62;
        do
        {
          for ( i = 0; i != v22; i = (char *)i + 1 )
          {
            if ( *(_QWORD *)v62 != v23 )
              objc_enumerationMutation(v20);
            v25 = objc_retainAutoreleasedReturnValue(objc_msgSend(v19, "objectForKeyedSubscript:", *(_QWORD *)(*((_QWORD *)&v61 + 1) + 8LL * (_QWORD)i)));
            v26 = objc_retainAutoreleasedReturnValue(objc_msgSend(v25, "firstObject"));
            v28 = (void *)objc_opt_new(&OBJC_CLASS___DLWServerGroup, v27);
            v29 = objc_retainAutoreleasedReturnValue(objc_msgSend(v26, "localizedDescription"));
            objc_msgSend(v28, "setName:", v29);
            objc_release(v29);
            objc_msgSend(v28, "setWeight:", objc_msgSend(v26, "weight"));
            objc_msgSend(v28, "setServers:", v25);
            objc_msgSend(v56, "addObject:", v28);
            if ( v55 && (unsigned int)objc_msgSend(v26, "isFolded") )
            {
              v75 = v26;
              v30 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", &v75, 1));
              objc_msgSend(v28, "setServers:", v30);
              objc_release(v30);
            }
            else if ( v54 )
            {
              objc_msgSend(v25, "serversSortByPing");
            }
            else
            {
              objc_msgSend(v25, "removeObjectAtIndex:", 0);
              objc_msgSend(v25, "serversSortByWeight");
              objc_msgSend(v25, "insertObject:atIndex:", v26, 0);
            }
            objc_release(v28);
            objc_release(v26);
            objc_release(v25);
          }
          v22 = objc_msgSend(v20, "countByEnumeratingWithState:objects:count:", &v61, v76, 16);
        }
        while ( v22 );
      }
      objc_release(v20);
      objc_msgSend(v56, "sortUsingComparator:", &stru_100719F28);
      v18 = v52;
      v3 = v53;
    }
    if ( objc_msgSend(v18, "count") )
    {
      v50 = (void *)objc_opt_new(&OBJC_CLASS___DLWServerGroup, v31);
      v32 = objc_alloc(&OBJC_CLASS___DLWServer);
      v73[0] = CFSTR("type");
      v73[1] = CFSTR("host");
      v74[0] = CFSTR("Subscribe");
      v74[1] = &stru_100735290;
      v74[2] = CFSTR("#virtual");
      v73[2] = CFSTR("data");
      v73[3] = CFSTR("title");
      v33 = objc_retainAutoreleasedReturnValue(+[NSBundle mainBundle](&OBJC_CLASS___NSBundle, "mainBundle"));
      v34 = objc_retainAutoreleasedReturnValue(
              -[NSBundle localizedStringForKey:value:table:](
                v33,
                "localizedStringForKey:value:table:",
                CFSTR("Local Servers"),
                &stru_100735290,
                0));
      v74[3] = v34;
      v35 = objc_retainAutoreleasedReturnValue(
              +[NSDictionary dictionaryWithObjects:forKeys:count:](
                &OBJC_CLASS___NSDictionary,
                "dictionaryWithObjects:forKeys:count:",
                v74,
                v73,
                4));
      v49 = -[DLWServer initWithDictionary:](v32, "initWithDictionary:", v35);
      objc_release(v35);
      objc_release(v34);
      objc_release(v33);
      v59 = 0u;
      v60 = 0u;
      v57 = 0u;
      v58 = 0u;
      v36 = objc_retain(v18);
      v37 = objc_msgSend(v36, "countByEnumeratingWithState:objects:count:", &v57, v72, 16);
      if ( v37 )
      {
        v38 = v37;
        v39 = 0;
        v40 = *(_QWORD *)v58;
        do
        {
          for ( j = 0; j != v38; j = (char *)j + 1 )
          {
            if ( *(_QWORD *)v58 != v40 )
              objc_enumerationMutation(v36);
            v42 = *(void **)(*((_QWORD *)&v57 + 1) + 8LL * (_QWORD)j);
            v43 = objc_retainAutoreleasedReturnValue(objc_msgSend(v42, "data"));
            v44 = objc_msgSend(v43, "length");
            objc_release(v43);
            if ( v44 )
            {
              objc_msgSend(v42, "setData:", &stru_100735290);
              v39 = 1;
            }
          }
          v38 = objc_msgSend(v36, "countByEnumeratingWithState:objects:count:", &v57, v72, 16);
        }
        while ( v38 );
      }
      else
      {
        v39 = 0;
      }
      objc_release(v36);
      if ( v55 && -[DLWServer isFolded](v49, "isFolded") )
      {
        v71 = v49;
        v46 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", &v71, 1));
        v47 = v50;
        objc_msgSend(v50, "setServers:", v46);
        objc_release(v46);
        v18 = v52;
        v3 = v53;
        v45 = v51;
      }
      else
      {
        v3 = v53;
        v47 = v50;
        if ( v54 )
          objc_msgSend(v36, "serversSortByPing");
        else
          objc_msgSend(v36, "serversSortByWeight");
        v45 = v51;
        v18 = v52;
        objc_msgSend(v36, "insertObject:atIndex:", v49, 0);
        objc_msgSend(v50, "setServers:", v36);
      }
      objc_msgSend(v56, "insertObject:atIndex:", v47, 0);
      objc_release(v49);
      objc_release(v47);
      if ( !objc_msgSend(v45, "count") )
      {
        if ( (v39 & 1) == 0 )
          goto LABEL_42;
        goto LABEL_41;
      }
    }
    else
    {
      v45 = v51;
      if ( !objc_msgSend(v51, "count") )
        goto LABEL_42;
    }
    -[DLWServerManager _removeServersAtIndexes:](v3, "_removeServersAtIndexes:", v45);
LABEL_41:
    -[DLWServerManager _synchronizeFileSilent:](v3, "_synchronizeFileSilent:", 1);
LABEL_42:
    os_unfair_lock_unlock(&v3->_lock);
    objc_release(v67);
    objc_release(v66);
    objc_release(v70);
    objc_release(v69);
    objc_release(v18);
    objc_release(v45);
    objc_release(v19);
    return objc_autoreleaseReturnValue(v56);
  }
  os_unfair_lock_unlock(&v3->_lock);
  v56 = objc_retain(__NSArray0__);
  return objc_autoreleaseReturnValue(v56);
}
