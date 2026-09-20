// -[DLWChainSocket tcpSocket:didWriteDataWithTag:] @ 0x100084d6c size=0xd4
void __cdecl -[DLWChainSocket tcpSocket:didWriteDataWithTag:](DLWChainSocket *self, SEL a2, id a3, signed __int64 a4)
{
  DLWChainTransport *v6; // x21
  unsigned int v7; // w22
  DLWChainTransport *v8; // x20
  DLWTcpSocket *v9; // x0
  double v10; // d0
  __int64 v11; // x2
  signed __int64 v12; // x3

  v6 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket chainTransport](self, "chainTransport", a3));
  v7 = -[DLWChainTransport isActive](v6, "isActive");
  objc_release(v6);
  if ( v7 )
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket chainTransport](self, "chainTransport"));
    -[DLWChainTransport socketDidWriteDataWithTag:](v8, "socketDidWriteDataWithTag:", a4);
  }
  else
  {
    if ( (a4 & 0xFFFFFFFFFFFFFFFDLL) == 0xFFFFFFFFFFFFFFFCLL )
    {
      v9 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
      v8 = (DLWChainTransport *)v9;
      v10 = -1.0;
      v11 = 2;
      v12 = a4;
    }
    else
    {
      v9 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
      v8 = (DLWChainTransport *)v9;
      v10 = -1.0;
      if ( a4 != -3 )
      {
        -[DLWTcpSocket readDataWithTimeout:tag:](v9, "readDataWithTimeout:tag:", a4, -1.0);
        goto LABEL_9;
      }
      v11 = 4;
      v12 = -3;
    }
    -[DLWTcpSocket readDataToLength:withTimeout:tag:](v9, "readDataToLength:withTimeout:tag:", v11, v12, v10);
  }
LABEL_9:
  objc_release(v8);
}