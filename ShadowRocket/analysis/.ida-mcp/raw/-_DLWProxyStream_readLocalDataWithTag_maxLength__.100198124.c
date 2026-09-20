// -[DLWProxyStream readLocalDataWithTag:maxLength:] @ 0x100198124
void __cdecl -[DLWProxyStream readLocalDataWithTag:maxLength:](
        DLWProxyStream *self,
        SEL a2,
        signed __int64 a3,
        unsigned __int64 a4)
{
  double v7; // d8
  GCDAsyncSocket *v8; // x21

  -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") | 0x1000000);
  if ( (unsigned __int64)(a3 + 10) > 9 || (v7 = 5.0, ((1LL << ((unsigned __int8)a3 + 10)) & 0x281) == 0) )
  {
    if ( a3 == -19 )
      v7 = 5.0;
    else
      v7 = -1.0;
  }
  v8 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream local](self, "local"));
  -[GCDAsyncSocket readDataWithTimeout:buffer:bufferOffset:maxLength:tag:](
    v8,
    "readDataWithTimeout:buffer:bufferOffset:maxLength:tag:",
    0,
    0,
    a4,
    a3,
    v7);
  objc_release(v8);
}
