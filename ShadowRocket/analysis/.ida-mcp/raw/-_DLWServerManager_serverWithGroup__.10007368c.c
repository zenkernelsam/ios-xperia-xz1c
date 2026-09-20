// -[DLWServerManager serverWithGroup:] @ 0x10007368c
id __cdecl -[DLWServerManager serverWithGroup:](DLWServerManager *self, SEL a2, id a3)
{
  id v4; // x28
  void *v5; // x21
  void *v6; // x21
  void *v7; // x0
  void *v8; // x24
  void *v9; // x23
  __int64 v10; // x20
  void *i; // x19
  void *v12; // x25
  void *v13; // x27
  void *v14; // x26
  void *v15; // x27
  void *v16; // x26
  void *v17; // x26
  unsigned __int8 v18; // w27
  id v19; // x22
  void *v20; // x26
  void *v21; // x27
  unsigned int v22; // w28
  void *v23; // x26
  unsigned int v24; // w27
  id v25; // x25
  id v26; // x0
  __CFString *v28; // [xsp+0h] [xbp-130h]
  id obj; // [xsp+8h] [xbp-128h]
  __int128 v30; // [xsp+10h] [xbp-120h] BYREF
  __int128 v31; // [xsp+20h] [xbp-110h]
  __int128 v32; // [xsp+30h] [xbp-100h]
  __int128 v33; // [xsp+40h] [xbp-F0h]
  _BYTE v34[128]; // [xsp+50h] [xbp-E0h] BYREF

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "selected"));
  if ( objc_msgSend(v5, "length") )
    v28 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "selected"));
  else
    v28 = &stru_100735290;
  objc_release(v5);
  v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "regexp"));
  v30 = 0u;
  v31 = 0u;
  v32 = 0u;
  v33 = 0u;
  obj = objc_retainAutoreleasedReturnValue(-[DLWServerManager all](self, "all"));
  v7 = objc_msgSend(obj, "countByEnumeratingWithState:objects:count:", &v30, v34, 16);
  if ( v7 )
  {
    v8 = v7;
    v9 = 0;
    v10 = *(_QWORD *)v31;
    while ( 1 )
    {
      for ( i = 0; i != v8; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v31 != v10 )
          objc_enumerationMutation(obj);
        v12 = *(void **)(*((_QWORD *)&v30 + 1) + 8LL * (_QWORD)i);
        if ( v6 )
        {
          v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(*(id *)(*((_QWORD *)&v30 + 1) + 8LL * (_QWORD)i), "title"));
          v14 = objc_msgSend(v13, "length");
          objc_release(v13);
          if ( v14 )
          {
            if ( ((unsigned int)objc_msgSend(v12, "isSubscribe") & 1) == 0 )
            {
              v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "title"));
              v16 = objc_msgSend(v6, "rangeOfFirstMatchInString:options:range:", v15, 0, 0, v14);
              objc_release(v15);
              if ( v16 != (void *)0x7FFFFFFFFFFFFFFFLL )
              {
                if ( !v9 )
                  goto LABEL_19;
                v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "uuid"));
                v18 = (unsigned __int8)objc_msgSend(v17, "isEqualToString:", v28);
                objc_release(v17);
                if ( (v18 & 1) != 0 )
                  goto LABEL_19;
              }
            }
          }
        }
        else
        {
          v19 = v4;
          v20 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "items"));
          v21 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "uuid"));
          v22 = (unsigned int)objc_msgSend(v20, "containsObject:", v21);
          objc_release(v21);
          objc_release(v20);
          if ( v22 )
          {
            v4 = v19;
            if ( !v9
              || (v23 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "uuid")),
                  v24 = (unsigned int)objc_msgSend(v23, "isEqualToString:", v28),
                  objc_release(v23),
                  v24) )
            {
LABEL_19:
              v25 = objc_retain(v12);
              objc_release(v9);
              v9 = v25;
              continue;
            }
          }
          else
          {
            v4 = v19;
          }
        }
      }
      v8 = objc_msgSend(obj, "countByEnumeratingWithState:objects:count:", &v30, v34, 16);
      if ( !v8 )
        goto LABEL_25;
    }
  }
  v9 = 0;
LABEL_25:
  v26 = objc_retainAutoreleaseReturnValue(v9);
  objc_release(obj);
  objc_release(v6);
  objc_release(v28);
  objc_release(v9);
  objc_release(v4);
  return v9;
}
