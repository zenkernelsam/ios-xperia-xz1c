// -[DLWTailscaleSocket refreshMagicDNSRecordsWithNetmap:] @ 0x1001389b4
void __cdecl -[DLWTailscaleSocket refreshMagicDNSRecordsWithNetmap:](
        DLWTailscaleSocket *self,
        SEL a2,
        const $49CAC6AA9F3CBD25D844FF5F21500FCD *a3)
{
  void *v5; // x19
  NSMutableArray *v6; // x22
  id v7; // x24
  id v8; // x25
  __int64 v9; // x28
  char *v10; // x24
  id v11; // x26
  id v12; // x25
  id v13; // x24
  id v14; // x25
  __int64 v15; // x24
  char *var5; // x26
  id v17; // x27
  id v18; // x28
  id v19; // [xsp+0h] [xbp-60h]
  id v20; // [xsp+8h] [xbp-58h]

  v5 = objc_retainAutoreleasedReturnValue(+[NSMutableDictionary dictionary](&OBJC_CLASS___NSMutableDictionary, "dictionary"));
  if ( a3 )
  {
    v6 = objc_retainAutoreleasedReturnValue(+[NSMutableArray arrayWithCapacity:](&OBJC_CLASS___NSMutableArray, "arrayWithCapacity:", 5));
    v7 = objc_retainAutoreleasedReturnValue((id)sub_100137BEC(a3->var0.var7));
    v8 = objc_retainAutoreleasedReturnValue((id)sub_1001386A0(v7));
    objc_release(v7);
    if ( objc_msgSend(v8, "length") )
      -[NSMutableArray addObject:](v6, "addObject:", v8);
    v20 = v8;
    if ( a3->var6.var3 >= 1 )
    {
      v9 = 0;
      v10 = a3->var6.var2[0];
      do
      {
        v11 = objc_retainAutoreleasedReturnValue((id)sub_100137BEC(v10));
        v12 = objc_retainAutoreleasedReturnValue((id)sub_1001386A0(v11));
        objc_release(v11);
        if ( objc_msgSend(v12, "length")
          && ((unsigned int)-[NSMutableArray containsObject:](v6, "containsObject:", v12) & 1) == 0 )
        {
          -[NSMutableArray addObject:](v6, "addObject:", v12);
        }
        objc_release(v12);
        ++v9;
        v10 += 64;
      }
      while ( v9 < a3->var6.var3 );
    }
    v13 = objc_retainAutoreleasedReturnValue((id)sub_100137BEC(a3->var0.var6));
    v14 = objc_retainAutoreleasedReturnValue(
            -[DLWTailscaleSocket magicDNSRecordForAllowedIPs:count:](
              self,
              "magicDNSRecordForAllowedIPs:count:",
              a3->var0.var8,
              (unsigned int)a3->var0.var9));
    v19 = v13;
    -[DLWTailscaleSocket addMagicDNSRecord:nodeName:normalizedDomains:records:](
      self,
      "addMagicDNSRecord:nodeName:normalizedDomains:records:",
      v14,
      v13,
      v6,
      v5);
    if ( a3->var2 >= 1 )
    {
      v15 = 0;
      var5 = a3->var1[0].var5;
      do
      {
        v17 = objc_retainAutoreleasedReturnValue((id)sub_100137BEC(var5));
        v18 = objc_retainAutoreleasedReturnValue(
                -[DLWTailscaleSocket magicDNSRecordForAllowedIPs:count:](
                  self,
                  "magicDNSRecordForAllowedIPs:count:",
                  var5 + 64,
                  *((unsigned int *)var5 + 152)));
        -[DLWTailscaleSocket addMagicDNSRecord:nodeName:normalizedDomains:records:](
          self,
          "addMagicDNSRecord:nodeName:normalizedDomains:records:",
          v18,
          v17,
          v6,
          v5);
        objc_release(v18);
        objc_release(v17);
        ++v15;
        var5 += 976;
      }
      while ( v15 < a3->var2 );
    }
    -[DLWTailscaleSocket setMagicDNSRecords:](self, "setMagicDNSRecords:", v5);
    objc_release(v14);
    objc_release(v19);
    objc_release(v20);
    objc_release(v6);
  }
  else
  {
    -[DLWTailscaleSocket setMagicDNSRecords:](self, "setMagicDNSRecords:", __NSDictionary0__);
  }
  objc_release(v5);
}
