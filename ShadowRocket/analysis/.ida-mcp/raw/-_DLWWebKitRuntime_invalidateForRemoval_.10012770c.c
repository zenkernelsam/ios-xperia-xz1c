// -[DLWWebKitRuntime invalidateForRemoval] @ 0x10012770c
void __cdecl -[DLWWebKitRuntime invalidateForRemoval](DLWWebKitRuntime *self, SEL a2)
{
  _QWORD block[5]; // [xsp+8h] [xbp-38h] BYREF

  -[DLWWebKitRuntime setDelegate:](self, "setDelegate:", 0);
  -[DLWWebKitRuntime setBusy:](self, "setBusy:", 0);
  -[DLWWebKitRuntime setRefCount:](self, "setRefCount:", 0);
  -[DLWWebKitRuntime setLastUsed:](self, "setLastUsed:", CFAbsoluteTimeGetCurrent());
  if ( +[NSThread isMainThread](&OBJC_CLASS___NSThread, "isMainThread") )
  {
    -[DLWWebKitRuntime _invalidateWebViewOnMain](self, "_invalidateWebViewOnMain");
  }
  else
  {
    block[0] = _NSConcreteStackBlock;
    block[1] = 3254779904LL;
    block[2] = sub_1001277C0;
    block[3] = &unk_100718448;
    block[4] = self;
    dispatch_async((dispatch_queue_t)&_dispatch_main_q, block);
  }
}
