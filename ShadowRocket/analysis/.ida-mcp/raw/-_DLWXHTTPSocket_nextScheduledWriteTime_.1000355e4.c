// -[DLWXHTTPSocket nextScheduledWriteTime] @ 0x1000355e4
unsigned int __cdecl -[DLWXHTTPSocket nextScheduledWriteTime](DLWXHTTPSocket *self, SEL a2)
{
  double v3; // d0
  double Current; // d8
  double v5; // d0
  double v6; // d8

  -[DLWXHTTPSocket lastPostTime](self, "lastPostTime");
  if ( v3 == 0.0 )
    return 0;
  Current = CFAbsoluteTimeGetCurrent();
  -[DLWXHTTPSocket lastPostTime](self, "lastPostTime");
  v6 = (Current - v5) * 1000.0;
  if ( v6 >= (double)-[DLWXHTTPSocket scMinPostsIntervalMs](self, "scMinPostsIntervalMs") )
    return 0;
  else
    return (unsigned int)((double)-[DLWXHTTPSocket scMinPostsIntervalMs](self, "scMinPostsIntervalMs") - v6);
}
