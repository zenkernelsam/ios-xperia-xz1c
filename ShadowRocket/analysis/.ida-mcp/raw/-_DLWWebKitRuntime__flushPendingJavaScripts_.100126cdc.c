// -[DLWWebKitRuntime _flushPendingJavaScripts] @ 0x100126cdc
void __cdecl -[DLWWebKitRuntime _flushPendingJavaScripts](DLWWebKitRuntime *self, SEL a2)
{
  WKWebView *v3; // x0
  WKWebView *v4; // x20
  NSMutableArray *v5; // x21
  void *v6; // x22
  NSMutableArray *v7; // x20
  void *v8; // x21
  NSMutableArray *v9; // x20
  id v10; // x20
  void *v11; // x0
  void *v12; // x21
  __int64 v13; // x25
  void *v14; // x26
  void *v15; // x22
  WKWebView *v16; // x23
  void *v17; // x24
  void *v18; // x22
  __int128 v19; // [xsp+0h] [xbp-120h] BYREF
  __int128 v20; // [xsp+10h] [xbp-110h]
  __int128 v21; // [xsp+20h] [xbp-100h]
  __int128 v22; // [xsp+30h] [xbp-F0h]
  _BYTE v23[128]; // [xsp+48h] [xbp-D8h] BYREF

  if ( -[DLWWebKitRuntime ready](self, "ready") )
  {
    v3 = objc_retainAutoreleasedReturnValue(-[DLWWebKitRuntime webView](self, "webView"));
    if ( v3 )
    {
      v4 = v3;
      v5 = objc_retainAutoreleasedReturnValue(-[DLWWebKitRuntime pendingJavaScripts](self, "pendingJavaScripts"));
      v6 = -[NSMutableArray count](v5, "count");
      objc_release(v5);
      objc_release(v4);
      if ( v6 )
      {
        v7 = objc_retainAutoreleasedReturnValue(-[DLWWebKitRuntime pendingJavaScripts](self, "pendingJavaScripts"));
        v8 = -[NSMutableArray copy](v7, "copy");
        objc_release(v7);
        v9 = objc_retainAutoreleasedReturnValue(-[DLWWebKitRuntime pendingJavaScripts](self, "pendingJavaScripts"));
        -[NSMutableArray removeAllObjects](v9, "removeAllObjects");
        objc_release(v9);
        v21 = 0u;
        v22 = 0u;
        v19 = 0u;
        v20 = 0u;
        v10 = objc_retain(v8);
        v11 = objc_msgSend(v10, "countByEnumeratingWithState:objects:count:", &v19, v23, 16);
        if ( v11 )
        {
          v12 = v11;
          v13 = *(_QWORD *)v20;
          do
          {
            v14 = 0;
            do
            {
              if ( *(_QWORD *)v20 != v13 )
                objc_enumerationMutation(v10);
              v15 = *(void **)(*((_QWORD *)&v19 + 1) + 8LL * (_QWORD)v14);
              v16 = objc_retainAutoreleasedReturnValue(-[DLWWebKitRuntime webView](self, "webView", (_QWORD)v19));
              v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v15, "source"));
              v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v15, "completionHandler"));
              -[WKWebView evaluateJavaScript:completionHandler:](v16, "evaluateJavaScript:completionHandler:", v17, v18);
              objc_release(v18);
              objc_release(v17);
              objc_release(v16);
              v14 = (char *)v14 + 1;
            }
            while ( v12 != v14 );
            v12 = objc_msgSend(v10, "countByEnumeratingWithState:objects:count:", &v19, v23, 16);
          }
          while ( v12 );
        }
        objc_release(v10);
        objc_release(v10);
      }
    }
  }
}
