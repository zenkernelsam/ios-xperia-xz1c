// -[DLWXHTTPConfig parseHeaders:] @ 0x1001474a0
void __cdecl -[DLWXHTTPConfig parseHeaders:](DLWXHTTPConfig *self, SEL a2, id a3)
{
  id v4; // x21
  NSSet *v5; // x22
  id v6; // x21
  void *v7; // x0
  void *v8; // x23
  __int64 v9; // x19
  void *i; // x20
  void *v11; // x28
  void *v12; // x26
  void *v13; // x0
  void *v14; // x27
  void *v15; // x28
  __int64 v16; // x0
  __int64 v17; // x1
  void *v18; // x22
  void *v19; // x24
  void *v20; // x25
  void *v21; // x19
  void *v22; // x22
  void *v23; // x0
  DLWXHTTPConfig *v24; // [xsp+28h] [xbp-138h]
  NSSet *v25; // [xsp+30h] [xbp-130h]
  void *v26; // [xsp+38h] [xbp-128h]
  __int128 v27; // [xsp+40h] [xbp-120h] BYREF
  __int128 v28; // [xsp+50h] [xbp-110h]
  __int128 v29; // [xsp+60h] [xbp-100h]
  __int128 v30; // [xsp+70h] [xbp-F0h]
  _BYTE v31[128]; // [xsp+80h] [xbp-E0h] BYREF

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(
         +[NSSet setWithObjects:](
           &OBJC_CLASS___NSSet,
           "setWithObjects:",
           CFSTR("accept-encoding"),
           CFSTR("referer"),
           CFSTR("host"),
           CFSTR("content-length"),
           0));
  v27 = 0u;
  v28 = 0u;
  v29 = 0u;
  v30 = 0u;
  v6 = objc_retain(v4);
  v7 = objc_msgSend(v6, "countByEnumeratingWithState:objects:count:", &v27, v31, 16);
  if ( !v7 )
  {
    objc_release(v6);
LABEL_29:
    -[DLWXHTTPConfig setHeaders:](self, "setHeaders:", __NSArray0__);
    v21 = 0;
    goto LABEL_30;
  }
  v8 = v7;
  v25 = v5;
  v26 = 0;
  v9 = *(_QWORD *)v28;
  v24 = self;
  do
  {
    for ( i = 0; i != v8; i = (char *)i + 1 )
    {
      if ( *(_QWORD *)v28 != v9 )
        objc_enumerationMutation(v6);
      v11 = *(void **)(*((_QWORD *)&v27 + 1) + 8LL * (_QWORD)i);
      if ( objc_msgSend(v11, "length") && ((unsigned int)objc_msgSend(v11, "hasPrefix:", CFSTR(":")) & 1) == 0 )
      {
        v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "lowercaseString"));
        if ( !-[NSSet containsObject:](v5, "containsObject:", v12) )
        {
          if ( ((unsigned int)objc_msgSend(v12, "isEqualToString:", CFSTR("user-agent")) & 1) == 0 )
            -[DLWXHTTPConfig setHasUserAgent:](self, "setHasUserAgent:", 1);
          if ( (unsigned int)-[DLWXHTTPConfig httpVersion](self, "httpVersion") <= 1 )
            v13 = v11;
          else
            v13 = v12;
          v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "dataUsingEncoding:", 4));
          if ( v14 )
          {
            v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "objectForKeyedSubscript:", v11));
            v16 = objc_opt_class(&OBJC_CLASS___NSString);
            if ( (objc_opt_isKindOfClass(v15, v16) & 1) != 0 )
            {
              v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v15, "dataUsingEncoding:", 4));
              if ( v18 )
              {
                v19 = v26;
                if ( !v26 )
                  v19 = objc_retainAutoreleasedReturnValue(+[NSMutableArray array](&OBJC_CLASS___NSMutableArray, "array"));
                v20 = (void *)objc_opt_new(&OBJC_CLASS___DLWXHTTPHeader, v17);
                objc_msgSend(v20, "setName:", v14);
                objc_msgSend(v20, "setValue:", v18);
                v26 = v19;
                objc_msgSend(v19, "addObject:", v20);
                objc_release(v20);
                self = v24;
              }
              objc_release(v18);
              v5 = v25;
            }
            objc_release(v15);
          }
          objc_release(v14);
        }
        objc_release(v12);
      }
    }
    v8 = objc_msgSend(v6, "countByEnumeratingWithState:objects:count:", &v27, v31, 16);
  }
  while ( v8 );
  objc_release(v6);
  v21 = v26;
  if ( !v26 )
    goto LABEL_29;
  v22 = objc_msgSend(v26, "copy");
  -[DLWXHTTPConfig setHeaders:](self, "setHeaders:", v22);
  v23 = v22;
  v5 = v25;
  objc_release(v23);
LABEL_30:
  objc_release(v5);
  objc_release(v21);
  objc_release(v6);
}
