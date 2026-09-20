// -[DLWWebKitRuntime _destroyWebView] @ 0x100127638
void __cdecl -[DLWWebKitRuntime _destroyWebView](DLWWebKitRuntime *self, SEL a2)
{
  DLWLogger *v3; // x20
  _QWORD block[5]; // [xsp+8h] [xbp-38h] BYREF

  if ( byte_100804E10 == 1 )
  {
    v3 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](v3, "log:format:", 3, CFSTR("script webkit destroy web view"));
    objc_release(v3);
  }
  if ( +[NSThread isMainThread](&OBJC_CLASS___NSThread, "isMainThread") )
  {
    -[DLWWebKitRuntime _invalidateWebViewOnMain](self, "_invalidateWebViewOnMain");
  }
  else
  {
    block[0] = _NSConcreteStackBlock;
    block[1] = 3254779904LL;
    block[2] = sub_100127704;
    block[3] = &unk_100718448;
    block[4] = self;
    dispatch_async((dispatch_queue_t)&_dispatch_main_q, block);
  }
}
