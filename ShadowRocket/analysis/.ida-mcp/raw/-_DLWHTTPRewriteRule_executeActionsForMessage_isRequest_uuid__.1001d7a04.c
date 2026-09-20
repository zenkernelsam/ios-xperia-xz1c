// -[DLWHTTPRewriteRule executeActionsForMessage:isRequest:uuid:] @ 0x1001d7a04
// local variable allocation has failed, the output may be wrong!
bool __cdecl -[DLWHTTPRewriteRule executeActionsForMessage:isRequest:uuid:](
        DLWHTTPRewriteRule *self,
        SEL a2,
        id a3,
        bool a4,
        id a5)
{
  _BOOL8 v6; // x24
  id v8; // x19
  NSMutableArray *v9; // x0
  NSMutableArray *v10; // x21
  void *v11; // x0
  bool v12; // w26
  void *v13; // x25
  char v14; // w27
  void *v15; // x22
  __int64 v16; // x28
  void *i; // x20
  void *v18; // x26
  void *v19; // x0
  void *v20; // x27
  void *v21; // x26
  NSMutableArray *v22; // x0
  NSMutableArray *v23; // x23
  NSString *v24; // x24
  id v26; // [xsp+8h] [xbp-128h]
  __int128 v27; // [xsp+10h] [xbp-120h] BYREF
  __int128 v28; // [xsp+20h] [xbp-110h]
  __int128 v29; // [xsp+30h] [xbp-100h]
  __int128 v30; // [xsp+40h] [xbp-F0h]
  _BYTE v31[128]; // [xsp+50h] [xbp-E0h] BYREF

  v6 = a4;
  v8 = objc_retain(a3);
  v26 = objc_retain(a5);
  if ( v6 )
    v9 = objc_retainAutoreleasedReturnValue(-[DLWHTTPRewriteRule requestActions](self, "requestActions"));
  else
    v9 = objc_retainAutoreleasedReturnValue(-[DLWHTTPRewriteRule responseActions](self, "responseActions"));
  v29 = 0u;
  v30 = 0u;
  v27 = 0u;
  v28 = 0u;
  v10 = objc_retain(v9);
  v11 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
          v10,
          "countByEnumeratingWithState:objects:count:",
          &v27,
          v31,
          16);
  v12 = v11 == 0;
  if ( v11 )
  {
    v13 = v11;
    v14 = 0;
    v15 = 0;
    v16 = *(_QWORD *)v28;
    while ( 2 )
    {
      for ( i = 0; i != v13; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v28 != v16 )
          objc_enumerationMutation(v10);
        v18 = *(void **)(*((_QWORD *)&v27 + 1) + 8LL * (_QWORD)i);
        v19 = objc_msgSend(v18, "actionType");
        if ( v19 == (void *)1 )
        {
          if ( !((v15 != 0) | v14 & 1) )
          {
            v20 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "unzipBody"));
            v15 = objc_msgSend(objc_alloc((Class)&OBJC_CLASS___NSString), "initWithData:encoding:", v20, 4);
            objc_release(v20);
            v14 = 1;
          }
          if ( v15 )
          {
            v21 = objc_retainAutoreleasedReturnValue(objc_msgSend(v18, "executeWithString:", v15));
            objc_release(v15);
            v15 = v21;
          }
        }
        else
        {
          if ( v19 )
          {
            -[DLWHTTPRewriteRule executeMockAction:message:](self, "executeMockAction:message:", v18, v8);
            v12 = 0;
            goto LABEL_24;
          }
          -[DLWHTTPRewriteRule executeHeaderAction:message:isRequest:uuid:](
            self,
            "executeHeaderAction:message:isRequest:uuid:",
            v18,
            v8,
            v6,
            v26);
        }
      }
      v13 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
              v10,
              "countByEnumeratingWithState:objects:count:",
              &v27,
              v31,
              16);
      if ( v13 )
        continue;
      break;
    }
    objc_release(v10);
    if ( ((unsigned __int8)v14 & (v15 != 0)) != 1 )
    {
      v12 = 1;
      goto LABEL_26;
    }
    v22 = objc_retainAutoreleasedReturnValue(objc_msgSend(v15, "dataUsingEncoding:", 4));
    v23 = v22;
    if ( v22 )
    {
      v24 = objc_retainAutoreleasedReturnValue(
              +[NSString stringWithFormat:](
                &OBJC_CLASS___NSString,
                "stringWithFormat:",
                CFSTR("%lu"),
                -[NSMutableArray length](v22, "length")));
      objc_msgSend(v8, "setHeaderField:value:", CFSTR("Content-Length"), v24);
      objc_msgSend(v8, "setBody:", v23);
      objc_release(v24);
    }
    v12 = 1;
  }
  else
  {
    v15 = 0;
LABEL_24:
    v23 = v10;
  }
  objc_release(v23);
LABEL_26:
  objc_release(v10);
  objc_release(v15);
  objc_release(v26);
  objc_release(v8);
  return v12;
}
