// -[DLWWebKitRuntime _loadBlankPageAndBootstrap:] @ 0x100126a24
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWWebKitRuntime _loadBlankPageAndBootstrap:](DLWWebKitRuntime *self, SEL a2, bool a3)
{
  _BOOL8 v3; // x20
  WKWebView *v5; // x21
  WKWebView *v6; // x20
  WKWebView *v7; // x19
  NSURL *v8; // x20
  id v9; // x0

  v3 = a3;
  v5 = objc_retainAutoreleasedReturnValue(-[DLWWebKitRuntime webView](self, "webView"));
  objc_release(v5);
  if ( v5 )
  {
    -[DLWWebKitRuntime setReady:](self, "setReady:", 0);
    -[DLWWebKitRuntime setPageLoaded:](self, "setPageLoaded:", 0);
    -[DLWWebKitRuntime setRuntimeLoading:](self, "setRuntimeLoading:", 0);
    -[DLWWebKitRuntime setBootstrapAfterPageLoad:](self, "setBootstrapAfterPageLoad:", v3);
    -[DLWWebKitRuntime setAllowsInternalNavigation:](self, "setAllowsInternalNavigation:", 1);
    -[DLWWebKitRuntime setPageGeneration:](
      self,
      "setPageGeneration:",
      (char *)-[DLWWebKitRuntime pageGeneration](self, "pageGeneration") + 1);
    v6 = objc_retainAutoreleasedReturnValue(-[DLWWebKitRuntime webView](self, "webView"));
    -[WKWebView stopLoading](v6, "stopLoading");
    objc_release(v6);
    v7 = objc_retainAutoreleasedReturnValue(-[DLWWebKitRuntime webView](self, "webView"));
    v8 = objc_retainAutoreleasedReturnValue(+[NSURL URLWithString:](&OBJC_CLASS___NSURL, "URLWithString:", CFSTR("about:blank")));
    v9 = objc_unsafeClaimAutoreleasedReturnValue(-[WKWebView loadHTMLString:baseURL:](v7, "loadHTMLString:baseURL:", CFSTR("<html><body></body></html>"), v8));
    objc_release(v8);
    objc_release(v7);
  }
}
