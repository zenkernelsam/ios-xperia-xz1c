// -[DLWRuleManager isTrustedBySystem] @ 0x10016a4a4
bool __cdecl -[DLWRuleManager isTrustedBySystem](DLWRuleManager *self, SEL a2)
{
  __SecIdentity *v2; // x0
  __SecIdentity *v3; // x19
  SecPolicyRef SSL; // x19
  OSStatus v5; // w20
  SecTrustRef trust; // [xsp+0h] [xbp-20h] BYREF
  SecCertificateRef certificateRef; // [xsp+8h] [xbp-18h] BYREF

  v2 = -[DLWRuleManager createIdentityWithHostname:](self, "createIdentityWithHostname:", CFSTR("shadowrocket.local"));
  v3 = v2;
  if ( v2 )
  {
    certificateRef = 0;
    SecIdentityCopyCertificate(v2, &certificateRef);
    CFRelease(v3);
    if ( certificateRef
      && (SSL = SecPolicyCreateSSL(1u, CFSTR("shadowrocket.local")),
          v5 = SecTrustCreateWithCertificates(certificateRef, SSL, &trust),
          CFRelease(SSL),
          CFRelease(certificateRef),
          !v5) )
    {
      LOBYTE(v3) = SecTrustEvaluateWithError(trust, 0);
      CFRelease(trust);
    }
    else
    {
      LOBYTE(v3) = 0;
    }
  }
  return (char)v3;
}
