// -[DLWProxyStream parseScriptHttpApi] @ 0x100192a74
void __cdecl -[DLWProxyStream parseScriptHttpApi](DLWProxyStream *self, SEL a2)
{
  NSMutableData *v3; // x20
  NSUInteger v4; // x21
  NSMutableData *v5; // x21
  id v6; // x20
  __CFString *v7; // x0
  __CFString *v8; // x21
  __CFString *v9; // x22
  DLWScriptHttpApi *v10; // x21
  NSString *v11; // x23
  id v12; // x4
  _QWORD v13[5]; // [xsp+8h] [xbp-58h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream pendingData](self, "pendingData"));
  v4 = -[NSMutableData length](v3, "length");
  objc_release(v3);
  if ( v4 )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream pendingData](self, "pendingData"));
    v6 = objc_retainAutoreleasedReturnValue(
           +[NSJSONSerialization JSONObjectWithData:options:error:](
             &OBJC_CLASS___NSJSONSerialization,
             "JSONObjectWithData:options:error:",
             v5,
             0,
             0));
    objc_release(v5);
  }
  else
  {
    v6 = 0;
  }
  v7 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream method](self, "method"));
  v8 = v7;
  if ( !v7 )
    v7 = CFSTR("GET");
  v9 = objc_retain(v7);
  objc_release(v8);
  v10 = objc_retainAutoreleasedReturnValue(+[DLWScriptHttpApi sharedInstance](&OBJC_CLASS___DLWScriptHttpApi, "sharedInstance"));
  v11 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream url](self, "url"));
  if ( v6 )
    v12 = v6;
  else
    v12 = (id)__NSDictionary0__;
  v13[0] = _NSConcreteStackBlock;
  v13[1] = 3254779904LL;
  v13[2] = sub_100192BF0;
  v13[3] = &unk_10071B9E0;
  v13[4] = self;
  -[DLWScriptHttpApi execute:path:params:callback:](v10, "execute:path:params:callback:", v9, v11, v12, v13);
  objc_release(v9);
  objc_release(v11);
  objc_release(v10);
  objc_release(v6);
}
