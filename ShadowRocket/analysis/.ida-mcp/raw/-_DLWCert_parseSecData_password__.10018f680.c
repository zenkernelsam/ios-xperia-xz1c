// -[DLWCert parseSecData:password:] @ 0x10018f680
id __cdecl -[DLWCert parseSecData:password:](DLWCert *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  const __CFData *v7; // x23
  NSDictionary *v8; // x20
  OSStatus v9; // w22
  NSArray *v10; // x21
  CFArrayRef v11; // x22
  void *v12; // x23
  __SecIdentity *v13; // x24
  __CFString *v14; // x25
  NSString *v15; // x0
  NSString *subject; // x8
  SecCertificateRef certificate; // [xsp+0h] [xbp-70h] BYREF
  CFArrayRef items; // [xsp+8h] [xbp-68h] BYREF
  __SecIdentity *v20; // [xsp+10h] [xbp-60h] BYREF
  CFStringRef v21; // [xsp+18h] [xbp-58h] BYREF
  id v22; // [xsp+20h] [xbp-50h] BYREF

  v6 = objc_retain(a4);
  v21 = kSecImportExportPassphrase;
  v22 = v6;
  v7 = (const __CFData *)objc_retain(a3);
  v8 = objc_retainAutoreleasedReturnValue(
         +[NSDictionary dictionaryWithObjects:forKeys:count:](
           &OBJC_CLASS___NSDictionary,
           "dictionaryWithObjects:forKeys:count:",
           &v22,
           &v21,
           1));
  items = 0;
  v9 = SecPKCS12Import(v7, (CFDictionaryRef)v8, &items);
  objc_release(v7);
  if ( v9 || !CFArrayGetCount(items) )
  {
    if ( items )
      CFRelease(items);
    v10 = (NSArray *)objc_retain(__NSArray0__);
  }
  else
  {
    v11 = items;
    v12 = objc_retainAutoreleasedReturnValue(-[__CFArray firstObject](items, "firstObject"));
    v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "objectForKeyedSubscript:", kSecImportItemIdentity));
    certificate = 0;
    SecIdentityCopyCertificate(v13, &certificate);
    if ( certificate )
    {
      v14 = (__CFString *)SecCertificateCopySubjectSummary(certificate);
      v15 = (NSString *)objc_retainAutoreleasedReturnValue(-[DLWCert sanitizeFileNameString:](self, "sanitizeFileNameString:", v14));
      subject = self->_subject;
      self->_subject = v15;
      objc_release(subject);
      CFRelease(certificate);
      objc_release(v14);
    }
    v20 = v13;
    v10 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", &v20, 1));
    objc_release(v13);
    objc_release(v12);
    objc_release(v11);
  }
  objc_release(v8);
  objc_release(v6);
  return objc_autoreleaseReturnValue(v10);
}
