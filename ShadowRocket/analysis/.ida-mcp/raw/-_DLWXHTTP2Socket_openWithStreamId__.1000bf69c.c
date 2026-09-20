// -[DLWXHTTP2Socket openWithStreamId:] @ 0x1000bf69c
// local variable allocation has failed, the output may be wrong!
bool __cdecl -[DLWXHTTP2Socket openWithStreamId:](DLWXHTTP2Socket *self, SEL a2, unsigned int a3)
{
  __int64 v3; // x19
  DLWXHTTPConfig *v5; // x21
  unsigned int v6; // w22

  v3 = *(_QWORD *)&a3;
  v5 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
  v6 = -[DLWXHTTPConfig isPacketUp](v5, "isPacketUp");
  objc_release(v5);
  if ( v6 )
    return -[DLWXHTTP2Socket openPacketWithStreamId:](self, "openPacketWithStreamId:", v3);
  else
    return -[DLWXHTTP2Socket openStreamWithStreamId:](self, "openStreamWithStreamId:", v3);
}
