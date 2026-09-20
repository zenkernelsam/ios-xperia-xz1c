// -[DLWServerManager _lockedOrderedSubscribeChildrenNamesWithNames:regex:] @ 0x1000722e8
id __cdecl -[DLWServerManager _lockedOrderedSubscribeChildrenNamesWithNames:regex:](
        DLWServerManager *self,
        SEL a2,
        id a3,
        id a4)
{
  id v5; // x23
  id v6; // x20
  __int64 v7; // x1
  void *v8; // x22
  __int64 v9; // x1
  void *v10; // x21
  __int64 v11; // x25
  void *i; // x19
  void *v13; // x27
  __CFString *v14; // x26
  NSMutableDictionary *v15; // x24
  void *v16; // x23
  DLWServerIndexManager *v17; // x23
  id v18; // x24
  NSMutableDictionary *v19; // x26
  __CFString *v20; // x0
  __CFString *v21; // x24
  NSMutableArray *v22; // x27
  void *v23; // x0
  void *v24; // x28
  __int64 v25; // x25
  __int64 v26; // x19
  void *v27; // x24
  void *v28; // x23
  int v29; // w22
  void *v30; // x0
  void *v31; // x24
  __int64 v33; // [xsp+0h] [xbp-210h]
  void *v34; // [xsp+8h] [xbp-208h]
  id obj; // [xsp+10h] [xbp-200h]
  void *v36; // [xsp+18h] [xbp-1F8h]
  void *v37; // [xsp+20h] [xbp-1F0h]
  __int128 v39; // [xsp+30h] [xbp-1E0h] BYREF
  __int128 v40; // [xsp+40h] [xbp-1D0h]
  __int128 v41; // [xsp+50h] [xbp-1C0h]
  __int128 v42; // [xsp+60h] [xbp-1B0h]
  __int128 v43; // [xsp+70h] [xbp-1A0h] BYREF
  __int128 v44; // [xsp+80h] [xbp-190h]
  __int128 v45; // [xsp+90h] [xbp-180h]
  __int128 v46; // [xsp+A0h] [xbp-170h]
  _BYTE v47[128]; // [xsp+B0h] [xbp-160h] BYREF
  _BYTE v48[128]; // [xsp+130h] [xbp-E0h] BYREF

  v5 = objc_retain(a3);
  v6 = objc_retain(a4);
  v8 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableSet, v7);
  v10 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableArray, v9);
  v43 = 0u;
  v44 = 0u;
  v45 = 0u;
  v46 = 0u;
  obj = objc_retain(v5);
  v37 = objc_msgSend(obj, "countByEnumeratingWithState:objects:count:", &v43, v48, 16);
  if ( v37 )
  {
    v11 = *(_QWORD *)v44;
    v33 = *(_QWORD *)v44;
    v34 = v8;
    do
    {
      for ( i = 0; i != v37; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v44 != v11 )
          objc_enumerationMutation(obj);
        v13 = *(void **)(*((_QWORD *)&v43 + 1) + 8LL * (_QWORD)i);
        v14 = &stru_100735290;
        if ( ((unsigned int)objc_msgSend(v13, "isEqualToString:", CFSTR("LOCAL-SERVERS"), v33, v34) & 1) != 0 )
          goto LABEL_13;
        v15 = objc_retainAutoreleasedReturnValue(-[DLWServerManager serversTable](self, "serversTable"));
        v16 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v15, "objectForKeyedSubscript:", v13));
        objc_release(v15);
        if ( !v16 )
        {
          v17 = objc_retainAutoreleasedReturnValue(-[DLWServerManager indexManager](self, "indexManager"));
          v18 = objc_retainAutoreleasedReturnValue(-[DLWServerIndexManager uuidForTitle:](v17, "uuidForTitle:", v13));
          objc_release(v17);
          v19 = objc_retainAutoreleasedReturnValue(-[DLWServerManager serversTable](self, "serversTable"));
          v16 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v19, "objectForKeyedSubscript:", v18));
          objc_release(v19);
          objc_release(v18);
        }
        if ( (unsigned int)objc_msgSend(v16, "isSubscribe") )
        {
          v20 = objc_retainAutoreleasedReturnValue(objc_msgSend(v16, "host"));
          v21 = v20;
          if ( !v20 )
            v20 = &stru_100735290;
          v14 = objc_retain(v20);
          objc_release(v21);
          objc_release(v16);
LABEL_13:
          if ( ((unsigned int)objc_msgSend(v8, "containsObject:", v14) & 1) != 0 )
            goto LABEL_31;
          v36 = i;
          objc_msgSend(v8, "addObject:", v14);
          v41 = 0u;
          v42 = 0u;
          v39 = 0u;
          v40 = 0u;
          v22 = objc_retainAutoreleasedReturnValue(-[DLWServerManager servers](self, "servers"));
          v23 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
                  v22,
                  "countByEnumeratingWithState:objects:count:",
                  &v39,
                  v47,
                  16);
          if ( !v23 )
            goto LABEL_29;
          v24 = v23;
          v25 = *(_QWORD *)v40;
          while ( 2 )
          {
            v26 = 0;
LABEL_17:
            if ( *(_QWORD *)v40 != v25 )
              objc_enumerationMutation(v22);
            v27 = *(void **)(*((_QWORD *)&v39 + 1) + 8 * v26);
            if ( ((unsigned int)objc_msgSend(v27, "isSubscribe") & 1) == 0 )
            {
              v28 = objc_retainAutoreleasedReturnValue(objc_msgSend(v27, "data"));
              if ( !(unsigned int)objc_msgSend(v28, "isEqualToString:", v14) )
                goto LABEL_26;
              v29 = sub_1000726E4((int)v27, v6);
              objc_release(v28);
              if ( v29 )
              {
                v28 = objc_retainAutoreleasedReturnValue(objc_msgSend(v27, "title"));
                if ( objc_msgSend(v28, "length") )
                  v30 = objc_retainAutoreleasedReturnValue(objc_msgSend(v28, "uppercaseString"));
                else
                  v30 = objc_retainAutoreleasedReturnValue(objc_msgSend(v27, "uuid"));
                v31 = v30;
                objc_msgSend(v10, "addObject:", v30);
                objc_release(v31);
LABEL_26:
                objc_release(v28);
              }
            }
            if ( v24 == (void *)++v26 )
            {
              v24 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
                      v22,
                      "countByEnumeratingWithState:objects:count:",
                      &v39,
                      v47,
                      16);
              if ( !v24 )
              {
LABEL_29:
                objc_release(v22);
                v11 = v33;
                v8 = v34;
                i = v36;
                goto LABEL_31;
              }
              continue;
            }
            goto LABEL_17;
          }
        }
        objc_release(v16);
        objc_msgSend(v10, "addObject:", v13);
        v14 = 0;
LABEL_31:
        objc_release(v14);
      }
      v37 = objc_msgSend(obj, "countByEnumeratingWithState:objects:count:", &v43, v48, 16);
    }
    while ( v37 );
  }
  objc_release(obj);
  objc_release(v8);
  objc_release(v6);
  objc_release(obj);
  return objc_autoreleaseReturnValue(v10);
}
