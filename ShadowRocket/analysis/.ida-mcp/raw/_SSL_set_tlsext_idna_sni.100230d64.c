// _SSL_set_tlsext_idna_sni @ 0x100230d64
__int64 __fastcall SSL_set_tlsext_idna_sni(__int64 a1, void *a2)
{
  void *v3; // x0
  void *v4; // x19
  __int64 v5; // x20
  unsigned int v7; // w0
  __uint32_t v8; // w0
  id v9; // x21

  v3 = objc_retain(a2);
  v4 = v3;
  if ( v3 && (unsigned __int64)objc_msgSend(v3, "length") >= 3 && (unsigned __int64)objc_msgSend(v4, "length") <= 0xFF )
  {
    if ( objc_msgSend(v4, "rangeOfString:", CFSTR(":")) != (void *)0x7FFFFFFFFFFFFFFFLL
      || ((v7 = (unsigned int)objc_msgSend(v4, "characterAtIndex:", (char *)objc_msgSend(v4, "length") - 1), v7 > 0x7F)
        ? (v8 = __maskrune(v7, 0x400u))
        : (v8 = _DefaultRuneLocale.__runetype[v7] & 0x400),
          v8) )
    {
      sub_10035E498(a1);
    }
    v9 = objc_retainAutoreleasedReturnValue(+[NSURL IDNEncodedHostname:](&OBJC_CLASS___NSURL, "IDNEncodedHostname:", v4));
    objc_release(v4);
    if ( (unsigned int)sub_10035E3B4(a1, objc_msgSend(objc_retainAutorelease(v9), "UTF8String")) == 1 )
      v5 = 0;
    else
      v5 = 0xFFFFFFFFLL;
    v4 = v9;
  }
  else
  {
    v5 = 0;
  }
  objc_release(v4);
  return v5;
}
