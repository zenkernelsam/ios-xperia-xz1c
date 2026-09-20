// -[DLWWebKitRuntime dealloc] @ 0x1001273b4
void __cdecl -[DLWWebKitRuntime dealloc](DLWWebKitRuntime *self, SEL a2)
{
  WKWebView *v3; // x20
  WKWebView *webView; // x0
  objc_super v5; // [xsp+8h] [xbp-48h] BYREF
  _QWORD block[4]; // [xsp+18h] [xbp-38h] BYREF
  id v7; // [xsp+38h] [xbp-18h]

  v3 = objc_retain(self->_webView);
  webView = self->_webView;
  self->_webView = 0;
  objc_release(webView);
  if ( v3 )
  {
    if ( +[NSThread isMainThread](&OBJC_CLASS___NSThread, "isMainThread") )
    {
      sub_100127484(v3);
    }
    else
    {
      block[0] = _NSConcreteStackBlock;
      block[1] = 3254779904LL;
      block[2] = sub_100127538;
      block[3] = &unk_100718448;
      v7 = objc_retain(v3);
      dispatch_async((dispatch_queue_t)&_dispatch_main_q, block);
      objc_release(v7);
    }
  }
  objc_release(v3);
  v5.receiver = self;
  v5.super_class = (Class)&OBJC_CLASS___DLWWebKitRuntime;
  -[DLWWebKitRuntime dealloc](&v5, "dealloc");
}
