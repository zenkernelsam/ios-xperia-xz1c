// -[DLWDohSocket dnsSocket:didFailQueryId:] @ 0x1001a96c0 size=0x78
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWDohSocket dnsSocket:didFailQueryId:](DLWDohSocket *self, SEL a2, id a3, unsigned __int16 a4)
{
  __int64 v4; // x19
  DLWDoqSocket *v6; // x21
  DLWDoqSocket *v7; // x22

  v4 = a4;
  v6 = (DLWDoqSocket *)objc_retain(a3);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWDohSocket quic](self, "quic"));
  objc_release(v6);
  objc_release(v7);
  if ( v7 == v6 )
    -[DLWDohSocket notifyHTTP3QueryFailed:](self, "notifyHTTP3QueryFailed:", v4);
}