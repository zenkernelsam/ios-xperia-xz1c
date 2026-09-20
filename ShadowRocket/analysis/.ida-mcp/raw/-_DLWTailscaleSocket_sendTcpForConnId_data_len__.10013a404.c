// -[DLWTailscaleSocket sendTcpForConnId:data:len:] @ 0x10013a404
// local variable allocation has failed, the output may be wrong!
int __cdecl -[DLWTailscaleSocket sendTcpForConnId:data:len:](
        DLWTailscaleSocket *self,
        SEL a2,
        int a3,
        const char *a4,
        unsigned __int64 a5)
{
  __int64 v7; // x19
  NSMutableDictionary *v8; // x22
  NSNumber *v9; // x23
  void *v10; // x19
  NSData *v11; // x20
  int v12; // w20

  v7 = *(_QWORD *)&a3;
  v8 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket tcpConnections](self, "tcpConnections"));
  v9 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", v7));
  v10 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v8, "objectForKeyedSubscript:", v9));
  objc_release(v9);
  objc_release(v8);
  if ( v10 )
  {
    v11 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", a4, a5));
    objc_msgSend(v10, "sendData:", v11);
    objc_release(v11);
    v12 = 0;
  }
  else
  {
    v12 = -1;
  }
  objc_release(v10);
  return v12;
}
