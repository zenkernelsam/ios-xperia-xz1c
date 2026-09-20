// -[DLWWebKitRuntime _createWebView] @ 0x1001267f0
void __cdecl -[DLWWebKitRuntime _createWebView](DLWWebKitRuntime *self, SEL a2)
{
  DLWLogger *v3; // x20
  id v4; // x20
  DLWWeakScriptHandler *v5; // x21
  id v6; // x22
  void *v7; // x0
  WKWebsiteDataStore *v8; // x23
  id v9; // x23
  WKWebView *v10; // x0
  WKWebView *webView; // x8

  if ( byte_100804E10 == 1 )
  {
    v3 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](v3, "log:format:", 3, CFSTR("script webkit create web view"));
    objc_release(v3);
  }
  v4 = objc_alloc_init((Class)&OBJC_CLASS___WKUserContentController);
  v5 = -[DLWWeakScriptHandler initWithTarget:](objc_alloc(&OBJC_CLASS___DLWWeakScriptHandler), "initWithTarget:", self);
  objc_msgSend(v4, "addScriptMessageHandler:name:", v5, CFSTR("jsbridge"));
  v6 = objc_alloc_init((Class)&OBJC_CLASS___WKWebViewConfiguration);
  objc_msgSend(v6, "setUserContentController:", v4);
  objc_msgSend(v6, "setAllowsAirPlayForMediaPlayback:", 0);
  objc_msgSend(v6, "setAllowsInlineMediaPlayback:", 0);
  objc_msgSend(v6, "setMediaTypesRequiringUserActionForPlayback:", -1);
  v7 = objc_msgSend(v6, "setSuppressesIncrementalRendering:", 1);
  if ( qword_1008016C8 != -1 )
    sub_1005219AC(v7);
  objc_msgSend(v6, "setProcessPool:", qword_1008016C0);
  v8 = objc_retainAutoreleasedReturnValue(+[WKWebsiteDataStore nonPersistentDataStore](&OBJC_CLASS___WKWebsiteDataStore, "nonPersistentDataStore"));
  objc_msgSend(v6, "setWebsiteDataStore:", v8);
  objc_release(v8);
  if ( (unsigned int)sub_10051E77C(2, 14, 0, 0) )
  {
    v9 = objc_alloc_init((Class)&OBJC_CLASS___WKWebpagePreferences);
    objc_msgSend(v9, "setAllowsContentJavaScript:", 1);
    objc_msgSend(v6, "setDefaultWebpagePreferences:", v9);
    objc_release(v9);
  }
  v10 = (WKWebView *)objc_msgSend(
                       objc_alloc((Class)&OBJC_CLASS___WKWebView),
                       "initWithFrame:configuration:",
                       v6,
                       CGRectZero.origin.x,
                       CGRectZero.origin.y,
                       CGRectZero.size.width,
                       CGRectZero.size.height);
  webView = self->_webView;
  self->_webView = v10;
  objc_release(webView);
  -[WKWebView setHidden:](self->_webView, "setHidden:", 1);
  -[WKWebView setUserInteractionEnabled:](self->_webView, "setUserInteractionEnabled:", 0);
  -[WKWebView setNavigationDelegate:](self->_webView, "setNavigationDelegate:", self);
  -[WKWebView setUIDelegate:](self->_webView, "setUIDelegate:", self);
  if ( (unsigned int)sub_10051E77C(2, 16, 4, 0) )
    -[WKWebView setInspectable:](self->_webView, "setInspectable:", 0);
  -[DLWWebKitRuntime _loadBlankPageAndBootstrap:](self, "_loadBlankPageAndBootstrap:", 0);
  objc_release(v6);
  objc_release(v5);
  objc_release(v4);
}
