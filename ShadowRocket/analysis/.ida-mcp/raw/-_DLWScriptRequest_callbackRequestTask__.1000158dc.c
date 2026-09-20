// -[DLWScriptRequest callbackRequestTask:] @ 0x1000158dc
void __cdecl -[DLWScriptRequest callbackRequestTask:](DLWScriptRequest *self, SEL a2, id a3)
{
  id v3; // x20
  void *v4; // x21
  void *v5; // x22
  NSString *v6; // x19
  NSArray *v7; // x21
  NSString *v8; // [xsp+10h] [xbp-30h] BYREF

  v3 = objc_retain(a3);
  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "method"));
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "lowercaseString"));
  v6 = objc_retainAutoreleasedReturnValue(
         +[NSString stringWithFormat:](
           &OBJC_CLASS___NSString,
           "stringWithFormat:",
           CFSTR("$httpClient.%@(URL<String> or options<Object>, callback<Function>)"),
           v5));
  objc_release(v5);
  objc_release(v4);
  v8 = v6;
  v7 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", &v8, 1));
  objc_msgSend(v3, "callWithArguments:", v7);
  objc_release(v3);
  objc_release(v7);
  objc_release(v6);
}
