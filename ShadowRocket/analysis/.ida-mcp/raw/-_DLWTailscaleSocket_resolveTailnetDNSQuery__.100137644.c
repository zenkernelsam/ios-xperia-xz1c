// -[DLWTailscaleSocket resolveTailnetDNSQuery:] @ 0x100137644
bool __cdecl -[DLWTailscaleSocket resolveTailnetDNSQuery:](DLWTailscaleSocket *self, SEL a2, id a3)
{
  id v4; // x19
  void *v5; // x22
  id v6; // x21
  bool v7; // w20

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "host"));
  v6 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket magicDNSRecordForNameOnQueue:](self, "magicDNSRecordForNameOnQueue:", v5));
  objc_release(v5);
  if ( v6 )
    v7 = -[DLWTailscaleSocket finishDNSQuery:withMagicDNSRecord:](self, "finishDNSQuery:withMagicDNSRecord:", v4, v6);
  else
    v7 = 0;
  objc_release(v6);
  objc_release(v4);
  return v7;
}
