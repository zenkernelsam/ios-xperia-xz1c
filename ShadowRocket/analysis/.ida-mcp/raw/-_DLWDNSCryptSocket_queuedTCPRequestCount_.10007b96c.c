// -[DLWDNSCryptSocket queuedTCPRequestCount] @ 0x10007b96c size=0x54
unsigned __int64 __cdecl -[DLWDNSCryptSocket queuedTCPRequestCount](DLWDNSCryptSocket *self, SEL a2)
{
  NSMutableArray *v3; // x20
  _BYTE *v4; // x21
  unsigned __int64 v5; // x19

  v3 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket tcpRequests](self, "tcpRequests"));
  v4 = -[NSMutableArray count](v3, "count");
  v5 = v4 - (_BYTE *)-[DLWDNSCryptSocket tcpRequestHead](self, "tcpRequestHead");
  objc_release(v3);
  return v5;
}