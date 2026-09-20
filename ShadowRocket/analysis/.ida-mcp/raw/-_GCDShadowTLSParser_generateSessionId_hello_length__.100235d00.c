// -[GCDShadowTLSParser generateSessionId:hello:length:] @ 0x100235d00 size=0x118
void __cdecl -[GCDShadowTLSParser generateSessionId:hello:length:](
        GCDShadowTLSParser *self,
        SEL a2,
        char *a3,
        char *a4,
        int a5)
{
  NSString *v9; // x22
  const char *v10; // x23
  size_t v11; // x0
  __int128 v12; // q0
  __int128 v13; // q1
  CC_SHA1_CTX c; // [xsp+8h] [xbp-118h] BYREF
  __int128 __buf; // [xsp+A8h] [xbp-78h] BYREF
  __int128 v16; // [xsp+B8h] [xbp-68h] BYREF

  arc4random_buf(&__buf, 0x1Cu);
  HIDWORD(v16) = 0;
  v9 = objc_retainAutoreleasedReturnValue(-[GCDShadowTLSParser password](self, "password"));
  v10 = -[NSString UTF8String](objc_retainAutorelease(v9), "UTF8String");
  objc_release(v9);
  v11 = strlen(v10);
  hmac_sha1_init(&c, v10, v11);
  CC_SHA1_Update(&c, a4, 0x27u);
  CC_SHA1_Update(&c, &__buf, 0x20u);
  CC_SHA1_Update(&c, a4 + 71, a5 - 71);
  hmac_sha1_final(&c, (unsigned __int8 *)&v16 + 12);
  v12 = __buf;
  v13 = v16;
  *(_OWORD *)(a4 + 39) = __buf;
  *(_OWORD *)(a4 + 55) = v13;
  *(_OWORD *)a3 = v12;
  *((_OWORD *)a3 + 1) = v13;
}