// -[DLWServerManager _prepareServersTable:array:] @ 0x10006c294
void __cdecl -[DLWServerManager _prepareServersTable:array:](DLWServerManager *self, SEL a2, id a3, id a4)
{
  id v5; // x24
  id v6; // x20
  __int64 v7; // x1
  __int64 v8; // x1
  __int64 v9; // x1
  void *v10; // x26
  void *i; // x27
  void *v12; // x28
  void *v13; // x19
  __CFString *v14; // x21
  __int64 v15; // x1
  void *v16; // x19
  void *v17; // x19
  void *v18; // x19
  void *v19; // x19
  void *v20; // x20
  void *v21; // x22
  __CFString *v22; // x0
  __CFString *v23; // x19
  __int64 v24; // x1
  void *v25; // x19
  void *v26; // x19
  void *v27; // x19
  void *v28; // x19
  void *v29; // x19
  void *v30; // x22
  void *v31; // x19
  void *v32; // x23
  void *v33; // x19
  void *v34; // x0
  void *v35; // x20
  void *v36; // x19
  id v37; // x24
  __int64 v38; // x1
  void *v39; // x19
  id v40; // x20
  void *v41; // x19
  bool v42; // w20
  void *v43; // x19
  __int64 v44; // x1
  void *v45; // x20
  void *v46; // x22
  void *v47; // x23
  __int64 v48; // x28
  void *k; // x21
  void *v50; // x26
  __int64 v51; // x0
  void *v52; // x19
  __int64 v53; // x0
  void *v54; // x19
  void *v55; // x22
  void *v56; // x23
  unsigned __int8 v57; // w19
  void *v58; // x19
  id v59; // x0
  id v60; // x20
  void *v61; // x21
  void *v62; // x19
  id v63; // x0
  _BOOL4 v64; // w22
  id v65; // x19
  DLWGroupManager *v66; // [xsp+8h] [xbp-3A8h]
  id v67; // [xsp+10h] [xbp-3A0h]
  __int64 v68; // [xsp+18h] [xbp-398h]
  void *v69; // [xsp+20h] [xbp-390h]
  id v70; // [xsp+28h] [xbp-388h]
  id v71; // [xsp+30h] [xbp-380h]
  id obj; // [xsp+38h] [xbp-378h]
  void *context; // [xsp+40h] [xbp-370h]
  id v74; // [xsp+48h] [xbp-368h]
  void *j; // [xsp+50h] [xbp-360h]
  id v76; // [xsp+58h] [xbp-358h]
  id v77; // [xsp+58h] [xbp-358h]
  id v78; // [xsp+60h] [xbp-350h]
  __int64 v79; // [xsp+68h] [xbp-348h]
  void *v80; // [xsp+68h] [xbp-348h]
  __int128 v81; // [xsp+70h] [xbp-340h] BYREF
  __int128 v82; // [xsp+80h] [xbp-330h]
  __int128 v83; // [xsp+90h] [xbp-320h]
  __int128 v84; // [xsp+A0h] [xbp-310h]
  _QWORD v85[4]; // [xsp+B0h] [xbp-300h] BYREF
  id v86; // [xsp+D0h] [xbp-2E0h]
  id v87; // [xsp+D8h] [xbp-2D8h]
  __int128 v88; // [xsp+E0h] [xbp-2D0h] BYREF
  __int128 v89; // [xsp+F0h] [xbp-2C0h]
  __int128 v90; // [xsp+100h] [xbp-2B0h]
  __int128 v91; // [xsp+110h] [xbp-2A0h]
  _QWORD v92[4]; // [xsp+120h] [xbp-290h] BYREF
  id v93; // [xsp+140h] [xbp-270h]
  __int64 *v94; // [xsp+148h] [xbp-268h]
  __int64 v95; // [xsp+150h] [xbp-260h] BYREF
  __int64 *v96; // [xsp+158h] [xbp-258h]
  __int64 v97; // [xsp+160h] [xbp-250h]
  __int64 (__fastcall *v98)(); // [xsp+168h] [xbp-248h]
  __int64 (__fastcall *v99)(); // [xsp+170h] [xbp-240h]
  id v100; // [xsp+178h] [xbp-238h]
  __int128 v101; // [xsp+180h] [xbp-230h] BYREF
  __int128 v102; // [xsp+190h] [xbp-220h]
  __int128 v103; // [xsp+1A0h] [xbp-210h]
  __int128 v104; // [xsp+1B0h] [xbp-200h]
  _BYTE v105[128]; // [xsp+1C0h] [xbp-1F0h] BYREF
  _BYTE v106[128]; // [xsp+240h] [xbp-170h] BYREF
  _BYTE v107[128]; // [xsp+2C0h] [xbp-F0h] BYREF

  v5 = objc_retain(a3);
  v6 = objc_retain(a4);
  objc_msgSend(v5, "removeAllObjects");
  v78 = (id)objc_opt_new(&OBJC_CLASS___NSMutableDictionary, v7);
  v70 = (id)objc_opt_new(&OBJC_CLASS___NSMutableDictionary, v8);
  v66 = objc_retainAutoreleasedReturnValue(+[DLWGroupManager sharedInstance](&OBJC_CLASS___DLWGroupManager, "sharedInstance"));
  v76 = objc_retainAutoreleasedReturnValue(-[DLWGroupManager allGroups](v66, "allGroups"));
  v74 = (id)objc_opt_new(&OBJC_CLASS___DLWGroup, v9);
  objc_msgSend(v74, "setName:", CFSTR("auto"));
  v103 = 0u;
  v104 = 0u;
  v101 = 0u;
  v102 = 0u;
  obj = objc_retain(v6);
  v10 = objc_msgSend(obj, "countByEnumeratingWithState:objects:count:", &v101, v107, 16);
  if ( v10 )
  {
    v79 = *(_QWORD *)v102;
    do
    {
      for ( i = 0; i != v10; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v102 != v79 )
          objc_enumerationMutation(obj);
        v12 = *(void **)(*((_QWORD *)&v101 + 1) + 8LL * (_QWORD)i);
        if ( (unsigned int)objc_msgSend(v12, "isSubscribe") )
        {
          v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "host"));
          v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v78, "objectForKeyedSubscript:", v13));
          objc_release(v13);
          if ( !v14 )
          {
            v14 = (__CFString *)objc_opt_new(&OBJC_CLASS___DLWGroup, v15);
            v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "host"));
            objc_msgSend(v78, "setObject:forKeyedSubscript:", v14, v16);
            objc_release(v16);
          }
          v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "localizedDescription"));
          -[__CFString setName:](v14, "setName:", v17);
          objc_release(v17);
          v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "uuid"));
          -[__CFString setSid:](v14, "setSid:", v18);
          objc_release(v18);
          -[__CFString setSubscribe:](v14, "setSubscribe:", 1);
          v19 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "uuid"));
          objc_msgSend(v5, "setObject:forKeyedSubscript:", v14, v19);
          objc_release(v19);
          v20 = objc_retainAutoreleasedReturnValue(-[__CFString name](v14, "name"));
          v21 = objc_retainAutoreleasedReturnValue(objc_msgSend(v20, "uppercaseString"));
          objc_msgSend(v5, "setObject:forKeyedSubscript:", v14, v21);
LABEL_19:
          objc_release(v21);
          goto LABEL_20;
        }
        v22 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "data"));
        v23 = v22;
        if ( !v22 )
          v22 = &stru_100735290;
        v14 = objc_retain(v22);
        objc_release(v23);
        v20 = objc_retainAutoreleasedReturnValue(objc_msgSend(v78, "objectForKeyedSubscript:", v14));
        if ( !v20 )
        {
          v20 = (void *)objc_opt_new(&OBJC_CLASS___DLWGroup, v24);
          objc_msgSend(v78, "setObject:forKeyedSubscript:", v20, v14);
        }
        v25 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "uuid"));
        objc_msgSend(v20, "addItem:", v25);
        objc_release(v25);
        v26 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "uuid"));
        objc_msgSend(v74, "addItem:", v26);
        objc_release(v26);
        if ( (unsigned int)objc_msgSend(v12, "isSelected") )
        {
          v27 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "uuid"));
          objc_msgSend(v74, "setSelected:", v27);
          objc_release(v27);
          objc_msgSend(v5, "setObject:forKeyedSubscript:", v12, CFSTR("PROXY"));
        }
        v28 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "uuid"));
        objc_msgSend(v5, "setObject:forKeyedSubscript:", v12, v28);
        objc_release(v28);
        v29 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "title"));
        v30 = objc_msgSend(v29, "length");
        objc_release(v29);
        if ( v30 )
        {
          v31 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "title"));
          v21 = objc_retainAutoreleasedReturnValue(objc_msgSend(v31, "uppercaseString"));
          objc_release(v31);
          objc_msgSend(v5, "setObject:forKeyedSubscript:", v12, v21);
          if ( objc_msgSend(v76, "count") )
          {
            v32 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "uuid"));
            v33 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "title"));
            objc_msgSend(v70, "setObject:forKeyedSubscript:", v32, v33);
            objc_release(v33);
            objc_release(v32);
          }
          goto LABEL_19;
        }
LABEL_20:
        objc_release(v20);
        objc_release(v14);
      }
      v10 = objc_msgSend(obj, "countByEnumeratingWithState:objects:count:", &v101, v107, 16);
    }
    while ( v10 );
  }
  objc_release(obj);
  v95 = 0;
  v96 = &v95;
  v97 = 0x3032000000LL;
  v98 = sub_10006CDDC;
  v99 = sub_10006CDEC;
  v100 = objc_retainAutoreleasedReturnValue(objc_msgSend(v78, "objectForKeyedSubscript:", &stru_100735290));
  v34 = (void *)v96[5];
  if ( v34 )
  {
    objc_msgSend(v34, "setName:", CFSTR("LOCAL-SERVERS"));
    v35 = (void *)v96[5];
    v36 = objc_retainAutoreleasedReturnValue(objc_msgSend(v35, "name"));
    objc_msgSend(v5, "setObject:forKeyedSubscript:", v35, v36);
    objc_release(v36);
    objc_msgSend((id)v96[5], "setSubscribe:", 1);
    objc_msgSend(v78, "removeObjectForKey:", &stru_100735290);
  }
  v92[0] = _NSConcreteStackBlock;
  v92[1] = 3254779904LL;
  v92[2] = sub_10006CDF4;
  v92[3] = &unk_100719DD8;
  v94 = &v95;
  v37 = objc_retain(v5);
  v93 = v37;
  objc_msgSend(v78, "enumerateKeysAndObjectsUsingBlock:", v92);
  v90 = 0u;
  v91 = 0u;
  v88 = 0u;
  v89 = 0u;
  v67 = objc_retain(v76);
  v69 = objc_msgSend(v67, "countByEnumeratingWithState:objects:count:", &v88, v106, 16);
  if ( v69 )
  {
    v68 = *(_QWORD *)v89;
    do
    {
      for ( j = 0; j != v69; j = (char *)j + 1 )
      {
        if ( *(_QWORD *)v89 != v68 )
          objc_enumerationMutation(v67);
        v80 = *(void **)(*((_QWORD *)&v88 + 1) + 8LL * (_QWORD)j);
        context = objc_autoreleasePoolPush();
        v77 = objc_retainAutoreleasedReturnValue(objc_msgSend(v80, "regexp"));
        if ( v77 )
        {
          v39 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableArray, v38);
          v85[0] = _NSConcreteStackBlock;
          v85[1] = 3254779904LL;
          v85[2] = sub_10006CF14;
          v85[3] = &unk_100719E08;
          v86 = objc_retain(v77);
          v40 = objc_retain(v39);
          v87 = v40;
          objc_msgSend(v70, "enumerateKeysAndObjectsUsingBlock:", v85);
          objc_msgSend(v80, "setItems:", v40);
          objc_release(v87);
          objc_release(v86);
          objc_release(v40);
        }
        v41 = objc_retainAutoreleasedReturnValue(objc_msgSend(v80, "items"));
        v42 = objc_msgSend(v41, "count") == 0;
        objc_release(v41);
        if ( v42 )
          goto LABEL_52;
        v43 = objc_retainAutoreleasedReturnValue(objc_msgSend(v80, "name"));
        v71 = objc_retainAutoreleasedReturnValue(objc_msgSend(v43, "uppercaseString"));
        objc_release(v43);
        v45 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableSet, v44);
        v83 = 0u;
        v84 = 0u;
        v81 = 0u;
        v82 = 0u;
        v46 = objc_retainAutoreleasedReturnValue(objc_msgSend(v80, "items"));
        v47 = objc_msgSend(v46, "countByEnumeratingWithState:objects:count:", &v81, v105, 16);
        if ( !v47 )
          goto LABEL_45;
        v48 = *(_QWORD *)v82;
        do
        {
          for ( k = 0; k != v47; k = (char *)k + 1 )
          {
            if ( *(_QWORD *)v82 != v48 )
              objc_enumerationMutation(v46);
            v50 = objc_retainAutoreleasedReturnValue(objc_msgSend(v37, "objectForKeyedSubscript:", *(_QWORD *)(*((_QWORD *)&v81 + 1) + 8LL * (_QWORD)k)));
            if ( v50 )
            {
              v51 = objc_opt_class(&OBJC_CLASS___DLWGroup);
              if ( (objc_opt_isKindOfClass(v50, v51) & 1) != 0 )
              {
                v52 = objc_retainAutoreleasedReturnValue(objc_msgSend(objc_retain(v50), "items"));
                objc_msgSend(v45, "addObjectsFromArray:", v52);
              }
              else
              {
                v53 = objc_opt_class(&OBJC_CLASS___DLWServer);
                if ( (objc_opt_isKindOfClass(v50, v53) & 1) == 0 )
                  goto LABEL_43;
                v52 = objc_retainAutoreleasedReturnValue(objc_msgSend(objc_retain(v50), "uuid"));
                objc_msgSend(v45, "addObject:", v52);
              }
              objc_release(v52);
              objc_release(v50);
            }
LABEL_43:
            objc_release(v50);
          }
          v47 = objc_msgSend(v46, "countByEnumeratingWithState:objects:count:", &v81, v105, 16);
        }
        while ( v47 );
LABEL_45:
        objc_release(v46);
        if ( objc_msgSend(v45, "count") )
        {
          v54 = objc_retainAutoreleasedReturnValue(objc_msgSend(v45, "allObjects"));
          objc_msgSend(v80, "setItems:", v54);
          objc_release(v54);
          v55 = objc_retainAutoreleasedReturnValue(objc_msgSend(v80, "selected"));
          if ( !objc_msgSend(v55, "length") )
            goto LABEL_49;
          v56 = objc_retainAutoreleasedReturnValue(objc_msgSend(v80, "selected"));
          v57 = (unsigned __int8)objc_msgSend(v45, "containsObject:", v56);
          objc_release(v56);
          objc_release(v55);
          if ( (v57 & 1) == 0 )
          {
            v55 = objc_retainAutoreleasedReturnValue(objc_msgSend(v80, "items"));
            v58 = objc_retainAutoreleasedReturnValue(objc_msgSend(v55, "firstObject"));
            objc_msgSend(v80, "setSelected:", v58);
            objc_release(v58);
LABEL_49:
            objc_release(v55);
          }
          objc_msgSend(v37, "setObject:forKeyedSubscript:", v80, v71);
        }
        objc_release(v45);
        objc_release(v71);
LABEL_52:
        objc_release(v77);
        objc_autoreleasePoolPop(context);
      }
      v69 = objc_msgSend(v67, "countByEnumeratingWithState:objects:count:", &v88, v106, 16);
    }
    while ( v69 );
  }
  objc_release(v67);
  if ( -[DLWGroupManager enabled](v66, "enabled") )
  {
    v59 = objc_retainAutoreleasedReturnValue(-[DLWGroupManager selectedGroup](v66, "selectedGroup"));
    v60 = v59;
    if ( v59 )
    {
      v61 = objc_retainAutoreleasedReturnValue(objc_msgSend(v59, "name"));
      v62 = objc_retainAutoreleasedReturnValue(objc_msgSend(v61, "uppercaseString"));
      v63 = objc_retainAutoreleasedReturnValue(objc_msgSend(v37, "objectForKeyedSubscript:", v62));
      v64 = v63 == v60;
      objc_release(v63);
      objc_release(v62);
      objc_release(v61);
      if ( v64 )
      {
        v65 = objc_retain(v60);
        objc_release(v74);
        v74 = v65;
      }
    }
    objc_msgSend(v37, "setObject:forKeyedSubscript:", v74, CFSTR("PROXY"));
    objc_msgSend(v74, "setName:", CFSTR("PROXY"));
    objc_release(v60);
  }
  objc_msgSend(v74, "setSpeedTest:", 1);
  objc_msgSend(v37, "setObject:forKeyedSubscript:", v74, CFSTR("auto"));
  objc_release(v93);
  _Block_object_dispose(&v95, 8);
  objc_release(v100);
  objc_release(v74);
  objc_release(v67);
  objc_release(v66);
  objc_release(v70);
  objc_release(v78);
  objc_release(obj);
  objc_release(v37);
}
