// -[DLWServerManager _fastSubscribeChildrenNamesWithNames:regex:sorted:] @ 0x100072780
id __cdecl -[DLWServerManager _fastSubscribeChildrenNamesWithNames:regex:sorted:](
        DLWServerManager *self,
        SEL a2,
        id a3,
        id a4,
        bool a5)
{
  _BOOL4 v5; // w21
  id v8; // x22
  __int64 v9; // x1
  void *v10; // x0
  __int64 v11; // x1
  void *v12; // x27
  id v13; // x0
  id v14; // x28
  __int64 v15; // x21
  __int64 v16; // x19
  __int64 v17; // x22
  NSMutableDictionary *v18; // x19
  void *v19; // x25
  __int64 v20; // x0
  void *v21; // x27
  void *v22; // x0
  void *v23; // x28
  __int64 v24; // x21
  void *i; // x23
  void *v26; // x20
  __int64 v27; // x19
  NSMutableDictionary *v28; // x25
  void *v29; // x22
  __int64 v30; // x0
  void *v31; // x19
  void *v32; // x0
  void *v33; // x25
  id v34; // x23
  void *v35; // x0
  void *v36; // x24
  __int64 v37; // x21
  void *j; // x25
  void *v39; // x19
  void *v40; // x22
  void *v41; // x0
  void *v42; // x19
  __int64 v44; // [xsp+0h] [xbp-2E0h]
  id v45; // [xsp+8h] [xbp-2D8h]
  void *v46; // [xsp+10h] [xbp-2D0h]
  void *v47; // [xsp+18h] [xbp-2C8h]
  __int64 v48; // [xsp+20h] [xbp-2C0h]
  _BOOL4 v49; // [xsp+2Ch] [xbp-2B4h]
  id v50; // [xsp+30h] [xbp-2B0h]
  id v51; // [xsp+38h] [xbp-2A8h]
  __int128 v52; // [xsp+40h] [xbp-2A0h] BYREF
  __int128 v53; // [xsp+50h] [xbp-290h]
  __int128 v54; // [xsp+60h] [xbp-280h]
  __int128 v55; // [xsp+70h] [xbp-270h]
  __int128 v56; // [xsp+80h] [xbp-260h] BYREF
  __int128 v57; // [xsp+90h] [xbp-250h]
  __int128 v58; // [xsp+A0h] [xbp-240h]
  __int128 v59; // [xsp+B0h] [xbp-230h]
  __int128 v60; // [xsp+C0h] [xbp-220h] BYREF
  __int128 v61; // [xsp+D0h] [xbp-210h]
  __int128 v62; // [xsp+E0h] [xbp-200h]
  __int128 v63; // [xsp+F0h] [xbp-1F0h]
  _BYTE v64[128]; // [xsp+100h] [xbp-1E0h] BYREF
  _BYTE v65[128]; // [xsp+180h] [xbp-160h] BYREF
  _BYTE v66[128]; // [xsp+200h] [xbp-E0h] BYREF

  v5 = a5;
  v8 = objc_retain(a3);
  v51 = objc_retain(a4);
  os_unfair_lock_lock(&self->_lock);
  v10 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableArray, v9);
  v12 = v10;
  v49 = v5;
  if ( v5 )
    v13 = (id)objc_opt_new(&OBJC_CLASS___NSMutableArray, v11);
  else
    v13 = objc_retain(v10);
  v50 = v13;
  v62 = 0u;
  v63 = 0u;
  v60 = 0u;
  v61 = 0u;
  v14 = objc_retain(v8);
  v47 = objc_msgSend(v14, "countByEnumeratingWithState:objects:count:", &v60, v66, 16);
  if ( v47 )
  {
    v15 = *(_QWORD *)v61;
    v45 = v14;
    v46 = v12;
    v44 = *(_QWORD *)v61;
    do
    {
      v16 = 0;
      do
      {
        if ( *(_QWORD *)v61 != v15 )
          objc_enumerationMutation(v14);
        v48 = v16;
        v17 = *(_QWORD *)(*((_QWORD *)&v60 + 1) + 8 * v16);
        v18 = objc_retainAutoreleasedReturnValue(-[DLWServerManager serversTable](self, "serversTable", v44, v45, v46));
        v19 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v18, "objectForKeyedSubscript:", v17));
        objc_release(v18);
        v20 = objc_opt_class(&OBJC_CLASS___DLWGroup);
        if ( (objc_opt_isKindOfClass(v19, v20) & 1) != 0 && ((unsigned int)objc_msgSend(v19, "subscribe") & 1) != 0 )
        {
          v58 = 0u;
          v59 = 0u;
          v56 = 0u;
          v57 = 0u;
          v21 = objc_retainAutoreleasedReturnValue(objc_msgSend(v19, "items"));
          v22 = objc_msgSend(v21, "countByEnumeratingWithState:objects:count:", &v56, v65, 16);
          if ( v22 )
          {
            v23 = v22;
            v24 = *(_QWORD *)v57;
            do
            {
              for ( i = 0; i != v23; i = (char *)i + 1 )
              {
                v26 = v19;
                if ( *(_QWORD *)v57 != v24 )
                  objc_enumerationMutation(v21);
                v27 = *(_QWORD *)(*((_QWORD *)&v56 + 1) + 8LL * (_QWORD)i);
                v28 = objc_retainAutoreleasedReturnValue(-[DLWServerManager serversTable](self, "serversTable"));
                v29 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v28, "objectForKeyedSubscript:", v27));
                objc_release(v28);
                v30 = objc_opt_class(&OBJC_CLASS___DLWServer);
                v19 = v26;
                if ( (objc_opt_isKindOfClass(v29, v30) & 1) != 0 && (unsigned int)sub_1000726E4((int)v29, v51) )
                {
                  if ( v49 )
                  {
                    objc_msgSend(v50, "addObject:", v29);
                  }
                  else
                  {
                    v31 = objc_retainAutoreleasedReturnValue(objc_msgSend(v29, "title"));
                    if ( objc_msgSend(v31, "length") )
                      v32 = objc_retainAutoreleasedReturnValue(objc_msgSend(v31, "uppercaseString"));
                    else
                      v32 = objc_retainAutoreleasedReturnValue(objc_msgSend(v29, "uuid"));
                    v33 = v32;
                    objc_msgSend(v50, "addObject:", v32);
                    objc_release(v33);
                    objc_release(v31);
                    v19 = v26;
                  }
                }
                objc_release(v29);
              }
              v23 = objc_msgSend(v21, "countByEnumeratingWithState:objects:count:", &v56, v65, 16);
            }
            while ( v23 );
          }
          objc_release(v21);
          v14 = v45;
          v12 = v46;
          v15 = v44;
        }
        else
        {
          objc_msgSend(v12, "addObject:", v17);
        }
        objc_release(v19);
        v16 = v48 + 1;
      }
      while ( (void *)(v48 + 1) != v47 );
      v47 = objc_msgSend(v14, "countByEnumeratingWithState:objects:count:", &v60, v66, 16);
    }
    while ( v47 );
  }
  objc_release(v14);
  os_unfair_lock_unlock(&self->_lock);
  if ( v49 )
  {
    objc_msgSend(v50, "serversSortByPing");
    v54 = 0u;
    v55 = 0u;
    v52 = 0u;
    v53 = 0u;
    v34 = objc_retain(v50);
    v35 = objc_msgSend(v34, "countByEnumeratingWithState:objects:count:", &v52, v64, 16);
    if ( v35 )
    {
      v36 = v35;
      v37 = *(_QWORD *)v53;
      do
      {
        for ( j = 0; j != v36; j = (char *)j + 1 )
        {
          if ( *(_QWORD *)v53 != v37 )
            objc_enumerationMutation(v34);
          v39 = *(void **)(*((_QWORD *)&v52 + 1) + 8LL * (_QWORD)j);
          v40 = objc_retainAutoreleasedReturnValue(objc_msgSend(v39, "title"));
          if ( objc_msgSend(v40, "length") )
            v41 = objc_retainAutoreleasedReturnValue(objc_msgSend(v40, "uppercaseString"));
          else
            v41 = objc_retainAutoreleasedReturnValue(objc_msgSend(v39, "uuid"));
          v42 = v41;
          objc_msgSend(v12, "addObject:", v41);
          objc_release(v42);
          objc_release(v40);
        }
        v36 = objc_msgSend(v34, "countByEnumeratingWithState:objects:count:", &v52, v64, 16);
      }
      while ( v36 );
    }
    objc_release(v34);
  }
  objc_release(v50);
  objc_release(v51);
  objc_release(v14);
  return objc_autoreleaseReturnValue(v12);
}
