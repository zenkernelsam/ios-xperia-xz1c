// +[DLWHTTP2ProxyRequest requestWithFrame:] @ 0x1000f5a00
DLWHTTP2ProxyRequest *__cdecl +[DLWHTTP2ProxyRequest requestWithFrame:](id a1, SEL a2, id a3)
{
  id v3; // x19
  DLWHTTP2ProxyRequest *v4; // x20
  void *v5; // x21
  NSMutableArray *v6; // x21
  void *v7; // x22
  void *v8; // x0
  void *v9; // x23
  __int64 v10; // x19
  void *v11; // x28
  void *v12; // x24
  void *v13; // x26
  unsigned __int8 *v14; // x25
  void *v15; // x27
  __int64 v16; // x26
  int v17; // w8
  void *v19; // x25
  bool v20; // zf
  id v22; // x24
  int v24; // w8
  bool v26; // zf
  DLWScriptContext *v28; // x25
  void *v29; // x26
  unsigned int v30; // w27
  void *v33; // x0
  NSMutableArray *rawHeaders; // x0
  NSString *v35; // x21
  NSString *v36; // x21
  NSString *v37; // x21
  id v39; // [xsp+8h] [xbp-138h]
  id v40; // [xsp+10h] [xbp-130h] BYREF
  char v41; // [xsp+1Fh] [xbp-121h] BYREF
  __int128 v42; // [xsp+20h] [xbp-120h] BYREF
  __int128 v43; // [xsp+30h] [xbp-110h]
  __int128 v44; // [xsp+40h] [xbp-100h]
  __int128 v45; // [xsp+50h] [xbp-F0h]
  _BYTE v46[128]; // [xsp+60h] [xbp-E0h] BYREF

  v3 = objc_retain(a3);
  if ( (unsigned int)objc_msgSend(v3, "type") != 1 )
  {
    v4 = 0;
    goto LABEL_84;
  }
  v4 = objc_alloc_init(&OBJC_CLASS___DLWHTTP2ProxyRequest);
  -[DLWHTTP2ProxyMessage setClientStreamId:](v4, "setClientStreamId:", objc_msgSend(v3, "streamId"));
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "data"));
  -[DLWHTTP2ProxyMessage setBody:](v4, "setBody:", v5);
  objc_release(v5);
  -[DLWHTTP2ProxyMessage setEndStream:](v4, "setEndStream:", objc_msgSend(v3, "hasFlag:", 1));
  -[DLWHTTP2ProxyRequest setAllowScripting:](v4, "setAllowScripting:", 1);
  v6 = objc_retainAutoreleasedReturnValue(+[NSMutableArray array](&OBJC_CLASS___NSMutableArray, "array"));
  v42 = 0u;
  v43 = 0u;
  v44 = 0u;
  v45 = 0u;
  v39 = v3;
  v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "headers"));
  v8 = objc_msgSend(v7, "countByEnumeratingWithState:objects:count:", &v42, v46, 16);
  if ( !v8 )
    goto LABEL_77;
  v9 = v8;
  v10 = *(_QWORD *)v43;
  do
  {
    v11 = 0;
    do
    {
      if ( *(_QWORD *)v43 != v10 )
        objc_enumerationMutation(v7);
      v12 = *(void **)(*((_QWORD *)&v42 + 1) + 8LL * (_QWORD)v11);
      v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "name"));
      v14 = (unsigned __int8 *)objc_msgSend(objc_retainAutorelease(v13), "UTF8String");
      objc_release(v13);
      v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "name"));
      v16 = (__int64)objc_msgSend(v15, "length");
      objc_release(v15);
      if ( v16 <= 13 )
      {
        switch ( v16 )
        {
          case 5LL:
            if ( v14[4] != 104 || *(_DWORD *)v14 != 1952542778 )
              goto LABEL_71;
            v22 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "value"));
            -[DLWHTTP2ProxyRequest setPath:](v4, "setPath:", v22);
            break;
          case 7LL:
            v24 = v14[6];
            if ( v24 == 101 )
            {
              if ( *(_DWORD *)v14 != 1751348026 || *((_WORD *)v14 + 2) != 28005 )
                goto LABEL_71;
              v22 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "value"));
              -[DLWHTTP2ProxyRequest setScheme:](v4, "setScheme:", v22);
            }
            else
            {
              if ( v24 != 100 )
                goto LABEL_71;
              if ( *(_DWORD *)v14 != 1952804154 || *((_WORD *)v14 + 2) != 28520 )
                goto LABEL_71;
              v22 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "value"));
              -[DLWHTTP2ProxyRequest setMethod:](v4, "setMethod:", v22);
            }
            break;
          case 10LL:
            v17 = v14[9];
            if ( v17 != 121 )
            {
              if ( v17 == 116 && *(_QWORD *)v14 == 0x6567612D72657375LL && v14[8] == 110 )
              {
                v19 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "value"));
                -[DLWHTTP2ProxyRequest setUserAgent:](v4, "setUserAgent:", v19);
                objc_release(v19);
              }
LABEL_71:
              -[NSMutableArray addObject:](v6, "addObject:", v12);
              goto LABEL_72;
            }
            if ( *(_QWORD *)v14 != 0x69726F687475613ALL || v14[8] != 116 )
              goto LABEL_71;
            v22 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "value"));
            -[DLWHTTP2ProxyRequest setAuthority:](v4, "setAuthority:", v22);
            break;
          default:
            goto LABEL_71;
        }
LABEL_75:
        objc_release(v22);
        goto LABEL_72;
      }
      if ( v16 != 14 )
      {
        if ( v16 != 19 )
        {
          if ( v16 == 22 && v14[21] == 103 )
          {
            v20 = *(_QWORD *)v14 == 0x2D65677275732D78LL && *((_QWORD *)v14 + 1) == 0x7263732D70696B73LL;
            if ( v20 && *(_QWORD *)(v14 + 13) == 0x6E69747069726373LL )
            {
              -[DLWHTTP2ProxyRequest setAllowScripting:](v4, "setAllowScripting:", 0);
              goto LABEL_72;
            }
          }
          goto LABEL_71;
        }
        if ( v14[18] != 110 )
          goto LABEL_71;
        v26 = *(_QWORD *)v14 == 0x75612D79786F7270LL && *((_QWORD *)v14 + 1) == 0x74617A69726F6874LL;
        if ( !v26 || *((_WORD *)v14 + 8) != 28521 )
          goto LABEL_71;
        v41 = 0;
        v28 = objc_retainAutoreleasedReturnValue(+[DLWScriptContext sharedInstance](&OBJC_CLASS___DLWScriptContext, "sharedInstance"));
        v40 = &stru_100735290;
        v29 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "value"));
        v30 = -[DLWScriptContext getPolicy:skipScripting:fromValue:](
                v28,
                "getPolicy:skipScripting:fromValue:",
                &v40,
                &v41,
                v29);
        v22 = objc_retain(v40);
        objc_release(v29);
        objc_release(v28);
        if ( v30 )
        {
          -[DLWHTTP2ProxyRequest setAllowScripting:](v4, "setAllowScripting:", (v41 & 1) == 0);
          -[DLWHTTP2ProxyRequest setPolicy:](v4, "setPolicy:", v22);
        }
        goto LABEL_75;
      }
      if ( v14[13] != 121 )
        goto LABEL_71;
      if ( *(_QWORD *)v14 != 0x2D65677275732D78LL || *(_QWORD *)(v14 + 5) != 0x63696C6F702D6567LL )
        goto LABEL_71;
LABEL_72:
      v11 = (char *)v11 + 1;
    }
    while ( v9 != v11 );
    v33 = objc_msgSend(v7, "countByEnumeratingWithState:objects:count:", &v42, v46, 16);
    v9 = v33;
  }
  while ( v33 );
LABEL_77:
  objc_release(v7);
  rawHeaders = v4->super._rawHeaders;
  v4->super._rawHeaders = v6;
  objc_release(rawHeaders);
  v35 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyRequest method](v4, "method"));
  objc_release(v35);
  if ( !v35 )
    -[DLWHTTP2ProxyRequest setMethod:](v4, "setMethod:", CFSTR("GET"));
  v36 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyRequest scheme](v4, "scheme"));
  objc_release(v36);
  if ( !v36 )
    -[DLWHTTP2ProxyRequest setScheme:](v4, "setScheme:", CFSTR("https"));
  v37 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyRequest path](v4, "path"));
  objc_release(v37);
  v3 = v39;
  if ( !v37 )
    -[DLWHTTP2ProxyRequest setPath:](v4, "setPath:", CFSTR("/"));
LABEL_84:
  objc_release(v3);
  return objc_autoreleaseReturnValue(v4);
}
