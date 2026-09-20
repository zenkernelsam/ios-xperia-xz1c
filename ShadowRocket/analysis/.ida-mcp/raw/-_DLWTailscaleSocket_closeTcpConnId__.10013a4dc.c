// -[DLWTailscaleSocket closeTcpConnId:] @ 0x10013a4dc
// local variable allocation has failed, the output may be wrong!
int __cdecl -[DLWTailscaleSocket closeTcpConnId:](DLWTailscaleSocket *self, SEL a2, int a3)
{
  __int64 v3; // x19
  NSMutableDictionary *v5; // x22
  NSNumber *v6; // x23
  void *v7; // x20
  NSMutableDictionary *v8; // x21
  NSNumber *v9; // x19

  v3 = *(_QWORD *)&a3;
  v5 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket tcpConnections](self, "tcpConnections"));
  v6 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", v3));
  v7 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v5, "objectForKeyedSubscript:", v6));
  objc_release(v6);
  objc_release(v5);
  if ( v7 )
  {
    objc_msgSend(v7, "close");
    v8 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket tcpConnections](self, "tcpConnections"));
    v9 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", v3));
    -[NSMutableDictionary removeObjectForKey:](v8, "removeObjectForKey:", v9);
    objc_release(v9);
    objc_release(v8);
  }
  objc_release(v7);
  return 0;
}
