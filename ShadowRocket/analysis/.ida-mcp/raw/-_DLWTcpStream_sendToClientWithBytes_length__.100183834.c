// -[DLWTcpStream sendToClientWithBytes:length:] @ 0x100183834
void __cdecl -[DLWTcpStream sendToClientWithBytes:length:](
        DLWTcpStream *self,
        SEL a2,
        const void *a3,
        unsigned __int64 a4)
{
  NSMutableData *v7; // x22
  NSUInteger v8; // x23
  NSMutableData *v9; // x23
  char *v10; // x22
  NSMutableData *v11; // x24
  char *v12; // x23
  unsigned __int64 v13; // x0
  char *v14; // x3
  NSMutableData *v15; // x22
  int v16; // w8
  unsigned __int64 v17; // x0
  unsigned __int64 v18; // x3
  char *v19; // x2
  DLWTcpStream *v20; // x0

  if ( !-[DLWTcpStream pcb](self, "pcb") )
    return;
  v7 = objc_retainAutoreleasedReturnValue(-[DLWTcpStream remainWriteData](self, "remainWriteData"));
  v8 = -[NSMutableData length](v7, "length");
  objc_release(v7);
  if ( !v8 )
    goto LABEL_9;
  v9 = objc_retainAutoreleasedReturnValue(-[DLWTcpStream remainWriteData](self, "remainWriteData"));
  v10 = (char *)-[NSMutableData bytes](objc_retainAutorelease(v9), "bytes");
  objc_release(v9);
  v11 = objc_retainAutoreleasedReturnValue(-[DLWTcpStream remainWriteData](self, "remainWriteData"));
  v12 = -[NSMutableData length](v11, "length");
  objc_release(v11);
  v13 = -[DLWTcpStream tcpWriteWithBytes:length:](self, "tcpWriteWithBytes:length:", v10, v12);
  if ( !v13 )
    goto LABEL_6;
  v14 = &v12[-v13];
  if ( (unsigned __int64)v12 <= v13 )
  {
    -[DLWTcpStream setRemainWriteData:](self, "setRemainWriteData:", 0, v14);
LABEL_9:
    v16 = 0;
    if ( !a4 )
      return;
    goto LABEL_10;
  }
  v15 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithBytes:length:](&OBJC_CLASS___NSMutableData, "dataWithBytes:length:", &v10[v13], v14));
  -[DLWTcpStream setRemainWriteData:](self, "setRemainWriteData:", v15);
  objc_release(v15);
LABEL_6:
  v16 = 1;
  if ( !a4 )
    return;
LABEL_10:
  if ( v16 || (v17 = -[DLWTcpStream tcpWriteWithBytes:length:](self, "tcpWriteWithBytes:length:", a3, a4)) == 0 )
  {
    v20 = self;
    v19 = (char *)a3;
    v18 = a4;
    goto LABEL_16;
  }
  v18 = a4 - v17;
  if ( a4 > v17 )
  {
    v19 = (char *)a3 + v17;
    v20 = self;
LABEL_16:
    -[DLWTcpStream appendRemainBytes:length:](v20, "appendRemainBytes:length:", v19, v18);
  }
}
