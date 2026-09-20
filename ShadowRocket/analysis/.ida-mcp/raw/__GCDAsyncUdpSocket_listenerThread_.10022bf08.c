// +[GCDAsyncUdpSocket listenerThread] @ 0x10022bf08 size=0xd0
void __cdecl +[GCDAsyncUdpSocket listenerThread](id a1, SEL a2)
{
  void *v3; // x19
  NSThread *v4; // x21
  NSDate *v5; // x22
  id v6; // x0
  NSRunLoop *v7; // x20

  v3 = objc_autoreleasePoolPush();
  v4 = objc_retainAutoreleasedReturnValue(+[NSThread currentThread](&OBJC_CLASS___NSThread, "currentThread"));
  -[NSThread setName:](v4, "setName:", CFSTR("GCDAsyncUdpSocket-CFStream"));
  objc_release(v4);
  v5 = objc_retainAutoreleasedReturnValue(+[NSDate distantFuture](&OBJC_CLASS___NSDate, "distantFuture"));
  -[NSDate timeIntervalSinceNow](v5, "timeIntervalSinceNow");
  v6 = objc_unsafeClaimAutoreleasedReturnValue(
         +[NSTimer scheduledTimerWithTimeInterval:target:selector:userInfo:repeats:](
           &OBJC_CLASS___NSTimer,
           "scheduledTimerWithTimeInterval:target:selector:userInfo:repeats:",
           a1,
           "ignore:",
           0,
           1));
  objc_release(v5);
  v7 = objc_retainAutoreleasedReturnValue(+[NSRunLoop currentRunLoop](&OBJC_CLASS___NSRunLoop, "currentRunLoop"));
  -[NSRunLoop run](v7, "run");
  objc_release(v7);
  objc_autoreleasePoolPop(v3);
}