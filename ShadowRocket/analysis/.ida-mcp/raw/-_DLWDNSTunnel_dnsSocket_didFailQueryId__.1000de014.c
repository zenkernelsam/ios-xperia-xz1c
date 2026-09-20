// -[DLWDNSTunnel dnsSocket:didFailQueryId:] @ 0x1000de014 size=0xb0
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWDNSTunnel dnsSocket:didFailQueryId:](DLWDNSTunnel *self, SEL a2, id a3, unsigned __int16 a4)
{
  __int64 v4; // x20
  id v6; // x19
  DLWDNSQuery *v7; // x22

  v4 = a4;
  v6 = objc_retain(a3);
  v7 = objc_retainAutoreleasedReturnValue(
         +[DLWDNSQuery queryWithDelegate:queryId:resolve:](
           &OBJC_CLASS___DLWDNSQuery,
           "queryWithDelegate:queryId:resolve:",
           self,
           v4,
           0));
  if ( !v7 )
    v7 = objc_retainAutoreleasedReturnValue(
           +[DLWDNSQuery queryWithDelegate:queryId:resolve:](
             &OBJC_CLASS___DLWDNSQuery,
             "queryWithDelegate:queryId:resolve:",
             self,
             v4,
             1));
  if ( -[DLWDNSTunnel fallbackTransportForQuery:queryId:socket:](
         self,
         "fallbackTransportForQuery:queryId:socket:",
         v7,
         v4,
         v6) )
  {
    -[DLWDNSQuery delay](v7, "delay");
  }
  objc_release(v7);
  objc_release(v6);
}