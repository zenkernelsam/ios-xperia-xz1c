// -[DLWXHTTP2Socket submitPayload:withStreamId:] @ 0x1000c0ea0
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWXHTTP2Socket submitPayload:withStreamId:](DLWXHTTP2Socket *self, SEL a2, id a3, unsigned int a4)
{
  __int64 v4; // x19
  id v6; // x21
  DLWXHTTPConfig *v7; // x22
  _BOOL8 v8; // x23

  v4 = *(_QWORD *)&a4;
  v6 = objc_retain(a3);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
  v8 = -[DLWXHTTPConfig isPacketUp](v7, "isPacketUp");
  objc_release(v7);
  -[DLWXHTTP2Socket submitPayload:withStreamId:flags:](self, "submitPayload:withStreamId:flags:", v6, v4, v8);
  objc_release(v6);
}
