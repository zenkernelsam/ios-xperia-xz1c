// -[DLWWebKitRuntime _invalidateWebViewOnMain] @ 0x100127540
void __cdecl -[DLWWebKitRuntime _invalidateWebViewOnMain](DLWWebKitRuntime *self, SEL a2)
{
  DLWLogger *v3; // x20
  WKWebView *v4; // x20
  WKWebView *webView; // x0
  NSMutableArray *v6; // x19

  if ( byte_100804E10 == 1 )
  {
    v3 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](v3, "log:format:", 3, CFSTR("script webkit invalidate web view"));
    objc_release(v3);
  }
  v4 = objc_retain(self->_webView);
  webView = self->_webView;
  self->_webView = 0;
  objc_release(webView);
  -[DLWWebKitRuntime setReady:](self, "setReady:", 0);
  -[DLWWebKitRuntime setPageLoaded:](self, "setPageLoaded:", 0);
  -[DLWWebKitRuntime setRuntimeLoading:](self, "setRuntimeLoading:", 0);
  -[DLWWebKitRuntime setBootstrapAfterPageLoad:](self, "setBootstrapAfterPageLoad:", 0);
  -[DLWWebKitRuntime setAllowsInternalNavigation:](self, "setAllowsInternalNavigation:", 0);
  -[DLWWebKitRuntime setPageGeneration:](
    self,
    "setPageGeneration:",
    (char *)-[DLWWebKitRuntime pageGeneration](self, "pageGeneration") + 1);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWWebKitRuntime pendingJavaScripts](self, "pendingJavaScripts"));
  -[NSMutableArray removeAllObjects](v6, "removeAllObjects");
  objc_release(v6);
  if ( v4 )
    sub_100127484(v4);
  objc_release(v4);
}
