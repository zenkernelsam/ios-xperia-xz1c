// -[DLWScriptConsoleBridge log:] @ 0x100101e48
void __cdecl -[DLWScriptConsoleBridge log:](DLWScriptConsoleBridge *self, SEL a2, id a3)
{
  id v3; // x19
  JSContext *v4; // x20
  void *v5; // x21
  NSMutableArray *v6; // x22
  id v7; // x23
  void *v8; // x0
  void *v9; // x24
  __int64 v10; // x26
  void *v11; // x28
  NSNull *v12; // x25
  DLWLogger *v13; // x23
  NSString *v14; // x24
  void *v15; // x25
  __int128 v16; // [xsp+10h] [xbp-120h] BYREF
  __int128 v17; // [xsp+20h] [xbp-110h]
  __int128 v18; // [xsp+30h] [xbp-100h]
  __int128 v19; // [xsp+40h] [xbp-F0h]
  _BYTE v20[128]; // [xsp+50h] [xbp-E0h] BYREF

  v3 = objc_retain(a3);
  v4 = objc_retainAutoreleasedReturnValue(+[JSContext currentContext](&OBJC_CLASS___JSContext, "currentContext"));
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "toArray"));
  if ( objc_msgSend(v5, "count") )
  {
    v6 = objc_retainAutoreleasedReturnValue(
           +[NSMutableArray arrayWithCapacity:](
             &OBJC_CLASS___NSMutableArray,
             "arrayWithCapacity:",
             objc_msgSend(v5, "count")));
    v16 = 0u;
    v17 = 0u;
    v18 = 0u;
    v19 = 0u;
    v7 = objc_retain(v5);
    v8 = objc_msgSend(v7, "countByEnumeratingWithState:objects:count:", &v16, v20, 16);
    if ( v8 )
    {
      v9 = v8;
      v10 = *(_QWORD *)v17;
      do
      {
        v11 = 0;
        do
        {
          if ( *(_QWORD *)v17 != v10 )
            objc_enumerationMutation(v7);
          if ( *(_QWORD *)(*((_QWORD *)&v16 + 1) + 8LL * (_QWORD)v11) )
          {
            -[NSMutableArray addObject:](v6, "addObject:");
          }
          else
          {
            v12 = objc_retainAutoreleasedReturnValue(+[NSNull null](&OBJC_CLASS___NSNull, "null"));
            -[NSMutableArray addObject:](v6, "addObject:", v12);
            objc_release(v12);
          }
          v11 = (char *)v11 + 1;
        }
        while ( v9 != v11 );
        v9 = objc_msgSend(v7, "countByEnumeratingWithState:objects:count:", &v16, v20, 16);
      }
      while ( v9 );
    }
    objc_release(v7);
    if ( byte_100804E10 != 1 )
      goto LABEL_20;
    v13 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v14 = objc_retainAutoreleasedReturnValue(-[JSContext name](v4, "name"));
    if ( (unsigned __int64)-[NSMutableArray count](v6, "count") >= 2 )
    {
      -[DLWLogger log:format:](v13, "log:format:", 3, CFSTR("console.log <%@> => %@"), v14, v6, (_QWORD)v16);
    }
    else
    {
      v15 = objc_retainAutoreleasedReturnValue(-[NSMutableArray firstObject](v6, "firstObject"));
      -[DLWLogger log:format:](v13, "log:format:", 3, CFSTR("console.log <%@> => %@"), v14, v15, (_QWORD)v16);
      objc_release(v15);
    }
    objc_release(v14);
LABEL_19:
    objc_release(v13);
LABEL_20:
    objc_release(v6);
    goto LABEL_21;
  }
  if ( byte_100804E10 == 1 )
  {
    v6 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v13 = objc_retainAutoreleasedReturnValue(-[JSContext name](v4, "name"));
    -[NSMutableArray log:format:](v6, "log:format:", 3, CFSTR("console.log <%@> => null"), v13);
    goto LABEL_19;
  }
LABEL_21:
  objc_release(v5);
  objc_release(v4);
  objc_release(v3);
}
