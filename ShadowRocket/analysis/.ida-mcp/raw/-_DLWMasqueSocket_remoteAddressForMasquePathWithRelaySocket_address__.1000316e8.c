// -[DLWMasqueSocket remoteAddressForMasquePathWithRelaySocket:address:] @ 0x1000316e8
id __cdecl -[DLWMasqueSocket remoteAddressForMasquePathWithRelaySocket:address:](
        DLWMasqueSocket *self,
        SEL a2,
        id a3,
        id a4)
{
  id v6; // x19
  id v7; // x20
  void *v8; // x22
  unsigned int v9; // w23
  id v10; // x0
  id v11; // x21
  id v12; // x22

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  if ( ((unsigned int)objc_msgSend(v6, "isProxySocket") & 1) != 0
    || (v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "connectedAddress")),
        v9 = -[DLWMasqueSocket isValidSockaddrData:](self, "isValidSockaddrData:", v8),
        objc_release(v8),
        !v9) )
  {
    if ( ((unsigned int)objc_msgSend(v6, "isProxySocket") & 1) != 0
      || !-[DLWMasqueSocket isValidSockaddrData:](self, "isValidSockaddrData:", v7) )
    {
      v12 = objc_retainAutoreleasedReturnValue((id)sub_1000461C8());
      v11 = objc_retainAutoreleasedReturnValue(
              -[DLWMasqueSocket fakeIPv4AddressWithHost:port:](
                self,
                "fakeIPv4AddressWithHost:port:",
                objc_msgSend(objc_retainAutorelease(v12), "UTF8String"),
                self->_connectPort));
      objc_release(v12);
      goto LABEL_9;
    }
    v10 = objc_retain(v7);
  }
  else
  {
    v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "connectedAddress"));
  }
  v11 = v10;
LABEL_9:
  objc_release(v7);
  objc_release(v6);
  return objc_autoreleaseReturnValue(v11);
}
