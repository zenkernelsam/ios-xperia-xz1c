// -[DLWKcpSession setupSnappy] @ 0x10016c6cc size=0xd4
void __cdecl -[DLWKcpSession setupSnappy](DLWKcpSession *self, SEL a2)
{
  DLWSnappyStreamReader *v3; // x20
  DLWSnappyStreamWriter *v4; // x20
  _QWORD v5[5]; // [xsp+0h] [xbp-80h] BYREF
  _QWORD v6[5]; // [xsp+28h] [xbp-58h] BYREF

  v6[0] = _NSConcreteStackBlock;
  v6[1] = 3254779904LL;
  v6[2] = sub_10016C7C8;
  v6[3] = &unk_10071CCC0;
  v6[4] = self;
  v3 = -[DLWSnappyStreamReader initWithBlock:](objc_alloc(&OBJC_CLASS___DLWSnappyStreamReader), "initWithBlock:", v6);
  -[DLWKcpSession setReader:](self, "setReader:", v3);
  objc_release(v3);
  v5[0] = _NSConcreteStackBlock;
  v5[1] = 3254779904LL;
  v5[2] = sub_10016C7E8;
  v5[3] = &unk_10071CCC0;
  v5[4] = self;
  v4 = -[DLWSnappyStreamWriter initWithBlock:](objc_alloc(&OBJC_CLASS___DLWSnappyStreamWriter), "initWithBlock:", v5);
  -[DLWKcpSession setWriter:](self, "setWriter:", v4);
  objc_release(v4);
}