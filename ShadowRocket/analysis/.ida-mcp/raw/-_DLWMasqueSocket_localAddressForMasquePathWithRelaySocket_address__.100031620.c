// -[DLWMasqueSocket localAddressForMasquePathWithRelaySocket:address:] @ 0x100031620
id __cdecl -[DLWMasqueSocket localAddressForMasquePathWithRelaySocket:address:](
        DLWMasqueSocket *self,
        SEL a2,
        id a3,
        id a4)
{
  id v5; // x19
  void *v6; // x21
  unsigned int v7; // w22
  id v8; // x20
  id v9; // x21

  v5 = objc_retain(a3);
  if ( ((unsigned int)objc_msgSend(v5, "isProxySocket") & 1) != 0
    || (v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "localAddress")),
        v7 = -[DLWMasqueSocket isValidSockaddrData:](self, "isValidSockaddrData:", v6),
        objc_release(v6),
        !v7) )
  {
    v9 = objc_retainAutoreleasedReturnValue((id)sub_1000461BC());
    v8 = objc_retainAutoreleasedReturnValue(
           -[DLWMasqueSocket fakeIPv4AddressWithHost:port:](
             self,
             "fakeIPv4AddressWithHost:port:",
             objc_msgSend(objc_retainAutorelease(v9), "UTF8String"),
             0));
    objc_release(v9);
  }
  else
  {
    v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "localAddress"));
  }
  objc_release(v5);
  return objc_autoreleaseReturnValue(v8);
}
