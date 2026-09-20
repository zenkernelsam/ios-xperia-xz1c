// -[DLWMitmItem trustEvaluate] @ 0x1000d60e0
int __cdecl -[DLWMitmItem trustEvaluate](DLWMitmItem *self, SEL a2)
{
  DLWMitmItem *v2; // x19
  int v3; // w0
  const __CFData *v4; // x21
  __SecCertificate *v5; // x20
  CFStringRef v6; // x0
  NSString *certSubject; // x8
  SecTrustRef trust; // [xsp+0h] [xbp-30h] BYREF
  UInt8 *bytes; // [xsp+8h] [xbp-28h] BYREF

  v2 = self;
  bytes = 0;
  v3 = sub_10030B160(self->cert, &bytes);
  v4 = CFDataCreateWithBytesNoCopy(kCFAllocatorDefault, bytes, v3, kCFAllocatorNull);
  v5 = SecCertificateCreateWithData(kCFAllocatorDefault, v4);
  v6 = SecCertificateCopySubjectSummary(v5);
  certSubject = v2->_certSubject;
  v2->_certSubject = &v6->isa;
  objc_release(certSubject);
  SecTrustCreateWithCertificates(v5, 0, &trust);
  LODWORD(v2) = SecTrustEvaluateWithError(trust, 0);
  CFRelease(trust);
  CFRelease(v5);
  CFRelease(v4);
  sub_1002DC00C(bytes);
  if ( (_DWORD)v2 )
    return 1;
  else
    return 2;
}
