// -[DLWGostBackend backendParseData:] @ 0x10007f128 size=0x450
signed __int64 __cdecl -[DLWGostBackend backendParseData:](DLWGostBackend *self, SEL a2, id a3)
{
  id v4; // x19
  unsigned __int8 *v5; // x27
  char *v6; // x0
  char *v7; // x22
  unsigned __int8 *v8; // x21
  __int64 v9; // x24
  int v10; // w0
  DLWGostBackend *v11; // x0
  __int64 v12; // x2
  DLWLogger *v13; // x24
  DLWServer *v14; // x25
  NSString *v15; // x26
  signed __int64 v16; // x20
  DLWLogger *v17; // x21
  DLWServer *v18; // x22
  NSString *v19; // x23
  DLWLogger *v20; // x21
  DLWServer *v21; // x20
  NSString *v22; // x22
  __int64 v24; // [xsp+8h] [xbp-58h]

  v4 = objc_retain(a3);
  v5 = (unsigned __int8 *)objc_msgSend(objc_retainAutorelease(v4), "bytes");
  v6 = (char *)objc_msgSend(v4, "length");
  if ( !v6 )
  {
    v8 = v5;
LABEL_21:
    v16 = v8 - v5;
    goto LABEL_44;
  }
  v7 = v6;
  v8 = v5;
  while ( 1 )
  {
    v9 = *v8;
    v10 = -[DLWGostBackend state](self, "state");
    if ( v10 <= 1 )
      break;
    switch ( v10 )
    {
      case 2:
        v11 = self;
        v12 = 3;
        goto LABEL_13;
      case 3:
        v11 = self;
        v12 = 4;
LABEL_13:
        -[DLWGostBackend setState:](v11, "setState:", v12);
LABEL_15:
        ++v8;
        --v7;
        break;
      case 4:
        goto LABEL_21;
    }
LABEL_16:
    if ( !v7 )
      goto LABEL_21;
  }
  if ( v10 )
  {
    if ( v10 == 1 )
    {
      -[DLWGostBackend setState:](self, "setState:", 2);
      if ( !(_DWORD)v9 )
      {
        if ( byte_100804E10 )
        {
          v13 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v14 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
          v15 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v14, "uuid"));
          -[DLWLogger log:format:](v13, "log:format:", 3, CFSTR("backend gost relay <%@> StatusOK"), v15);
          objc_release(v15);
          objc_release(v14);
          objc_release(v13);
        }
        goto LABEL_15;
      }
      if ( (int)v9 <= 2 )
      {
        if ( (_DWORD)v9 == 1 )
        {
          if ( !byte_100804E10 )
            goto LABEL_42;
          v17 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v18 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
          v19 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v18, "uuid"));
          -[DLWLogger log:format:](v17, "log:format:", 3, CFSTR("backend gost relay <%@> StatusBadRequest"), v19, v24);
        }
        else
        {
          if ( !byte_100804E10 )
            goto LABEL_42;
          v17 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v18 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
          v19 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v18, "uuid"));
          -[DLWLogger log:format:](v17, "log:format:", 3, CFSTR("backend gost relay <%@> StatusUnauthorized"), v19, v24);
        }
      }
      else
      {
        switch ( (_DWORD)v9 )
        {
          case 3:
            if ( !byte_100804E10 )
              goto LABEL_42;
            v17 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
            v18 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
            v19 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v18, "uuid"));
            -[DLWLogger log:format:](v17, "log:format:", 3, CFSTR("backend gost relay <%@> StatusForbidden"), v19, v24);
            break;
          case 4:
            if ( !byte_100804E10 )
              goto LABEL_42;
            v17 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
            v18 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
            v19 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v18, "uuid"));
            -[DLWLogger log:format:](v17, "log:format:", 3, CFSTR("backend gost relay <%@> StatusTimeout"), v19, v24);
            break;
          case 5:
            if ( byte_100804E10 )
            {
              v17 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
              v18 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
              v19 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v18, "uuid"));
              -[DLWLogger log:format:](
                v17,
                "log:format:",
                3,
                CFSTR("backend gost relay <%@> StatusServiceUnavailable"),
                v19,
                v24);
              break;
            }
LABEL_42:
            -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 4);
            goto LABEL_43;
          default:
            if ( !byte_100804E10 )
              goto LABEL_42;
            v17 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
            v18 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
            v19 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v18, "uuid"));
            -[DLWLogger log:format:](v17, "log:format:", 3, CFSTR("backend gost relay <%@> StatusService %u"), v19, v9);
            break;
        }
      }
      objc_release(v19);
      objc_release(v18);
      objc_release(v17);
      goto LABEL_42;
    }
    goto LABEL_16;
  }
  -[DLWGostBackend setState:](self, "setState:", 1);
  if ( (_DWORD)v9 == 1 )
    goto LABEL_15;
  -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 4);
  if ( byte_100804E10 == 1 )
  {
    v20 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v21 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    v22 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v21, "uuid"));
    -[DLWLogger log:format:](v20, "log:format:", 3, CFSTR("backend gost relay <%@> version => %d"), v22, v9);
    objc_release(v22);
    objc_release(v21);
    objc_release(v20);
  }
LABEL_43:
  v16 = -1;
LABEL_44:
  objc_release(v4);
  return v16;
}