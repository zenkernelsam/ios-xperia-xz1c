// -[DLWWebKitRuntime webView:didFinishNavigation:] @ 0x100127c64
void __cdecl -[DLWWebKitRuntime webView:didFinishNavigation:](DLWWebKitRuntime *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x21
  DLWLogger *v8; // x22

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  if ( byte_100804E10 == 1 )
  {
    v8 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](v8, "log:format:", 3, CFSTR("script webkit web content process did finish navigation"));
    objc_release(v8);
  }
  -[DLWWebKitRuntime setPageLoaded:](self, "setPageLoaded:", 1);
  -[DLWWebKitRuntime setAllowsInternalNavigation:](self, "setAllowsInternalNavigation:", 0);
  if ( -[DLWWebKitRuntime bootstrapAfterPageLoad](self, "bootstrapAfterPageLoad") )
  {
    -[DLWWebKitRuntime setBootstrapAfterPageLoad:](self, "setBootstrapAfterPageLoad:", 0);
    -[DLWWebKitRuntime _evaluateRuntimeJS](self, "_evaluateRuntimeJS");
  }
  objc_release(v7);
  objc_release(v6);
}
