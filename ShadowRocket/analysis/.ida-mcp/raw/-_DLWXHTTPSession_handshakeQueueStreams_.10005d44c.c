// -[DLWXHTTPSession handshakeQueueStreams] @ 0x10005d44c size=0x78
void __cdecl -[DLWXHTTPSession handshakeQueueStreams](DLWXHTTPSession *self, SEL a2)
{
  NSMutableIndexSet *v3; // x20
  _QWORD v4[5]; // [xsp+8h] [xbp-38h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession queueStreamIds](self, "queueStreamIds"));
  v4[0] = _NSConcreteStackBlock;
  v4[1] = 3254779904LL;
  v4[2] = sub_10005D4C4;
  v4[3] = &unk_1007187D0;
  v4[4] = self;
  -[NSMutableIndexSet enumerateIndexesWithOptions:usingBlock:](v3, "enumerateIndexesWithOptions:usingBlock:", 2, v4);
  objc_release(v3);
}