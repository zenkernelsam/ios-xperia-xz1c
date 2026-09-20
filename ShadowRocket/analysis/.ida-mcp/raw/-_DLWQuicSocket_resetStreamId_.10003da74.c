// -[DLWQuicSocket resetStreamId] @ 0x10003da74
void __cdecl -[DLWQuicSocket resetStreamId](DLWQuicSocket *self, SEL a2)
{
  __int64 v3; // x0
  __int64 v4; // x19
  DLWLogger *v5; // x20

  self->streamId = -1;
  v3 = ngtcp2_conn_open_bidi_stream(self->conn, &self->streamId, 0);
  if ( (_DWORD)v3 )
  {
    v4 = v3;
    self->lastError = v3;
    if ( byte_100804E10 == 1 )
    {
      v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](v5, "log:format:", 3, CFSTR("ngtcp2_conn_open_bidi_stream  => %s"), ngtcp2_strerror(v4));
      objc_release(v5);
    }
  }
}
