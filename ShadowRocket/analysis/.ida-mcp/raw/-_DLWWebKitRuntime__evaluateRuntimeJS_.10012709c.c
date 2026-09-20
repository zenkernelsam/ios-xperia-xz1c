// -[DLWWebKitRuntime _evaluateRuntimeJS] @ 0x10012709c
void __cdecl -[DLWWebKitRuntime _evaluateRuntimeJS](DLWWebKitRuntime *self, SEL a2)
{
  WKWebView *v3; // x0
  WKWebView *v4; // x20
  unsigned int v5; // w21
  id v6; // x20
  unsigned __int64 v7; // x21
  WKWebView *v8; // x22
  void *v9; // x0
  DLWLogger *v10; // x21
  NSDictionary *v11; // x23
  NSError *v12; // x21
  _QWORD v13[6]; // [xsp+8h] [xbp-78h] BYREF
  NSErrorUserInfoKey v14; // [xsp+38h] [xbp-48h] BYREF
  const __CFString *v15; // [xsp+40h] [xbp-40h] BYREF

  if ( !-[DLWWebKitRuntime ready](self, "ready") && !-[DLWWebKitRuntime runtimeLoading](self, "runtimeLoading") )
  {
    v3 = objc_retainAutoreleasedReturnValue(-[DLWWebKitRuntime webView](self, "webView"));
    if ( v3 )
    {
      v4 = v3;
      v5 = -[DLWWebKitRuntime pageLoaded](self, "pageLoaded");
      objc_release(v4);
      if ( v5 )
      {
        v6 = objc_retainAutoreleasedReturnValue(-[DLWWebKitRuntime runtimeJS](self, "runtimeJS"));
        if ( objc_msgSend(v6, "length") )
        {
          v7 = -[DLWWebKitRuntime pageGeneration](self, "pageGeneration");
          -[DLWWebKitRuntime setRuntimeLoading:](self, "setRuntimeLoading:", 1);
          v8 = objc_retainAutoreleasedReturnValue(-[DLWWebKitRuntime webView](self, "webView"));
          v13[0] = _NSConcreteStackBlock;
          v13[1] = 3254779904LL;
          v13[2] = sub_1001272A4;
          v13[3] = &unk_10071BC80;
          v13[4] = self;
          v13[5] = v7;
          -[WKWebView evaluateJavaScript:completionHandler:](v8, "evaluateJavaScript:completionHandler:", v6, v13);
          v9 = v8;
        }
        else
        {
          if ( byte_100804E10 == 1 )
          {
            v10 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
            -[DLWLogger log:format:](v10, "log:format:", 3, CFSTR("script webkit runtime js not found"));
            objc_release(v10);
          }
          v14 = NSLocalizedDescriptionKey;
          v15 = CFSTR("runtime.js not found");
          v11 = objc_retainAutoreleasedReturnValue(
                  +[NSDictionary dictionaryWithObjects:forKeys:count:](
                    &OBJC_CLASS___NSDictionary,
                    "dictionaryWithObjects:forKeys:count:",
                    &v15,
                    &v14,
                    1));
          v12 = objc_retainAutoreleasedReturnValue(
                  +[NSError errorWithDomain:code:userInfo:](
                    &OBJC_CLASS___NSError,
                    "errorWithDomain:code:userInfo:",
                    WKErrorDomain,
                    4,
                    v11));
          objc_release(v11);
          -[DLWWebKitRuntime _failPendingJavaScriptsWithError:](self, "_failPendingJavaScriptsWithError:", v12);
          v9 = v12;
        }
        objc_release(v9);
        objc_release(v6);
      }
    }
  }
}
