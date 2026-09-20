// -[DLWRuleManager trustEvaluateAsyncWithBlock:] @ 0x10016a558
void __cdecl -[DLWRuleManager trustEvaluateAsyncWithBlock:](DLWRuleManager *self, SEL a2, id a3)
{
  id v4; // x19
  __SecIdentity *v5; // x0
  __SecIdentity *v6; // x20
  SecPolicyRef SSL; // x20
  OSStatus v8; // w21
  NSObject *v9; // x20
  NSObject *v10; // x20
  _QWORD block[4]; // [xsp+8h] [xbp-68h] BYREF
  id v12; // [xsp+28h] [xbp-48h]
  id v13; // [xsp+30h] [xbp-40h]
  SecTrustRef v14; // [xsp+38h] [xbp-38h]
  SecCertificateRef certificateRef; // [xsp+40h] [xbp-30h] BYREF
  SecTrustRef trust; // [xsp+48h] [xbp-28h] BYREF

  v4 = objc_retain(a3);
  v5 = -[DLWRuleManager createIdentityWithHostname:](self, "createIdentityWithHostname:", CFSTR("shadowrocket.local"));
  if ( !v5 )
    goto LABEL_4;
  v6 = v5;
  certificateRef = 0;
  SecIdentityCopyCertificate(v5, &certificateRef);
  CFRelease(v6);
  if ( !certificateRef )
    goto LABEL_4;
  SSL = SecPolicyCreateSSL(1u, CFSTR("shadowrocket.local"));
  v8 = SecTrustCreateWithCertificates(certificateRef, SSL, &trust);
  CFRelease(SSL);
  CFRelease(certificateRef);
  if ( !v8 )
  {
    v9 = objc_retainAutoreleasedReturnValue(dispatch_get_global_queue(0, 0));
    block[0] = _NSConcreteStackBlock;
    block[1] = 3254779904LL;
    block[2] = sub_10016A6A4;
    block[3] = &unk_10071CC60;
    v14 = trust;
    v12 = v9;
    v13 = objc_retain(v4);
    v10 = objc_retain(v9);
    dispatch_async(v10, block);
    objc_release(v13);
    objc_release(v12);
    objc_release(v10);
  }
  else
  {
LABEL_4:
    (*((void (__fastcall **)(id, _QWORD))v4 + 2))(v4, 0);
  }
  objc_release(v4);
}
