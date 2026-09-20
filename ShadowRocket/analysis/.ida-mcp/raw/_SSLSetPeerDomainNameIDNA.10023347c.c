// _SSLSetPeerDomainNameIDNA @ 0x10023347c
__int64 __fastcall SSLSetPeerDomainNameIDNA(SSLContext *a1, __int64 a2)
{
  id v3; // x20
  __int64 v4; // x19

  v3 = objc_retainAutoreleasedReturnValue(+[NSURL IDNEncodedHostname:](&OBJC_CLASS___NSURL, "IDNEncodedHostname:", a2));
  v4 = SSLSetPeerDomainName(
         a1,
         (const char *)objc_msgSend(objc_retainAutorelease(v3), "UTF8String"),
         (size_t)objc_msgSend(v3, "length"));
  objc_release(v3);
  return v4;
}
