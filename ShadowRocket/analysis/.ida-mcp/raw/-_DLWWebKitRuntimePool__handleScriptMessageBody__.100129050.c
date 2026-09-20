// -[DLWWebKitRuntimePool _handleScriptMessageBody:] @ 0x100129050
void __cdecl -[DLWWebKitRuntimePool _handleScriptMessageBody:](DLWWebKitRuntimePool *self, SEL a2, id a3)
{
  id v4; // x19
  void *v5; // x20
  unsigned int v6; // w24
  void *v7; // x20
  __int64 v8; // x25
  void *v9; // x20
  __int64 v10; // x0
  void *v11; // x21
  id v12; // x22
  void *v13; // x21
  void *v14; // x0
  void *v15; // x22
  const __CFString *v16; // x2
  __int64 v17; // x0
  DLWScriptHttpApi *v18; // x24
  void *v19; // x25
  void *v20; // x26
  void *v21; // x27
  void *v22; // x0
  NSMutableDictionary *v23; // x23
  void *v24; // x25
  void *v25; // x26
  const __CFString *v26; // x23
  NSArray *v27; // x24
  NSData *v28; // x24
  DLWLogger *v29; // x0
  DLWLogger *v30; // x25
  _QWORD v31[5]; // [xsp+18h] [xbp-98h] BYREF
  id v32; // [xsp+40h] [xbp-70h]
  id v33; // [xsp+48h] [xbp-68h]
  __int64 v34; // [xsp+50h] [xbp-60h] BYREF

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("type")));
  v6 = (unsigned int)objc_msgSend(v5, "intValue");
  objc_release(v5);
  v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("method")));
  v8 = (__int64)objc_msgSend(v7, "integerValue");
  objc_release(v7);
  v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("params")));
  if ( v6 == 2 )
  {
    v10 = objc_opt_class(&OBJC_CLASS___NSString);
    if ( (objc_opt_isKindOfClass(v9, v10) & 1) != 0 )
    {
      v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "dataUsingEncoding:", 4));
      v12 = objc_retainAutoreleasedReturnValue(
              +[NSJSONSerialization JSONObjectWithData:options:error:](
                &OBJC_CLASS___NSJSONSerialization,
                "JSONObjectWithData:options:error:",
                v11,
                0,
                0));
      objc_release(v9);
      objc_release(v11);
      v9 = v12;
    }
  }
  v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("callbackId")));
  v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("id")));
  v15 = v14;
  if ( v8 <= 5 )
  {
    if ( v8 > 2 )
    {
      if ( v8 == 3 )
      {
        v16 = CFSTR("GET");
      }
      else if ( v8 == 4 )
      {
        v16 = CFSTR("POST");
      }
      else
      {
        v16 = CFSTR("HEAD");
      }
      goto LABEL_30;
    }
    if ( v8 != 1 )
    {
      if ( v8 != 2 )
        goto LABEL_31;
      -[DLWWebKitRuntimePool handleDone:messageId:](self, "handleDone:messageId:", v9, v14);
      goto LABEL_49;
    }
    if ( v14 )
    {
      v23 = objc_retainAutoreleasedReturnValue(-[DLWWebKitRuntimePool map](self, "map"));
      v24 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v23, "objectForKeyedSubscript:", v15));
      objc_release(v23);
      if ( v24 )
      {
        v25 = objc_retainAutoreleasedReturnValue(objc_msgSend(v24, "message"));
        v26 = objc_retainAutoreleasedReturnValue(objc_msgSend(v25, "name"));
        objc_release(v25);
      }
      else
      {
        v26 = &stru_100735290;
      }
      objc_release(v24);
      if ( v6 )
        goto LABEL_38;
    }
    else
    {
      v26 = &stru_100735290;
      if ( v6 )
      {
LABEL_38:
        if ( v6 == 2 )
        {
          if ( byte_100804E10 == 1 )
          {
            v29 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
            v28 = (NSData *)v29;
            if ( !v9 )
            {
              -[DLWLogger log:format:](
                v29,
                "log:format:",
                3,
                CFSTR("script webkit <%@> %@ console.log: %@"),
                v15,
                v26,
                CFSTR("null"));
              goto LABEL_46;
            }
            v30 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "logDescription"));
            -[NSData log:format:](v28, "log:format:", 3, CFSTR("script webkit <%@> %@ console.log: %@"), v15, v26, v30);
            goto LABEL_44;
          }
LABEL_47:
          v22 = (void *)v26;
LABEL_48:
          objc_release(v22);
          goto LABEL_49;
        }
        v28 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBase64String:](&OBJC_CLASS___NSData, "dataWithBase64String:", v9));
        if ( byte_100804E10 == 1 )
        {
          v30 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          -[DLWLogger log:format:](v30, "log:format:", 3, CFSTR("script webkit <%@> %@ console.log: %@"), v15, v26, v28);
LABEL_44:
          objc_release(v30);
        }
LABEL_46:
        objc_release(v28);
        goto LABEL_47;
      }
    }
    if ( byte_100804E10 != 1 )
      goto LABEL_47;
    v28 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[NSData log:format:](v28, "log:format:", 3, CFSTR("script webkit <%@> %@ console.log: %@"), v15, v26, v9);
    goto LABEL_46;
  }
  if ( v8 <= 8 )
  {
    if ( v8 == 6 )
    {
      v16 = CFSTR("DELETE");
    }
    else if ( v8 == 7 )
    {
      v16 = CFSTR("PUT");
    }
    else
    {
      v16 = CFSTR("OPTIONS");
    }
    goto LABEL_30;
  }
  if ( v8 == 9 )
  {
    v16 = CFSTR("PATCH");
LABEL_30:
    -[DLWWebKitRuntimePool handleHttpClient:params:callbackId:messageId:](
      self,
      "handleHttpClient:params:callbackId:messageId:",
      v16,
      v9,
      v13,
      v14);
    goto LABEL_49;
  }
  if ( v8 != 13 )
  {
    if ( v8 == 21 )
    {
      v17 = objc_opt_class(&OBJC_CLASS___NSDictionary);
      if ( (objc_opt_isKindOfClass(v9, v17) & 1) != 0 )
      {
        v18 = objc_retainAutoreleasedReturnValue(+[DLWScriptHttpApi sharedInstance](&OBJC_CLASS___DLWScriptHttpApi, "sharedInstance"));
        v19 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "objectForKeyedSubscript:", CFSTR("method")));
        v20 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "objectForKeyedSubscript:", CFSTR("path")));
        v21 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "objectForKeyedSubscript:", CFSTR("params")));
        v31[0] = _NSConcreteStackBlock;
        v31[1] = 3254779904LL;
        v31[2] = sub_100129654;
        v31[3] = &unk_10071BCF0;
        v31[4] = self;
        v32 = objc_retain(v13);
        v33 = objc_retain(v15);
        -[DLWScriptHttpApi execute:path:params:callback:](v18, "execute:path:params:callback:", v19, v20, v21, v31);
        objc_release(v21);
        objc_release(v20);
        objc_release(v19);
        objc_release(v18);
        objc_release(v33);
        v22 = v32;
      }
      else
      {
        v34 = __NSDictionary0__;
        v27 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", &v34, 1));
        -[DLWWebKitRuntimePool callbackToJS:messageId:arguments:](
          self,
          "callbackToJS:messageId:arguments:",
          v13,
          v15,
          v27);
        v22 = v27;
      }
      goto LABEL_48;
    }
LABEL_31:
    -[DLWWebKitRuntimePool callbackToJS:messageId:arguments:](
      self,
      "callbackToJS:messageId:arguments:",
      v13,
      v14,
      __NSArray0__);
    goto LABEL_49;
  }
  -[DLWWebKitRuntimePool handleNotificationPost:](self, "handleNotificationPost:", v9);
LABEL_49:
  objc_release(v15);
  objc_release(v13);
  objc_release(v9);
  objc_release(v4);
}
