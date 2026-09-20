// -[DLWDNSCryptSocket handleEncryptedResponse:fromTCP:] @ 0x10007da0c size=0x304
void __cdecl -[DLWDNSCryptSocket handleEncryptedResponse:fromTCP:](DLWDNSCryptSocket *self, SEL a2, id a3, bool a4)
{
  _BOOL4 v4; // w26
  id v6; // x0
  void *v7; // x19
  DLWDNSCryptTCPRequest *v8; // x21
  NSData *v9; // x20
  DLWDNSCryptTCPRequest *v10; // x21
  NSData *v11; // x23
  void *v12; // x21
  NSMutableDictionary *v13; // x23
  DLWDNSCryptSession *v14; // x27
  id v15; // x24
  id v16; // x25
  NSMutableDictionary *v17; // x26
  DLWDNSCryptSession *v18; // x26
  DLWDNSSocketDelegate *v19; // x26
  id v20; // x27
  void *v21; // x0
  id v22; // x22
  void *v23; // x27
  id v24; // [xsp+18h] [xbp-58h] BYREF

  v4 = a4;
  v6 = objc_retain(a3);
  v7 = v6;
  if ( v4 )
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket currentTCPRequest](self, "currentTCPRequest"));
    v9 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptTCPRequest nonce](v8, "nonce"));
    objc_release(v8);
    v10 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket currentTCPRequest](self, "currentTCPRequest"));
    v11 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptTCPRequest query](v10, "query"));
    objc_release(v10);
    v12 = 0;
    goto LABEL_7;
  }
  if ( (unsigned __int64)objc_msgSend(v6, "length") >= 0x14 )
  {
    v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "subdataWithRange:", 8, 12));
    v13 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket pendingQueries](self, "pendingQueries"));
    v12 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v13, "objectForKeyedSubscript:", v9));
    objc_release(v13);
    if ( v12 )
    {
      v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "query"));
LABEL_7:
      v14 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket session](self, "session"));
      v24 = 0;
      v15 = objc_retainAutoreleasedReturnValue(
              -[DLWDNSCryptSession decryptResponse:clientNonce:error:](
                v14,
                "decryptResponse:clientNonce:error:",
                v7,
                v9,
                &v24));
      v16 = objc_retain(v24);
      objc_release(v14);
      if ( v15 )
      {
        if ( !v4 )
        {
          v17 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket pendingQueries](self, "pendingQueries"));
          -[NSMutableDictionary removeObjectForKey:](v17, "removeObjectForKey:", v9);
          objc_release(v17);
          if ( (unsigned int)sub_10007A7C0(v15) )
          {
            v18 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket session](self, "session"));
            -[DLWDNSCryptSession noteTruncatedUDPResponse](v18, "noteTruncatedUDPResponse");
            objc_release(v18);
            -[DLWDNSCryptSocket enqueueTCPQuery:](self, "enqueueTCPQuery:", v11);
LABEL_18:
            objc_release(v15);
            objc_release(v16);
            objc_release(v11);
            goto LABEL_19;
          }
        }
        -[DLWDNSBaseSocket setRxPackets:](
          self,
          "setRxPackets:",
          (char *)-[DLWDNSBaseSocket rxPackets](self, "rxPackets") + 1);
        v19 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket delegate](self, "delegate"));
        if ( !v19 || !-[DLWDNSBaseSocket connected](self, "connected") )
        {
LABEL_17:
          objc_release(v19);
          goto LABEL_18;
        }
        v20 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket server](self, "server"));
        -[DLWDNSSocketDelegate dnsSocket:didReceiveData:fromServer:](
          v19,
          "dnsSocket:didReceiveData:fromServer:",
          self,
          v15,
          v20);
        v21 = v20;
      }
      else
      {
        if ( byte_100804E10 != 1 )
          goto LABEL_18;
        v19 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v22 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket server](self, "server"));
        v23 = objc_retainAutoreleasedReturnValue(objc_msgSend(v16, "localizedDescription"));
        -[DLWDNSSocketDelegate log:format:](
          v19,
          "log:format:",
          1,
          CFSTR("dnscrypt <%@> discard response => %@"),
          v22,
          v23);
        objc_release(v23);
        v21 = v22;
      }
      objc_release(v21);
      goto LABEL_17;
    }
  }
  else
  {
    v9 = 0;
    v12 = 0;
  }
LABEL_19:
  objc_release(v9);
  objc_release(v12);
  objc_release(v7);
}