// -[DLWDohSocket dnsSocket:didReceiveData:fromServer:] @ 0x1001a944c size=0x16c
void __cdecl -[DLWDohSocket dnsSocket:didReceiveData:fromServer:](DLWDohSocket *self, SEL a2, id a3, id a4, id a5)
{
  id v7; // x19
  id v8; // x20
  NSMutableIndexSet *v9; // x22
  unsigned int v10; // w23
  NSMutableIndexSet *v11; // x22
  NSMutableIndexSet *v12; // x22
  DLWDNSSocketDelegate *v13; // x22
  DLWDNSSocketDelegate *v14; // x22
  unsigned __int16 v15; // [xsp+Eh] [xbp-32h] BYREF

  v7 = objc_retain(a4);
  v8 = objc_retain(a5);
  ++self->_h3Query;
  v15 = 0;
  objc_msgSend(v7, "getBytes:length:", &v15, 2);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWDohSocket querySet](self, "querySet"));
  v10 = (unsigned int)-[NSMutableIndexSet containsIndex:](v9, "containsIndex:", v15);
  objc_release(v9);
  if ( v10 )
  {
    -[DLWDNSBaseSocket setRxPackets:](
      self,
      "setRxPackets:",
      (char *)-[DLWDNSBaseSocket rxPackets](self, "rxPackets") + 1);
    v11 = objc_retainAutoreleasedReturnValue(-[DLWDohSocket querySet](self, "querySet"));
    -[NSMutableIndexSet removeIndex:](v11, "removeIndex:", v15);
    objc_release(v11);
    v12 = objc_retainAutoreleasedReturnValue(-[DLWDohSocket h3QuerySet](self, "h3QuerySet"));
    -[NSMutableIndexSet removeIndex:](v12, "removeIndex:", v15);
    objc_release(v12);
    self->flags |= 0x2000u;
    v13 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket delegate](self, "delegate"));
    objc_release(v13);
    if ( v13 )
    {
      v14 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket delegate](self, "delegate"));
      -[DLWDNSSocketDelegate dnsSocket:didReceiveData:fromServer:](
        v14,
        "dnsSocket:didReceiveData:fromServer:",
        self,
        v7,
        v8);
      objc_release(v14);
    }
  }
  objc_release(v8);
  objc_release(v7);
}