// -[DLWDohSocket notifyHTTP3QueryFailed:] @ 0x1001a95b8 size=0x108
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWDohSocket notifyHTTP3QueryFailed:](DLWDohSocket *self, SEL a2, unsigned __int16 a3)
{
  __int64 v3; // x20
  DLWDNSServer *v5; // x19
  __int64 v6; // x23
  NSMutableIndexSet *v7; // x22
  NSMutableIndexSet *v8; // x24
  unsigned int v9; // w23
  DLWDNSSocketDelegate *v10; // x0

  v3 = a3;
  v5 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
  if ( -[DLWDNSServer allowsH3Fallback](v5, "allowsH3Fallback") )
  {
    v6 = __rev16(v3);
    v7 = objc_retainAutoreleasedReturnValue(-[DLWDohSocket querySet](self, "querySet"));
    if ( ((unsigned int)-[NSMutableIndexSet containsIndex:](v7, "containsIndex:", v6) & 1) != 0 )
    {
      v8 = objc_retainAutoreleasedReturnValue(-[DLWDohSocket h3QuerySet](self, "h3QuerySet"));
      v9 = (unsigned int)-[NSMutableIndexSet containsIndex:](v8, "containsIndex:", v6);
      objc_release(v8);
      objc_release(v7);
      objc_release(v5);
      if ( !v9 )
        return;
      v10 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket delegate](self, "delegate"));
      v5 = (DLWDNSServer *)v10;
      if ( v10 )
      {
        if ( (objc_opt_respondsToSelector(v10, "dnsSocket:didFailQueryId:") & 1) != 0 )
          -[DLWDNSServer dnsSocket:didFailQueryId:](v5, "dnsSocket:didFailQueryId:", self, v3);
      }
    }
    else
    {
      objc_release(v7);
    }
  }
  objc_release(v5);
}