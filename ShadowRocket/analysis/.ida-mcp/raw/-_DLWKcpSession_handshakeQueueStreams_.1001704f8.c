// -[DLWKcpSession handshakeQueueStreams] @ 0x1001704f8 size=0xa0
void __cdecl -[DLWKcpSession handshakeQueueStreams](DLWKcpSession *self, SEL a2)
{
  NSMutableIndexSet *v3; // x20
  NSMutableIndexSet *v4; // x20
  _QWORD v5[5]; // [xsp+8h] [xbp-38h] BYREF

  if ( -[DLWKcpSession hasSendSpace](self, "hasSendSpace") )
  {
    v3 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession queueStreamIds](self, "queueStreamIds"));
    v5[0] = _NSConcreteStackBlock;
    v5[1] = 3254779904LL;
    v5[2] = sub_1001705B8;
    v5[3] = &unk_10071CDB0;
    v5[4] = self;
    -[NSMutableIndexSet enumerateIndexesUsingBlock:](v3, "enumerateIndexesUsingBlock:", v5);
    objc_release(v3);
    v4 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession queueStreamIds](self, "queueStreamIds"));
    -[NSMutableIndexSet removeAllIndexes](v4, "removeAllIndexes");
    objc_release(v4);
  }
}