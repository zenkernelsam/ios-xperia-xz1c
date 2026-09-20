// -[DLWMDNSSocket sendResponseForServiceRef:] @ 0x1001c11f0
void __cdecl -[DLWMDNSSocket sendResponseForServiceRef:](DLWMDNSSocket *self, SEL a2, _DNSServiceRef_t *a3)
{
  NSValue *v5; // x19
  NSMutableDictionary *v6; // x23
  void *v7; // x22
  void *v8; // x23
  void *v9; // x24
  void *v10; // x24
  void *v11; // x23
  char *v12; // x24
  void *v13; // x25
  void *v14; // x24
  void *v15; // x0
  void *v16; // x25
  __int64 v17; // x26
  void *v18; // x27
  DLWDNSSocketDelegate *v19; // x24
  DLWDNSServer *v20; // x25
  NSString *v21; // x26
  __int128 v22; // [xsp+0h] [xbp-120h] BYREF
  __int128 v23; // [xsp+10h] [xbp-110h]
  __int128 v24; // [xsp+20h] [xbp-100h]
  __int128 v25; // [xsp+30h] [xbp-F0h]
  _BYTE v26[128]; // [xsp+48h] [xbp-D8h] BYREF

  v5 = objc_retainAutoreleasedReturnValue(+[NSValue valueWithPointer:](&OBJC_CLASS___NSValue, "valueWithPointer:"));
  v6 = objc_retainAutoreleasedReturnValue(-[DLWMDNSSocket queryInfos](self, "queryInfos"));
  v7 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v6, "objectForKeyedSubscript:", v5));
  objc_release(v6);
  if ( v7 )
  {
    v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "answerRecords"));
    v9 = objc_msgSend(v8, "count");
    objc_release(v8);
    if ( v9 )
    {
      v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "queryPacket"));
      v11 = objc_msgSend(v10, "mutableCopy");
      objc_release(v10);
      if ( (unsigned __int64)objc_msgSend(v11, "length") > 0xB )
      {
        v12 = (char *)objc_msgSend(objc_retainAutorelease(v11), "mutableBytes");
        *(_WORD *)v12 = __rev16((unsigned int)objc_msgSend(v7, "queryId"));
        *(_DWORD *)(v12 + 2) = 16810113;
        v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "answerRecords"));
        *((_WORD *)v12 + 3) = bswap32((unsigned int)objc_msgSend(v13, "count")) >> 16;
        objc_release(v13);
        *((_DWORD *)v12 + 2) = 0;
        v24 = 0u;
        v25 = 0u;
        v22 = 0u;
        v23 = 0u;
        v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "answerRecords", 0));
        v15 = objc_msgSend(v14, "countByEnumeratingWithState:objects:count:", &v22, v26, 16);
        if ( v15 )
        {
          v16 = v15;
          v17 = *(_QWORD *)v23;
          do
          {
            v18 = 0;
            do
            {
              if ( *(_QWORD *)v23 != v17 )
                objc_enumerationMutation(v14);
              objc_msgSend(v11, "appendData:", *(_QWORD *)(*((_QWORD *)&v22 + 1) + 8LL * (_QWORD)v18));
              v18 = (char *)v18 + 1;
            }
            while ( v16 != v18 );
            v16 = objc_msgSend(v14, "countByEnumeratingWithState:objects:count:", &v22, v26, 16);
          }
          while ( v16 );
        }
        objc_release(v14);
        -[DLWDNSBaseSocket setRxPackets:](
          self,
          "setRxPackets:",
          (char *)-[DLWDNSBaseSocket rxPackets](self, "rxPackets") + 1);
        v19 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket delegate](self, "delegate"));
        v20 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
        v21 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer address](v20, "address"));
        -[DLWDNSSocketDelegate dnsSocket:didReceiveData:fromServer:](
          v19,
          "dnsSocket:didReceiveData:fromServer:",
          self,
          v11,
          v21);
        objc_release(v21);
        objc_release(v20);
        objc_release(v19);
      }
      -[DLWMDNSSocket removeQueryInfoForServiceRef:](self, "removeQueryInfoForServiceRef:", a3);
      objc_release(v11);
    }
  }
  objc_release(v7);
  objc_release(v5);
}
