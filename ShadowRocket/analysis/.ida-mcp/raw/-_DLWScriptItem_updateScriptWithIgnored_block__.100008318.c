// -[DLWScriptItem updateScriptWithIgnored:block:] @ 0x100008318
void __cdecl -[DLWScriptItem updateScriptWithIgnored:block:](DLWScriptItem *self, SEL a2, bool a3, id a4)
{
  id v5; // x19
  id v6; // x22
  NSURL *v7; // x21
  id v8; // x22
  NSMutableURLRequest *v9; // x20
  DLWScriptContext *v10; // x23
  NSURL *v11; // x21
  id v12; // x19
  id v13; // x22
  _QWORD v14[4]; // [xsp+8h] [xbp-78h] BYREF
  id v15; // [xsp+28h] [xbp-58h]
  id v16; // [xsp+30h] [xbp-50h]
  id v17; // [xsp+38h] [xbp-48h]
  id v18; // [xsp+40h] [xbp-40h] BYREF
  id location; // [xsp+48h] [xbp-38h] BYREF

  v5 = objc_retain(a4);
  objc_initWeak(&location, self);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem scriptPath](self, "scriptPath"));
  v7 = objc_retainAutoreleasedReturnValue(+[NSURL URLWithString:](&OBJC_CLASS___NSURL, "URLWithString:", v6));
  objc_release(v6);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem cacheURL](self, "cacheURL"));
  v9 = objc_retainAutoreleasedReturnValue(+[NSMutableURLRequest requestWithURL:](&OBJC_CLASS___NSMutableURLRequest, "requestWithURL:", v7));
  -[NSMutableURLRequest setTimeoutInterval:](v9, "setTimeoutInterval:", 5.0);
  v10 = objc_retainAutoreleasedReturnValue(+[DLWScriptContext sharedInstance](&OBJC_CLASS___DLWScriptContext, "sharedInstance"));
  v14[0] = _NSConcreteStackBlock;
  v14[1] = 3254779904LL;
  v14[2] = sub_1000084E8;
  v14[3] = &unk_100718568;
  objc_copyWeak(&v18, &location);
  v11 = objc_retain(v7);
  v15 = v11;
  v12 = objc_retain(v5);
  v17 = v12;
  v13 = objc_retain(v8);
  v16 = v13;
  -[DLWScriptContext request:completionHandler:](v10, "request:completionHandler:", v9, v14);
  objc_release(v10);
  objc_release(v16);
  objc_release(v17);
  objc_release(v15);
  objc_destroyWeak(&v18);
  objc_release(v9);
  objc_release(v13);
  objc_release(v11);
  objc_destroyWeak(&location);
  objc_release(v12);
}
