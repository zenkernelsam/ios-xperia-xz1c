// +[GCDAsyncUdpSocket removeStreamListener:] @ 0x10022c068 size=0x90
void __cdecl +[GCDAsyncUdpSocket removeStreamListener:](id a1, SEL a2, id a3)
{
  _QWORD *v3; // x19
  __CFRunLoop *Current; // x20
  __CFReadStream *v5; // x0
  __CFReadStream *v6; // x0
  __CFWriteStream *v7; // x0
  __CFWriteStream *v8; // x0

  v3 = objc_retain(a3);
  Current = CFRunLoopGetCurrent();
  v5 = (__CFReadStream *)v3[40];
  if ( v5 )
    CFReadStreamUnscheduleFromRunLoop(v5, Current, kCFRunLoopDefaultMode);
  v6 = (__CFReadStream *)v3[41];
  if ( v6 )
    CFReadStreamUnscheduleFromRunLoop(v6, Current, kCFRunLoopDefaultMode);
  v7 = (__CFWriteStream *)v3[42];
  if ( v7 )
    CFWriteStreamUnscheduleFromRunLoop(v7, Current, kCFRunLoopDefaultMode);
  v8 = (__CFWriteStream *)v3[43];
  if ( v8 )
    CFWriteStreamUnscheduleFromRunLoop(v8, Current, kCFRunLoopDefaultMode);
  objc_release(v3);
}