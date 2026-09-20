// -[DLWWebKitRuntime webView:createWebViewWithConfiguration:forNavigationAction:windowFeatures:] @ 0x100127ee8
id __cdecl -[DLWWebKitRuntime webView:createWebViewWithConfiguration:forNavigationAction:windowFeatures:](
        DLWWebKitRuntime *self,
        SEL a2,
        id a3,
        id a4,
        id a5,
        id a6)
{
  DLWLogger *v6; // x19

  if ( byte_100804E10 == 1 )
  {
    v6 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance", a3, a4, a5, a6));
    -[DLWLogger log:format:](v6, "log:format:", 3, CFSTR("script webkit cancel create web view with configuration"));
    objc_release(v6);
  }
  return 0;
}
