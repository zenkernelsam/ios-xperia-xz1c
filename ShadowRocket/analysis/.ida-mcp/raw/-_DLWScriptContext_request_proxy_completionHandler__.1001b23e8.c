// -[DLWScriptContext request:proxy:completionHandler:] @ 0x1001b23e8
void __cdecl -[DLWScriptContext request:proxy:completionHandler:](
        DLWScriptContext *self,
        SEL a2,
        id a3,
        bool a4,
        id a5)
{
  id v8; // x19
  id v9; // x20
  NSURLSession *v10; // x0
  NSURLSession *v11; // x21
  NSURLSessionDataTask *v12; // x22

  v8 = objc_retain(a5);
  v9 = objc_retain(a3);
  if ( a4 )
    v10 = objc_retainAutoreleasedReturnValue(-[DLWScriptContext proxySession](self, "proxySession"));
  else
    v10 = objc_retainAutoreleasedReturnValue(-[DLWScriptContext session](self, "session"));
  v11 = v10;
  v12 = objc_retainAutoreleasedReturnValue(-[NSURLSession dataTaskWithRequest:completionHandler:](v10, "dataTaskWithRequest:completionHandler:", v9, v8));
  objc_release(v8);
  objc_release(v9);
  objc_release(v11);
  -[NSURLSessionDataTask resume](v12, "resume");
  objc_release(v12);
}
