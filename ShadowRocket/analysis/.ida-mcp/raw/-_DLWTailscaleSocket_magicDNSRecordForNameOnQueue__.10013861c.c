// -[DLWTailscaleSocket magicDNSRecordForNameOnQueue:] @ 0x10013861c
id __cdecl -[DLWTailscaleSocket magicDNSRecordForNameOnQueue:](DLWTailscaleSocket *self, SEL a2, id a3)
{
  id v4; // x19
  NSDictionary *v5; // x21
  id v6; // x20

  v4 = objc_retainAutoreleasedReturnValue((id)sub_1001386A0(a3));
  if ( objc_msgSend(v4, "length") )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket magicDNSRecords](self, "magicDNSRecords"));
    v6 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v5, "objectForKeyedSubscript:", v4));
    objc_release(v5);
  }
  else
  {
    v6 = 0;
  }
  objc_release(v4);
  return objc_autoreleaseReturnValue(v6);
}
