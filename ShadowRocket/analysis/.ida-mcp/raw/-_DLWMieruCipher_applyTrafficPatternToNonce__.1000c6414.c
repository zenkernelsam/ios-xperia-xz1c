// -[DLWMieruCipher applyTrafficPatternToNonce:] @ 0x1000c6414
void __cdecl -[DLWMieruCipher applyTrafficPatternToNonce:](DLWMieruCipher *self, SEL a2, id a3)
{
  id v4; // x19
  DLWMieruTrafficPattern *v5; // x21
  unsigned __int8 v6; // w22
  DLWMieruTrafficPattern *v7; // x21
  unsigned int v8; // w22
  DLWMieruTrafficPattern *v9; // x22
  __int64 v10; // x21
  DLWMieruTrafficPattern *v11; // x21
  NSArray *v12; // x20
  id v13; // x21
  void *v14; // x22
  void *v15; // x0

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWMieruCipher trafficPattern](self, "trafficPattern"));
  v6 = -[DLWMieruTrafficPattern hasNoncePattern](v5, "hasNoncePattern");
  objc_release(v5);
  if ( (v6 & 1) == 0 )
    goto LABEL_9;
  if ( -[DLWMieruCipher stateless](self, "stateless") )
  {
    if ( -[DLWMieruCipher generatedNonceCount](self, "generatedNonceCount") )
    {
      v7 = objc_retainAutoreleasedReturnValue(-[DLWMieruCipher trafficPattern](self, "trafficPattern"));
      v8 = -[DLWMieruTrafficPattern nonceApplyToAllUDPPackets](v7, "nonceApplyToAllUDPPackets");
      objc_release(v7);
      if ( !v8 )
        goto LABEL_10;
    }
  }
  v9 = objc_retainAutoreleasedReturnValue(-[DLWMieruCipher trafficPattern](self, "trafficPattern"));
  v10 = -[DLWMieruTrafficPattern nonceType](v9, "nonceType");
  objc_release(v9);
  if ( v10 <= 1 )
  {
    if ( v10 != -1 )
    {
      if ( v10 == 1 )
        -[DLWMieruCipher applyPrintablePrefixToNonce:length:](
          self,
          "applyPrintablePrefixToNonce:length:",
          v4,
          -[DLWMieruCipher trafficPatternNoncePrefixLength](self, "trafficPatternNoncePrefixLength"));
      goto LABEL_10;
    }
LABEL_9:
    -[DLWMieruCipher applyCommon64PrefixToNonce:](self, "applyCommon64PrefixToNonce:", v4);
    goto LABEL_10;
  }
  if ( v10 == 2 )
  {
    -[DLWMieruCipher applyCommon64PrefixToNonce:length:](
      self,
      "applyCommon64PrefixToNonce:length:",
      v4,
      -[DLWMieruCipher trafficPatternNoncePrefixLength](self, "trafficPatternNoncePrefixLength"));
  }
  else if ( v10 == 3 )
  {
    v11 = objc_retainAutoreleasedReturnValue(-[DLWMieruCipher trafficPattern](self, "trafficPattern"));
    v12 = objc_retainAutoreleasedReturnValue(-[DLWMieruTrafficPattern nonceCustomPrefixes](v11, "nonceCustomPrefixes"));
    objc_release(v11);
    if ( -[NSArray count](v12, "count") )
    {
      v13 = objc_retainAutoreleasedReturnValue(
              -[NSArray objectAtIndexedSubscript:](
                v12,
                "objectAtIndexedSubscript:",
                arc4random_uniform((uint32_t)-[NSArray count](v12, "count"))));
      v14 = objc_msgSend(v13, "length");
      v15 = objc_msgSend(v4, "length");
      if ( v14 >= v15 )
        v14 = v15;
      memcpy(
        objc_msgSend(objc_retainAutorelease(v4), "mutableBytes"),
        objc_msgSend(objc_retainAutorelease(v13), "bytes"),
        (size_t)v14);
      objc_release(v13);
    }
    objc_release(v12);
  }
LABEL_10:
  objc_release(v4);
}
