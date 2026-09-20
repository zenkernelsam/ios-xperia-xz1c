// -[DLWWebKitRuntime hardReset] @ 0x100127a5c
void __cdecl -[DLWWebKitRuntime hardReset](DLWWebKitRuntime *self, SEL a2)
{
  _QWORD block[5]; // [xsp+8h] [xbp-38h] BYREF

  -[DLWWebKitRuntime setBusy:](self, "setBusy:", 0);
  -[DLWWebKitRuntime setRefCount:](self, "setRefCount:", 0);
  -[DLWWebKitRuntime setLastUsed:](self, "setLastUsed:", CFAbsoluteTimeGetCurrent());
  block[0] = _NSConcreteStackBlock;
  block[1] = 3254779904LL;
  block[2] = sub_100127AE0;
  block[3] = &unk_100718448;
  block[4] = self;
  dispatch_async((dispatch_queue_t)&_dispatch_main_q, block);
}
