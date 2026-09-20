// -[DLWXHTTPSession addStream:] @ 0x10005d310 size=0x90
void __cdecl -[DLWXHTTPSession addStream:](DLWXHTTPSession *self, SEL a2, id a3)
{
  unsigned int v4; // w20
  OS_dispatch_queue *v5; // x21
  _QWORD v6[5]; // [xsp+0h] [xbp-50h] BYREF
  unsigned int v7; // [xsp+28h] [xbp-28h]

  v4 = (unsigned int)objc_msgSend(a3, "streamId");
  v5 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession queue](self, "queue"));
  v6[0] = _NSConcreteStackBlock;
  v6[1] = 3254779904LL;
  v6[2] = sub_10005D3A0;
  v6[3] = &unk_100719848;
  v6[4] = self;
  v7 = v4;
  dispatch_async((dispatch_queue_t)v5, v6);
  objc_release(v5);
}