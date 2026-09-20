// -[DLWScriptContext request:completionHandler:] @ 0x1001b2490
void __cdecl -[DLWScriptContext request:completionHandler:](DLWScriptContext *self, SEL a2, id a3, id a4)
{
  id v6; // x21
  id v7; // x19
  NSURLSession *v8; // x20
  NSURLSessionDataTask *v9; // x22

  v6 = objc_retain(a4);
  v7 = objc_retain(a3);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWScriptContext proxySession](self, "proxySession"));
  v9 = objc_retainAutoreleasedReturnValue(-[NSURLSession dataTaskWithRequest:completionHandler:](v8, "dataTaskWithRequest:completionHandler:", v7, v6));
  objc_release(v6);
  objc_release(v7);
  objc_release(v8);
  -[NSURLSessionDataTask resume](v9, "resume");
  objc_release(v9);
}
