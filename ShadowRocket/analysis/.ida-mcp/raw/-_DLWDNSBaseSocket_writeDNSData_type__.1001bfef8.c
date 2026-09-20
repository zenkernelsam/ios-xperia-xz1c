// -[DLWDNSBaseSocket writeDNSData:type:] @ 0x1001bfef8 size=0xe8
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWDNSBaseSocket writeDNSData:type:](DLWDNSBaseSocket *self, SEL a2, id a3, unsigned __int16 a4)
{
  __int64 v4; // x21
  id v6; // x20
  DLWDNSServer *v7; // x22
  id v8; // x23
  unsigned int v9; // w24
  DLWDNSServer *v10; // x22
  id v11; // x23
  void *v12; // x21

  v4 = a4;
  v6 = objc_retain(a3);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
  v8 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer ECS](v7, "ECS"));
  v9 = (unsigned int)objc_msgSend(v8, "supportsType:", v4);
  objc_release(v8);
  objc_release(v7);
  if ( v9 )
  {
    v10 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
    v11 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer ECS](v10, "ECS"));
    v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "dataByApplyingToDNSMessage:type:", v6, v4));
    objc_release(v6);
    objc_release(v11);
    objc_release(v10);
    v6 = v12;
  }
  -[DLWDNSBaseSocket writeData:](self, "writeData:", v6);
  objc_release(v6);
}